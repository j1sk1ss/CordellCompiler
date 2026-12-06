"""Per-test execution loop: compile, run, compare with expected output."""

import os
import sys
import json
import time
import tempfile

from pathlib import Path

from test_compiler_in_general import asm_arch as arch
from test_compiler_in_general.annotations import annotation_enabled
from test_compiler_in_general.annotations import build_measure_info
from test_compiler_in_general.annotations import check_output_annotations
from test_compiler_in_general.annotations import check_single_case
from test_compiler_in_general.annotations import count_output_lines
from test_compiler_in_general.annotations import count_text_lines
from test_compiler_in_general.annotations import make_case_failure
from test_compiler_in_general.annotations import parse_repeat_count
from test_compiler_in_general.assembly import assemble_and_run
from test_compiler_in_general.log import append_log_section
from test_compiler_in_general.log import attach_failure_log, is_ci, log
from test_compiler_in_general.log import cmd_to_str
from test_compiler_in_general.matching import make_diff
from test_compiler_in_general.matching import matches_expected, normalize_output
from test_compiler_in_general.process import capture_process
from test_compiler_in_general.process import compiler_failure_reason
from test_compiler_in_general.process import debugger_cmd, pick_debugger
from test_compiler_in_general.process import run_interactive_command
from test_compiler_in_general.test_file import parse_test_file
from test_compiler_in_general.test_file import rewrite_test_output


def _make_result(
    test_file: Path,
    *,
    ok: bool,
    critical: bool = False,
    warning: bool = False,
    diff: str | None = None,
    metrics: str | None = None,
    expected: str | None = None,
    actual: str | None = None,
    test_elapsed: float | None = None,
    program_elapsed: float | None = None,
    input_lines: int = 0,
    output_lines: int = 0,
) -> dict:
    result = {
        "file": str(test_file),
        "ok": ok,
        "critical": critical,
        "warning": warning,
        "diff": diff,
        "metrics": metrics,
        "_test_elapsed": test_elapsed,
        "_program_elapsed": program_elapsed,
        "_input_lines": input_lines,
        "_output_lines": output_lines,
    }
    if expected is not None:
        result["expected"] = expected
    if actual is not None:
        result["actual"] = actual
    return result


def _strip_private_keys(result: dict) -> dict:
    result.pop("_test_elapsed", None)
    result.pop("_program_elapsed", None)
    result.pop("_input_lines", None)
    result.pop("_output_lines", None)
    return result


