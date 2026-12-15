#!/usr/bin/env python3
"""Parse CSA diagnostics from compiler output."""

import argparse
import json
import re
import sys

from dataclasses import asdict, dataclass
from pathlib import Path


ROOT_RE = re.compile(
    r"^\[(?P<severity>WARNING|ERROR|INFO)\]\s+"
    r"(?:(?P<name>[A-Za-z0-9_]+\.[A-Za-z0-9_]+):\s+)?"
    r"(?P<message>.*)$"
)
LOCATION_RE = re.compile(r"^    at:\s+(?P<location>.+?)\s*$")


@dataclass
class CsaDiagnostic:
    name: str | None
    file: str | None
    line: int | None
    column: int | None = None
    severity: str | None = None
    message: str = ""


def parse_location(location: str) -> tuple[str | None, int | None, int | None]:
    parts = location.rsplit(":", 2)
    if len(parts) == 3 and parts[1].isdigit() and parts[2].isdigit():
        return parts[0] or None, int(parts[1]), int(parts[2])

    parts = location.rsplit(":", 1)
    if len(parts) == 2 and parts[1].isdigit():
        if parts[0].isdigit():
            return None, int(parts[0]), int(parts[1])
        return parts[0] or None, int(parts[1]), None

    if location.isdigit():
        return None, int(location), None
    return location or None, None, None


def parse_csa_output(text: str) -> list[CsaDiagnostic]:
    diagnostics: list[CsaDiagnostic] = []
    current: CsaDiagnostic | None = None
    message_lines: list[str] = []

    def flush() -> None:
        nonlocal current, message_lines
        if current is None:
            return
        current.message = " ".join(message_lines).strip()
        diagnostics.append(current)
        current = None
        message_lines = []

    for raw_line in text.splitlines():
        line = raw_line.rstrip("\r\n")
        root = ROOT_RE.match(line)
        if root:
            flush()
            current = CsaDiagnostic(
                name=root.group("name"),
                file=None,
                line=None,
                severity=root.group("severity"),
                message="",
            )
            message_lines = [root.group("message").strip()]
            continue

        if current is None:
            continue

        location = LOCATION_RE.match(line)
        if location:
            file, line_no, column = parse_location(location.group("location"))
            current.file = file
            current.line = line_no
            current.column = column
            flush()
            continue

        if line.strip():
            message_lines.append(line.strip())

    flush()
    return diagnostics


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", nargs="?", default="-", help="CSA output file or '-' for stdin")
    parser.add_argument("--json", action="store_true", help="Print parsed diagnostics as JSON")
    args = parser.parse_args()

    if args.input == "-":
        text = sys.stdin.read()
    else:
        text = Path(args.input).read_text(encoding="utf-8")

    diagnostics = parse_csa_output(text)
    if args.json:
        print(json.dumps([asdict(item) for item in diagnostics], ensure_ascii=False, indent=2))
    else:
        for item in diagnostics:
            print(f"{item.name}\t{item.file}\t{item.line}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
