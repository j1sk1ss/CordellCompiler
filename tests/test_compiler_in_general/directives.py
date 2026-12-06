"""Enum-based parsing of test-file commands (directives).

All file-level commands are recognized through the enums below so the
parser stays a simple lookup instead of a chain of string comparisons.
"""

import re
import csv

from enum import Enum

from test_compiler_in_general.asm_arch import parse_asm_arch_directive


class TestDirective(Enum):
    """Simple boolean directives placed before the OUTPUT block."""

    TEST_DEBUG = "test_debug"
    BLOCK_TEST = "block_test"
    BUG = "bug"
    LEAK_TRACE = "leak_trace"
    REWRITE = "rewrite"
    ONLY_THIS = "only_this"

    @property
    def marker(self) -> str:
        return f": {self.name} :"

    @classmethod
    def from_marker(cls, stripped_line: str) -> "TestDirective | None":
        for directive in cls:
            if stripped_line == directive.marker:
                return directive
        return None


class RunAsmKind(Enum):
    """Kind of a ``RUN_ASM`` / ``RUN_ASM_DEBUG`` directive."""

    RUN_ASM = "run_asm"
    RUN_ASM_DEBUG = "run_asm_debug"


def default_flags() -> dict:
    return {
        "test_debug":          False,
        "block_test":          False,
        "bug":                 False,
        "leak_trace":          False,
        "rewrite":             False,
        "only_this":           False,
        "run_asm":             False,
        "run_asm_debug":       False,
        "run_asm_cases":       [[]],
        "run_asm_link_args":   [],
        "asm_arches":          None,
        "output_annotations":  {},
        "output_case_blocks":  None,
    }


def split_unquoted(text: str, sep: str = "|") -> list[str]:
    parts: list[str] = []
    current: list[str] = []
    in_quotes = False
    i = 0

    while i < len(text):
        ch = text[i]

        if ch == '"':
            current.append(ch)
            if in_quotes and i + 1 < len(text) and text[i + 1] == '"':
                current.append(text[i + 1])
                i += 1
            else:
                in_quotes = not in_quotes
        elif ch == sep and not in_quotes:
            parts.append("".join(current).strip())
            current = []
        else:
            current.append(ch)

        i += 1

    parts.append("".join(current).strip())
    return parts


def parse_run_asm_args(raw: str) -> list[str]:
    raw = raw.strip()
    if raw.endswith(","):
        raw = raw[:-1].rstrip()

    if not raw:
        return []

    return next(csv.reader([raw], skipinitialspace=True))


def parse_run_asm_libs(raw: str) -> list[str]:
    libs = parse_run_asm_args(raw)
    return [lib if lib.startswith("-l") else f"-l{lib}" for lib in libs]


def parse_run_asm_options(spec: str) -> tuple[list[list[str]], list[str]]:
    spec = spec.strip()
    if not spec:
        return [[]], []

    cases: list[list[str]] = []
    link_args: list[str] = []
    for chunk in split_unquoted(spec, sep="|"):
        if not chunk:
            continue

        if chunk.startswith("args="):
            cases.append(parse_run_asm_args(chunk[len("args="):]))
            continue

        if chunk.startswith("link="):
            link_args.extend(parse_run_asm_args(chunk[len("link="):]))
            continue

        if chunk.startswith("libs="):
            link_args.extend(parse_run_asm_libs(chunk[len("libs="):]))
            continue

        raise ValueError(f"Unsupported RUN_ASM option block: {chunk}")

    return cases or [[]], link_args


def parse_run_asm_directive(
    line: str,
) -> tuple[RunAsmKind, list[list[str]], list[str]] | None:
    m = re.fullmatch(r":\s*(RUN_ASM|RUN_ASM_DEBUG)(?:\[(.*)\])?\s*:", line)
    if not m:
        return None

    kind = RunAsmKind[m.group(1)]
    spec = m.group(2)
    cases, link_args = parse_run_asm_options(spec or "")

    return kind, cases, link_args


def parse_directive_line(line: str, flags: dict) -> bool:
    """Apply one header line to *flags*; return True when consumed."""
    stripped = line.strip()

    run_asm = parse_run_asm_directive(stripped)
    if run_asm is not None:
        kind, cases, link_args = run_asm
        flags["run_asm"] = kind is RunAsmKind.RUN_ASM
        flags["run_asm_debug"] = kind is RunAsmKind.RUN_ASM_DEBUG
        flags["run_asm_cases"] = cases
        flags["run_asm_link_args"] = link_args
        return True

    asm_arches = parse_asm_arch_directive(stripped)
    if asm_arches is not None:
        flags["asm_arches"] = asm_arches
        return True

    directive = TestDirective.from_marker(stripped)
    if directive is not None:
        flags[directive.value] = True
        return True

    return False