def run_test_once(
    binary: str,
    binary_leak: str | None,
    test_file: Path,
    code: str,
    expected: str,
    flags: dict,
    measure_time: bool,
    measure_lines: bool,
    input_lines: int,
    initial_output_lines: int,
    asm_arch: str | None = None,
) -> dict:
    output_lines = initial_output_lines
    test_started_at = time.perf_counter()
    program_elapsed: float | None = None
    log_sections: list[tuple[str, str]] = []

    def metrics() -> str | None:
        return build_measure_info(
            measure_time,
            time.perf_counter() - test_started_at,
            program_elapsed,
            measure_lines,
            input_lines,
            output_lines,
        )

    def early_result(**kwargs) -> dict:
        nonlocal output_lines
        output_lines = kwargs.pop("output_lines", output_lines)
        result = _make_result(
            test_file,
            metrics=metrics(),
            test_elapsed=time.perf_counter() - test_started_at,
            program_elapsed=program_elapsed,
            input_lines=input_lines,
            output_lines=output_lines,
            **kwargs,
        )
        if not result["ok"]:
            return attach_failure_log(result, test_file, log_sections)
        return result

    append_log_section(log_sections, "TEST INFO", json.dumps({
        "test_file": str(test_file),
        "binary": str(binary),
        "binary_leak": str(binary_leak) if binary_leak else None,
        "asm_arch": asm_arch,
        "measure_time": measure_time,
        "measure_lines": measure_lines,
        "input_lines": input_lines,
        "expected_output_lines": initial_output_lines,
    }, ensure_ascii=False, indent=2))
    append_log_section(
        log_sections, "FLAGS",
        json.dumps(flags, ensure_ascii=False, indent=2, default=str),
    )
    append_log_section(log_sections, "SOURCE CODE", code)
    append_log_section(log_sections, "EXPECTED OUTPUT", expected)

    log(f"[TEST] starting: {test_file}")

    chosen_bin = binary
    if flags["leak_trace"]:
        if not binary_leak:
            return early_result(
                ok=False,
                critical=True,
                diff=("LEAK_TRACE requested, but leak-instrumented "
                      "binary was not built."),
            )
        chosen_bin = binary_leak

    with tempfile.NamedTemporaryFile(
        mode="w", suffix=".cpl", encoding="utf-8", delete=False,
    ) as tmp:
        tmp.write(code)
        tmp_path = tmp.name

    log(f"[TEST] temp source path: {tmp_path}")
    log(f"[TEST] executable path: {chosen_bin}")
    append_log_section(log_sections, "TEMP FILE", json.dumps({
        "tmp_source_path": tmp_path,
        "chosen_binary": str(chosen_bin),
    }, ensure_ascii=False, indent=2))

    try:
        actual_output = ""
        actual_outputs_by_run: list[str] | None = None
        actual_exit_codes: list[int] | None = None

        if flags["run_asm"] or flags["run_asm_debug"]:
            compile_cmd = [str(chosen_bin), str(tmp_path), str(test_file.parent)]
            log(f"[TEST] compiler command: {cmd_to_str(compile_cmd)}")
            compiler_proc, compiler_elapsed = capture_process(compile_cmd)
            output_lines = count_text_lines(compiler_proc.stdout)
            append_log_section(log_sections, "COMPILER OUTPUT", "\n".join([
                f"command: {cmd_to_str(compile_cmd)}",
                f"exit_code: {compiler_proc.returncode}",
                f"elapsed: {compiler_elapsed:.6f}s",
                "output:",
                compiler_proc.stdout.rstrip("\n"),
            ]))

            if compiler_proc.returncode != 0:
                reason = compiler_failure_reason(
                    compiler_proc.returncode, compile_cmd,
                    compiler_proc.stdout,
                )
                return early_result(
                    ok=False,
                    critical=flags["block_test"] and not flags["bug"],
                    warning=flags["bug"],
                    diff=reason,
                    output_lines=output_lines,
                )

            asm_ok, asm_output, actual_outputs_by_run, actual_exit_codes, \
                program_elapsed = assemble_and_run(
                    compiler_proc.stdout,
                    debug=flags["run_asm_debug"],
                    runs=flags["run_asm_cases"],
                    link_args=flags["run_asm_link_args"],
                    log_sections=log_sections,
                    asm_arch=asm_arch,
                )

            if flags["run_asm_debug"] and asm_ok:
                return early_result(
                    ok=True,
                    output_lines=output_lines,
                )

            actual_output = asm_output or ""
            if actual_outputs_by_run is None:
                actual_outputs_by_run = [""] * len(flags["run_asm_cases"])

        else:
            cmd = [str(chosen_bin), str(tmp_path), str(test_file.parent)]
            log(f"[TEST] run command: {cmd_to_str(cmd)}")

            if flags["test_debug"]:
                cmd = debugger_cmd(
                    pick_debugger(), str(binary),
                    [str(tmp_path), str(test_file.parent)],
                )

                log(f"[TEST] debugger command: {cmd_to_str(cmd)}")
                append_log_section(log_sections, "DEBUGGER", "\n".join([
                    f"command: {cmd_to_str(cmd)}",
                    "interactive debugger session was started",
                ]))
                run_interactive_command(cmd)
                return early_result(ok=True)

            proc, run_elapsed = capture_process(cmd)
            actual_output = proc.stdout
            actual_outputs_by_run = [proc.stdout]
            actual_exit_codes = [proc.returncode]
            append_log_section(log_sections, "PROGRAM OUTPUT", "\n".join([
                f"command: {cmd_to_str(cmd)}",
                f"exit_code: {proc.returncode}",
                f"elapsed: {run_elapsed:.6f}s",
                "output:",
                proc.stdout.rstrip("\n"),
            ]))

    except Exception as ex:
        append_log_section(log_sections, "EXCEPTION", repr(ex))
        return early_result(
            ok=False,
            critical=True,
            diff=f"Subprocess error: {ex}",
        )
    finally:
        if os.path.exists(tmp_path):
            os.remove(tmp_path)

    expected_n = normalize_output(expected)
    actual_n = normalize_output(actual_output)

    append_log_section(log_sections, "NORMALIZED OUTPUT", actual_n)
    append_log_section(log_sections, "EXIT CODES", json.dumps({
        "actual_exit_codes": actual_exit_codes,
    }, ensure_ascii=False, indent=2))

    if flags["rewrite"]:
        rewrite_test_output(test_file, actual_n)
        return early_result(
            ok=True,
            expected=expected_n,
            actual=actual_n,
        )

    ok, why = _compare_case_blocks_or_plain(
        flags,
        expected_n,
        actual_n,
        actual_exit_codes,
        actual_outputs_by_run,
    )

    if flags["leak_trace"]:
        _run_leak_analysis(actual_output)

    critical = False
    warning = False

    if not ok:
        if flags["bug"]:
            warning = True
        elif flags["block_test"]:
            critical = True

    diff_text = None
    if not ok:
        if flags.get("output_case_blocks") is not None:
            diff_text = why
        else:
            diff_text = why + "\n\n" + make_diff(expected_n, actual_n)

    return early_result(
        ok=ok,
        critical=critical,
        warning=warning,
        diff=diff_text,
        expected=expected_n,
        actual=actual_n,
    )


