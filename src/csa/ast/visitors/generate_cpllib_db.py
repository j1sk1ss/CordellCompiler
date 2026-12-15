#!/usr/bin/env python3
"""Generate the cpllib symbol-to-header database used by AST checks."""

from collections import defaultdict
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[4]
HEADER_RE = re.compile(r"\bfunction\s+([a-zA-Z_]\w*)\s*\(")
PRIORITY = (
    "stdio_h.cpl", "stdlib_h.cpl", "string_h.cpl", "math_h.cpl", "ctype_h.cpl",
    "unistd_h.cpl", "fcntl_h.cpl", "time_h.cpl", "signal_h.cpl",
    "sys_stat_h.cpl", "sys_wait_h.cpl", "sys_types_h.cpl", "poll_h.cpl",
    "locale_h.cpl", "inttypes_h.cpl", "io_h.cpl",
)


def header_order(name: str) -> tuple[int, str]:
    try:
        return (PRIORITY.index(name), name)
    except ValueError:
        return (len(PRIORITY), name)


def top_level_functions(text: str) -> set[str]:
    text = re.sub(r":/.*?/:\s*", "", text, flags=re.S)
    depth = 0
    names = set()
    for line in text.splitlines():
        if depth == 0:
            match = HEADER_RE.search(line)
            if match:
                names.add(match.group(1))

        in_string = False
        escaped = False
        for char in line:
            if in_string:
                if escaped:
                    escaped = False
                elif char == "\\":
                    escaped = True
                elif char == '"':
                    in_string = False
            else:
                if char == '"':
                    in_string = True
                elif char == "{":
                    depth += 1
                elif char == "}":
                    depth = max(0, depth - 1)

    return names


def collect() -> dict[str, list[str]]:
    symbols = defaultdict(set)
    for path in sorted((ROOT / "cpllib").glob("*_h.cpl")):
        for name in top_level_functions(path.read_text(encoding="utf-8")):
            symbols[name].add(path.name)

    return {
        name: sorted(headers, key=header_order)
        for name, headers in sorted(symbols.items())
    }


def generate(symbols: dict[str, list[str]]) -> str:
    header_arrays = {}
    for headers in symbols.values():
        key = tuple(headers)
        if key not in header_arrays:
            header_arrays[key] = f"_h{len(header_arrays)}"

    arrays = []
    for headers, name in header_arrays.items():
        values = ", ".join(f'"{header}"' for header in headers)
        arrays.append(f"static char* {name}[] = {{ {values}, NULL }};")

    name_width = max(len(f'"{name}",') for name in symbols) + 1
    header_width = max(len(header_arrays[tuple(headers)]) for headers in symbols.values())
    rows = [
        f'    {{ {(f'"{name}",').ljust(name_width)} {header_arrays[tuple(headers)].ljust(header_width)} }},'
        for name, headers in symbols.items()
    ]

    return "\n".join([
        "#include <csa/ast/visitors/cpllib_db.h>",
        "",
        "\n".join(arrays),
        "",
        "static cpllib_symbol_t _symbols[] = {",
        "\n".join(rows),
        "};",
        "",
        "static map_t _symbols_map;",
        "static int _symbols_map_ready;",
        "",
        "static void _build_symbols_map() {",
        "    map_init(&_symbols_map, MAP_NO_CMP);",
        "    for (int i = 0; i < (int)(sizeof(_symbols) / sizeof(_symbols[0])); i++) {",
        "        string_t* name = create_string(_symbols[i].name);",
        "        if (!name) continue;",
        "        map_put(&_symbols_map, (long)name->hash, &_symbols[i]);",
        "        destroy_string(name);",
        "    }",
        "",
        "    _symbols_map_ready = 1;",
        "}",
        "",
        "cpllib_symbol_t* CPLLIB_DB_find(string_t* name) {",
        "    if (!_symbols_map_ready) _build_symbols_map();",
        "",
        "    cpllib_symbol_t* symbol = NULL;",
        "    if (map_get(&_symbols_map, (long)name->hash, (void**)&symbol)) {",
        "        if (name->requals(name, symbol->name)) return symbol;",
        "    }",
        "",
        "    for (int i = 0; i < (int)(sizeof(_symbols) / sizeof(_symbols[0])); i++) {",
        "        if (name->requals(name, _symbols[i].name)) return &_symbols[i];",
        "    }",
        "",
        "    return NULL;",
        "}",
        "",
    ])


def main() -> int:
    symbols = collect()
    output = ROOT / "src/csa/ast/visitors/cpllib_db.c"
    output.write_text(generate(symbols), encoding="utf-8")
    print(f"generated {output.relative_to(ROOT)}: {len(symbols)} symbols")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
