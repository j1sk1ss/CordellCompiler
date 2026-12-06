"""Output annotations, case blocks and measurement helpers."""

import re

_TRUE_ANNOTATION_VALUES = {"0", "false", "no", "off"}


def parse_output_annotations(
    expected_text: str,
) -> tuple[str, dict[str, str]]:
    annotations: dict[str, str] = {}
    kept_lines: list[str] = []

    for line in expected_text.splitlines():
        stripped = line.strip()
        if stripped.startswith("@"):
            body = stripped[1:].strip()
            if body:
                if "=" in body:
                    key, value = body.split("=", 1)
                    annotations[key.strip()] = value.strip()
                else:
                    annotations[body] = "true"
                continue
        kept_lines.append(line)

    return "\n".join(kept_lines).rstrip(), annotations


def annotation_enabled(annotations: dict[str, str], key: str) -> bool:
    if key not in annotations:
        return False

    value = annotations[key].strip().lower()
    return value not in _TRUE_ANNOTATION_VALUES


def parse_repeat_count(
    annotations: dict[str, str],
) -> tuple[int | None, str | None]:
    if "repeat" not in annotations:
        return 1, None

    raw = annotations["repeat"].strip()
    try:
        repeat = int(raw)
    except ValueError:
        return None, f"Invalid @repeat value: {raw}"

    if repeat <= 0:
        return None, f"@repeat must be a positive integer, got {repeat}"

    return repeat, None


def format_duration(seconds: float | None) -> str:
    if seconds is None:
        return "n/a"
    return f"{seconds:.6f}s"


def count_text_lines(text: str) -> int:
    if not text:
        return 0
    return len(text.splitlines())


def parse_output_case_blocks(
    expected_text: str,
) -> tuple[dict[int, dict[str, object]] | None, dict[str, str], str | None]:
    if "@case_index=" not in expected_text:
        return None, {}, None

    blocks_raw = re.split(r"(?m)^---\s*$", expected_text)
    cases: dict[int, dict[str, object]] = {}
    global_annotations: dict[str, str] = {}

    for block_raw in blocks_raw:
        block = block_raw.strip()
        if not block:
            continue

        block_expected, block_annotations = parse_output_annotations(block)

        if "case_index" not in block_annotations:
            if block_expected.strip():
                return None, {}, "Every case block must contain @case_index=N"

            global_annotations.update(block_annotations)
            continue

        try:
            case_index = int(block_annotations["case_index"])
        except ValueError:
            return None, {}, (
                f"Invalid @case_index value: {block_annotations['case_index']}"
            )

        if case_index in cases:
            return None, {}, f"Duplicate @case_index={case_index}"

        cases[case_index] = {
            "expected": block_expected,
            "annotations": block_annotations,
        }

    return cases, global_annotations, None


def check_single_case(
    expected_text: str,
    actual_text: str,
    annotations: dict[str, str],
    actual_exit_code: int | None,
) -> tuple[bool, str | None]:
    from test_compiler_in_general.matching import matches_expected, normalize_output

    ok, why = matches_expected(
        normalize_output(expected_text),
        normalize_output(actual_text),
    )

    if not ok:
        return False, why

    if "exit_code" in annotations:
        if actual_exit_code is None:
            return False, (
                "Annotation @exit_code is supported only for executable runs"
            )

        try:
            expected_exit_code = int(annotations["exit_code"])
        except ValueError:
            return False, f"Invalid @exit_code value: {annotations['exit_code']}"

        if actual_exit_code != expected_exit_code:
            return False, (
                f"Exit code mismatch: "
                f"expected {expected_exit_code}, actual {actual_exit_code}"
            )

    return True, None


def check_output_annotations(
    flags: dict,
    actual_exit_codes: list[int] | None,
) -> tuple[bool, str | None]:
    annotations = flags.get("output_annotations", {})

    if "case_index" in annotations:
        return False, (
            "Global @case_index is not supported; "
            "use case blocks separated by ---"
        )

    if "exit_code" in annotations:
        if actual_exit_codes is None:
            return False, (
                "Annotation @exit_code is supported only for executable runs"
            )

        try:
            expected_exit_code = int(annotations["exit_code"])
        except ValueError:
            return False, f"Invalid @exit_code value: {annotations['exit_code']}"

        if len(actual_exit_codes) != 1:
            return False, (
                f"@exit_code expects exactly one run, "
                f"got {len(actual_exit_codes)}"
            )

        if actual_exit_codes[0] != expected_exit_code:
            return False, (
                f"Exit code mismatch: "
                f"expected {expected_exit_code}, actual {actual_exit_codes[0]}"
            )

    return True, None


def count_output_lines(expected: str, flags: dict) -> int:
    case_blocks = flags.get("output_case_blocks")
    if case_blocks is not None:
        total = 0
        for case_index in sorted(case_blocks):
            total += count_text_lines(case_blocks[case_index]["expected"])
        return total

    return count_text_lines(expected)


def build_measure_info(
    measure_time: bool,
    test_elapsed: float,
    program_elapsed: float | None,
    measure_lines: bool,
    input_lines: int,
    output_lines: int,
) -> str | None:
    parts: list[str] = []

    if measure_time:
        parts.append(f"test={format_duration(test_elapsed)}")
        if program_elapsed is not None:
            parts.append(f"program={format_duration(program_elapsed)}")

    if measure_lines:
        parts.append(f"input_lines={input_lines}")
        parts.append(f"output_lines={output_lines}")

    if not parts:
        return None

    return ", ".join(parts)


def make_case_failure(
    case_index: int,
    case_expected: str,
    case_actual: str,
    case_reason: str,
) -> str:
    from test_compiler_in_general.matching import make_diff, normalize_output

    expected_n = normalize_output(case_expected)
    actual_n = normalize_output(case_actual)

    parts = [f"Case {case_index} failed: {case_reason}"]
    diff = make_diff(expected_n, actual_n)
    if diff:
        parts.append("")
        parts.append(diff)

    return "\n".join(parts)