def _compare_case_blocks_or_plain(
    flags: dict,
    expected_n: str,
    actual_n: str,
    actual_exit_codes: list[int] | None,
    actual_outputs_by_run: list[str] | None,
) -> tuple[bool, str | None]:
    case_blocks = flags.get("output_case_blocks")

    if case_blocks is None:
        annotations_ok, annotations_why = check_output_annotations(
            flags, actual_exit_codes,
        )

        ok, why = matches_expected(expected_n, actual_n)

        if ok and not annotations_ok:
            ok = False
            why = annotations_why
        return ok, why

    if actual_exit_codes is None:
        return False, "Case blocks require executable runs"

    run_cases = flags["run_asm_cases"]
    if len(actual_exit_codes) != len(run_cases):
        return False, (
            f"Case count mismatch: expected {len(run_cases)} runs, "
            f"got {len(actual_exit_codes)}"
        )

    missing = [i for i in range(len(run_cases)) if i not in case_blocks]
    extra = sorted(i for i in case_blocks if i < 0 or i >= len(run_cases))
    if missing:
        return False, "Missing case blocks for indexes: " + ", ".join(
            map(str, missing)
        )
    if extra:
        return False, "Unexpected case indexes: " + ", ".join(map(str, extra))

    reasons: list[str] = []
    actual_outputs = actual_outputs_by_run or []
    for i in range(len(run_cases)):
        case = case_blocks[i]
        case_actual = actual_outputs[i] if i < len(actual_outputs) else ""
        case_ok, case_why = check_single_case(
            expected_text=case["expected"],
            actual_text=case_actual,
            annotations=case["annotations"],
            actual_exit_code=actual_exit_codes[i],
        )
        if not case_ok:
            reasons.append(make_case_failure(
                case_index=i,
                case_expected=case["expected"],
                case_actual=case_actual,
                case_reason=case_why or "Unknown case failure",
            ))

    return True, ("\n\n".join(reasons) if reasons else None)


def _run_leak_analysis(actual_output: str) -> None:
    try:
        from tests.tools.leaks import find_leaks
    except ImportError:
        from tools.leaks import find_leaks

    with tempfile.NamedTemporaryFile(
        mode="w", suffix=".mem.log", encoding="utf-8", delete=False,
    ) as lf:
        lf.write(actual_output)
        log_path = lf.name
    try:
        print("Trying to determine leaks...")
        find_leaks(path=log_path)
    finally:
        if os.path.exists(log_path):
            os.remove(log_path)


