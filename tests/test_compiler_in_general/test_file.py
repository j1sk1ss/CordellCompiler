"""Test file parsing and OUTPUT block rewriting."""

from pathlib import Path

from test_compiler_in_general.annotations import parse_output_case_blocks
from test_compiler_in_general.annotations import parse_output_annotations
from test_compiler_in_general.directives import default_flags, parse_directive_line

OUTPUT_MARKER = ":/ OUTPUT"


def parse_test_file(path: Path) -> tuple[str, str, dict]:
    text = path.read_text(encoding="utf-8")
    flags = default_flags()

    lines = text.splitlines()
    header_processed = []
    for line in lines:
        if parse_directive_line(line, flags):
            continue
        header_processed.append(line)

    text = "\n".join(header_processed)

    if OUTPUT_MARKER not in text:
        raise ValueError(f"{path}: OUTPUT block not found")

    before, after = text.split(OUTPUT_MARKER, 1)
    after = after.lstrip()

    if not after.endswith("/:"):
        raise ValueError(f"{path}: OUTPUT block must end with '/:'")

    raw_expected = after[:-2].rstrip()
    output_case_blocks, output_annotations, case_error = (
        parse_output_case_blocks(raw_expected)
    )
    if case_error:
        raise ValueError(f"{path}: {case_error}")

    if output_case_blocks is not None:
        flags["output_case_blocks"] = output_case_blocks
        expected = raw_expected
        flags["output_annotations"] = output_annotations
    else:
        expected, output_annotations = parse_output_annotations(raw_expected)
        flags["output_annotations"] = output_annotations

    return before.rstrip(), expected, flags


def rewrite_test_output(path: Path, actual_output: str) -> None:
    text = path.read_text(encoding="utf-8")

    lines = []
    for line in text.splitlines():
        if line.strip() == ": REWRITE :":
            continue
        lines.append(line)

    text_wo_rewrite = "\n".join(lines)

    if OUTPUT_MARKER not in text_wo_rewrite:
        raise ValueError(f"{path}: OUTPUT block not found")

    before, _ = text_wo_rewrite.split(OUTPUT_MARKER, 1)
    before = before.rstrip()
    actual_output = actual_output.rstrip()

    rewritten = f"{before}\n\n{OUTPUT_MARKER}\n"
    if actual_output:
        rewritten += actual_output + "\n"
    rewritten += "/:"

    path.write_text(rewritten, encoding="utf-8")
