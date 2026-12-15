#!/usr/bin/env python3
"""Generate and wire a new CSA HIR checker."""

import argparse
from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[4]
NAME_RE = re.compile(r"^[a-z][a-z0-9_]*$")


def checker_name(value: str) -> str:
    if not NAME_RE.fullmatch(value):
        raise argparse.ArgumentTypeError(
            "expected a lowercase identifier (letters, digits, underscores)"
        )
    return value


def insert_declaration(path: Path, declaration: str) -> None:
    text = path.read_text(encoding="utf-8")
    if declaration in text:
        raise ValueError(f"declaration already exists: {path}")
    marker = "#endif"
    index = text.index(marker)
    prefix = text[:index].rstrip("\n")
    path.write_text(
        f"{prefix}\n{declaration}\n\n{text[index:]}",
        encoding="utf-8",
    )


def insert_registration(path: Path, marker: str, entry: str) -> None:
    text = path.read_text(encoding="utf-8")
    start = text.index(marker)
    end = text.index("    };\n", start)
    if entry in text[start:end]:
        raise ValueError(f"registration already exists: {path}")
    text = text[:end] + f"        {entry},\n" + text[end:]
    path.write_text(text, encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name", type=checker_name, help="checker name, e.g. constant_if")
    parser.add_argument("--trg", default="UNKNOWN_INST", help="HIR instruction mask")
    parser.add_argument("--level", default="ATTENTION_UNKNOWN_LEVEL", help="attention level")
    args = parser.parse_args()

    upper = args.name.upper()
    getter = f"HIRVIS_{upper}_get_visitor"
    source = ROOT / "src/csa/hir/visitors" / f"{args.name}.c"
    header = ROOT / "include/csa/hir/visitors/checkers.h"
    registry = ROOT / "src/csa/csa.c"

    if source.exists():
        raise ValueError(f"checker file already exists: {source}")
    if getter in header.read_text(encoding="utf-8"):
        raise ValueError(f"getter already declared: {getter}")
    if getter in registry.read_text(encoding="utf-8"):
        raise ValueError(f"getter already registered: {getter}")

    source.write_text(
        f"""#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {{
    HIR_VISITOR_ARGS_USE;
    return 1;
}}

static hir_visitor_t _visitor = {{
    .name    = "hir.{args.name}",
    .trg     = {args.trg},
    .level   = {args.level},
    .perform = _check,
}};

hir_visitor_t* {getter}() {{
    return &_visitor;
}}
""",
        encoding="utf-8",
    )

    insert_declaration(header, f"hir_visitor_t* {getter}();")
    insert_registration(
        registry,
        "    hir_visitor_t* visitors[] = {\n",
        f"{getter}()",
    )

    print(f"created {source.relative_to(ROOT)}")
    print(f"updated {header.relative_to(ROOT)}")
    print(f"updated {registry.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        sys.exit(1)