def run_test(
    binary: str,
    binary_leak: str | None,
    test_file: Path,
    *,
    force_rewrite: bool = False,
    asm_arch: str | None = None,
) -> dict:
    code, expected, flags = parse_test_file(test_file)
    if force_rewrite:
        flags["rewrite"] = True

    if not arch.test_matches_asm_arch(flags, asm_arch):
        return {
            "file": str(test_file),
            "asm_arch": asm_arch,
            "ok": True,
            "skipped": True,
            "critical": False,
            "warning": False,
            "diff": None,
            "metrics": (
                f"ASM_ARCH={arch.format_asm_arches(flags.get('asm_arches'))}, "
                f"current={asm_arch}"
            ),
        }

    if flags["run_asm"] or flags["run_asm_debug"]:
        skip_reason = arch.host_asm_arch_skip_reason(asm_arch)
        if skip_reason is not None:
            return {
                "file": str(test_file),
                "asm_arch": asm_arch,
                "ok": True,
                "skipped": True,
                "critical": False,
                "warning": False,
                "diff": None,
                "metrics": f"{skip_reason}; host={sys.platform}",
            }

    if is_ci() and (flags["test_debug"] or flags["run_asm_debug"]):
        return {
            "file": str(test_file),
            "asm_arch": asm_arch,
            "ok": True,
            "skipped": True,
            "critical": False,
            "warning": False,
            "diff": None,
            "metrics": "interactive debug test skipped in CI",
        }

    annotations = flags.get("output_annotations", {})
    measure_time = annotation_enabled(annotations, "measure_time")
    measure_lines = annotation_enabled(annotations, "measure_lines")
    repeat_count, repeat_error = parse_repeat_count(annotations)
    input_lines = count_text_lines(code)
    initial_output_lines = count_output_lines(expected, flags)

    if repeat_error is not None:
        return {
            "file": str(test_file),
            "asm_arch": asm_arch,
            "ok": False,
            "critical": True,
            "warning": False,
            "diff": repeat_error,
            "metrics": build_measure_info(
                measure_time, 0.0, None, measure_lines,
                input_lines, initial_output_lines,
            ),
        }

    def run_once() -> dict:
        return run_test_once(
            binary=binary,
            binary_leak=binary_leak,
            test_file=test_file,
            code=code,
            expected=expected,
            flags=flags,
            measure_time=measure_time,
            measure_lines=measure_lines,
            input_lines=input_lines,
            initial_output_lines=initial_output_lines,
            asm_arch=asm_arch,
        )

    if repeat_count == 1:
        result = run_once()
        result["asm_arch"] = asm_arch
        return _strip_private_keys(result)

    repeated_results: list[dict] = []
    for repeat_index in range(repeat_count):
        log(
            f"[TEST] repeat {repeat_index + 1}/{repeat_count}: {test_file}"
        )
        result = run_once()
        repeated_results.append(result)
        if not result.get("ok", False):
            diff = result.get("diff")
            prefix = f"Repeat {repeat_index + 1}/{repeat_count} failed"
            result["diff"] = prefix if not diff else f"{prefix}\n{diff}"
            result["asm_arch"] = asm_arch
            return _strip_private_keys(result)

    avg_test_elapsed = (
        sum(float(r.get("_test_elapsed", 0.0) or 0.0) for r in repeated_results)
        / repeat_count
    )
    program_values = [
        r.get("_program_elapsed") for r in repeated_results
        if r.get("_program_elapsed") is not None
    ]
    avg_program_elapsed = None
    if program_values:
        avg_program_elapsed = (
            sum(float(v) for v in program_values) / len(program_values)
        )

    output_lines = int(
        repeated_results[-1].get("_output_lines", initial_output_lines)
    )
    final_result = dict(repeated_results[-1])
    final_result["asm_arch"] = asm_arch
    final_result["metrics"] = build_measure_info(
        measure_time,
        avg_test_elapsed,
        avg_program_elapsed,
        measure_lines,
        input_lines,
        output_lines,
    )
    return _strip_private_keys(final_result)
