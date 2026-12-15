#!/usr/bin/env python3
"""Run CSA tests and compare compiler diagnostics with test annotations."""

import argparse
import os
import platform
import subprocess
import sys

from collections import Counter
from pathlib import Path

from parse_csa_output import CsaDiagnostic, parse_csa_output, parse_test_source


ROOT = Path(__file__).resolve().parents[2]


def default_compiler() -> Path:
    env_binary = os.environ.get("CPLC_BINARY")
    if env_binary:
        return Path(env_binary)
    platform_name = f"{platform.system().lower()}-{platform.machine().lower()}"
    return ROOT / "builds" / platform_name / "cplc"


def diagnostic_key(item: CsaDiagnostic) -> tuple[str | None, str | None, int | None]:
    file = str(Path(item.file).resolve()) if item.file else None
    return item.name, file, item.line


def format_diagnostic(key: tuple[str | None, str | None, int | None]) -> str:
    name, _, line = key
    return f"{name}:{line}"


def test_phase(test_file: Path, tests_dir: Path) -> str | None:
    relative = test_file.relative_to(tests_dir)
    if relative.parts and relative.parts[0] in ("ast", "hir"):
        return relative.parts[0]
    return None


def compare_diagnostics(
    expected: list[CsaDiagnostic],
    actual: list[CsaDiagnostic],
    phase: str | None,
) -> tuple[list[str], list[str]]:
    if phase:
        actual = [item for item in actual if item.name and item.name.startswith(phase + ".")]

    expected_positive = [item for item in expected if item.kind != "not_emitted"]
    negative_keys = {diagnostic_key(item) for item in expected if item.kind == "not_emitted"}
    expected_count = Counter(diagnostic_key(item) for item in expected_positive)
    actual_count = Counter(diagnostic_key(item) for item in actual)

    missing = list((expected_count - actual_count).elements())
    unexpected_keys = list((actual_count - expected_count).elements())
    unexpected = [
        format_diagnostic(item) + (" (not_emmited)" if item in negative_keys else "")
        for item in unexpected_keys
    ]
    leftover_count = Counter(unexpected_keys)
    for key in negative_keys:
        if actual_count[key] > 0 and leftover_count[key] == 0:
            unexpected.append(format_diagnostic(key) + " (not_emmited)")

    return [format_diagnostic(item) for item in missing], unexpected


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, default=default_compiler(), help="Path to cplc")
    parser.add_argument(
        "--tests-dir",
        type=Path,
        default=Path(__file__).resolve().parent,
        help="Directory with CSA test files",
    )
    parser.add_argument(
        "--test-file",
        action="append",
        default=[],
        type=Path,
        help="Run only the specified CSA test file (repeatable)",
    )
    args = parser.parse_args()

    compiler = args.compiler.resolve()
    tests_dir = args.tests_dir.resolve()
    test_files = (
        [test_file.resolve() for test_file in args.test_file]
        if args.test_file
        else sorted(tests_dir.rglob("*.cpl"))
    )
    failed = 0

    for test_file in test_files:
        text = test_file.read_text(encoding="utf-8")
        expected = parse_test_source(text, str(test_file))
        process = subprocess.run(
            [str(compiler), "--CSA", str(test_file)],
            capture_output=True,
            text=True,
        )
        actual = parse_csa_output(process.stdout)
        phase = test_phase(test_file, tests_dir)
        missing, unexpected = compare_diagnostics(expected, actual, phase)

        if process.returncode != 0:
            failed += 1
            print(f"{test_file.relative_to(tests_dir)}: compiler exited with code {process.returncode}")
            if process.stderr:
                print(f"  {process.stderr.rstrip()}")
            continue

        if not missing and not unexpected:
            continue

        failed += 1
        print(f"{test_file.relative_to(tests_dir)}:")
        for item in missing:
            print(f"  missing:    {item}")
        for item in unexpected:
            print(f"  unexpected: {item}")

    print(f"CSA tests: {len(test_files) - failed} passed, {failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
