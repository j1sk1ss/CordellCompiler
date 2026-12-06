"""``project.json`` multi-file project tests."""

import sys
import json

from pathlib import Path

from test_compiler_in_general import asm_arch as arch
from test_compiler_in_general.assembly import assemble_and_run
from test_compiler_in_general.log import append_log_section
from test_compiler_in_general.log import attach_failure_log, log
from test_compiler_in_general.log import cmd_to_str
from test_compiler_in_general.matching import make_diff
from test_compiler_in_general.matching import matches_expected, normalize_output
from test_compiler_in_general.annotations import format_duration
from test_compiler_in_general.process import capture_process
from test_compiler_in_general.process import compiler_failure_reason

PROJECT_MANIFEST_NAME = "project.json"


def project_manifest_for_source(path: Path) -> Path | None:
    """Return a manifest when *path* is a source owned by a project dir."""
    manifest = path.parent / PROJECT_MANIFEST_NAME
    return manifest if manifest.is_file() else None


def load_project_manifest(manifest_path: Path) -> dict:
    try:
        raw = json.loads(manifest_path.read_text(encoding="utf-8"))
    except Exception as ex:
        msg = f"{manifest_path}: failed to read project manifest: {ex}"
        raise ValueError(msg) from ex

    if not isinstance(raw, dict):
        msg = f"{manifest_path}: project manifest must be a JSON object"
        raise ValueError(msg)

    sources_raw = raw.get("sources")
    if not isinstance(sources_raw, list) or not sources_raw:
        msg = f"{manifest_path}: 'sources' must be a non-empty array"
        raise ValueError(msg)

    project_dir = manifest_path.parent.resolve()
    sources: list[Path] = []
    source_names: list[str] = []
    seen: set[Path] = set()

    for item in sources_raw:
        if not isinstance(item, str) or not item.strip():
            msg = f"{manifest_path}: every source must be a non-empty string"
            raise ValueError(msg)

        rel = Path(item)
        if rel.is_absolute():
            msg = f"{manifest_path}: source paths must be relative: {item}"
            raise ValueError(msg)

        source = (project_dir / rel).resolve()
        try:
            source.relative_to(project_dir)
        except ValueError:
            msg = f"{manifest_path}: source escapes project directory: {item}"
            raise ValueError(msg) from None

        if source.suffix != ".cpl":
            msg = f"{manifest_path}: project source is not a .cpl file: {item}"
            raise ValueError(msg)
        if not source.is_file():
            msg = f"{manifest_path}: project source does not exist: {item}"
            raise ValueError(msg)
        if source in seen:
            msg = f"{manifest_path}: duplicate project source: {item}"
            raise ValueError(msg)

        seen.add(source)
        sources.append(source)
        source_names.append(item)

    entry_raw = raw.get("entry")
    if entry_raw is None:
        if "main.cpl" in source_names:
            entry_raw = "main.cpl"
        else:
            entry_raw = source_names[-1]

    if not isinstance(entry_raw, str) or not entry_raw.strip():
        msg = f"{manifest_path}: 'entry' must be a source path string"
        raise ValueError(msg)

    entry = (project_dir / entry_raw).resolve()
    if entry not in seen:
        msg = f"{manifest_path}: entry '{entry_raw}' must be in 'sources'"
        raise ValueError(msg)

    expected_output = raw.get("expected_output", "")
    if not isinstance(expected_output, str):
        msg = f"{manifest_path}: 'expected_output' must be a string"
        raise ValueError(msg)

    expected_exit_code_raw = raw.get("expected_exit_code", 0)
    try:
        expected_exit_code = int(expected_exit_code_raw)
    except (TypeError, ValueError):
        msg = f"{manifest_path}: 'expected_exit_code' must be an integer"
        raise ValueError(msg) from None

    args_raw = raw.get("args", [])
    if not isinstance(args_raw, list) or not all(
        isinstance(arg, str) for arg in args_raw
    ):
        msg = f"{manifest_path}: 'args' must be an array of strings"
        raise ValueError(msg)

    link_args_raw = raw.get("link_args", [])
    if not isinstance(link_args_raw, list) or not all(
        isinstance(arg, str) for arg in link_args_raw
    ):
        msg = f"{manifest_path}: 'link_args' must be an array of strings"
        raise ValueError(msg)

    libs_raw = raw.get("libs", [])
    if not isinstance(libs_raw, list) or not all(
        isinstance(lib, str) for lib in libs_raw
    ):
        msg = f"{manifest_path}: 'libs' must be an array of strings"
        raise ValueError(msg)

    link_args = list(link_args_raw)
    link_args.extend(
        lib if lib.startswith("-l") else f"-l{lib}" for lib in libs_raw
    )

    return {
        "manifest_path": manifest_path.resolve(),
        "project_dir": project_dir,
        "sources": sources,
        "entry": entry,
        "expected_output": expected_output,
        "expected_exit_code": expected_exit_code,
        "args": list(args_raw),
        "link_args": link_args,
        "debug": bool(raw.get("debug", False)),
        "leak_trace": bool(raw.get("leak_trace", False)),
    }


def project_entry_from_manifest(manifest_path: Path) -> Path:
    return load_project_manifest(manifest_path)["entry"]


def project_test_for_source(path: Path) -> dict | None:
    manifest = project_manifest_for_source(path)
    if manifest is None:
        return None

    project = load_project_manifest(manifest)
    source = path.resolve()
    if source not in project["sources"]:
        return None
    return project


def project_result_failure(
    project: dict,
    reason: str,
    *,
    critical: bool = False,
) -> dict:
    return {
        "file": str(project["manifest_path"]),
        "ok": False,
        "critical": critical,
        "warning": False,
        "diff": reason,
        "metrics": None,
    }


def run_project_test(
    binary: str,
    binary_leak: str | None,
    project: dict,
    *,
    asm_arch: str | None = None,
) -> dict:
    """Compile all sources in one invocation and run the resulting asm."""
    manifest_path: Path = project["manifest_path"]
    project_dir: Path = project["project_dir"]
    sources: list[Path] = project["sources"]

    skip_reason = arch.host_asm_arch_skip_reason(asm_arch)
    if skip_reason is not None:
        return {
            "file": str(manifest_path),
            "asm_arch": asm_arch,
            "ok": True,
            "skipped": True,
            "critical": False,
            "warning": False,
            "diff": None,
            "metrics": f"{skip_reason}; host={sys.platform}",
        }

    chosen_bin = binary_leak if project["leak_trace"] and binary_leak else binary
    if project["leak_trace"] and not binary_leak:
        result = project_result_failure(
            project,
            "Project requests leak_trace, but leak-instrumented "
            "binary was not built.",
            critical=True,
        )
        result["asm_arch"] = asm_arch
        return result

    log_sections: list[tuple[str, str]] = []
    append_log_section(log_sections, "PROJECT MANIFEST", json.dumps({
        "manifest": str(manifest_path),
        "project_dir": str(project_dir),
        "sources": [str(p) for p in sources],
        "entry": str(project["entry"]),
        "expected_exit_code": project["expected_exit_code"],
        "args": project["args"],
        "link_args": project["link_args"],
        "asm_arch": asm_arch,
    }, ensure_ascii=False, indent=2))

    # Multi-file compiler CLI convention:
    #   compiler source1.cpl source2.cpl ... sourceN.cpl include_root
    # This is deliberately identical to the old CLI for N=1.
    compile_cmd = [str(chosen_bin), *[str(p) for p in sources],
                   str(project_dir)]
    log(f"[PROJECT] manifest: {manifest_path}")
    log(f"[PROJECT] compiler command: {cmd_to_str(compile_cmd)}")

    try:
        compiler_proc, compiler_elapsed = capture_process(compile_cmd)
    except Exception as ex:
        result = project_result_failure(
            project, f"Subprocess error: {ex}", critical=True,
        )
        result["asm_arch"] = asm_arch
        return result

    append_log_section(log_sections, "PROJECT COMPILER OUTPUT", "\n".join([
        f"command: {cmd_to_str(compile_cmd)}",
        f"exit_code: {compiler_proc.returncode}",
        f"elapsed: {compiler_elapsed:.6f}s",
        "output:",
        compiler_proc.stdout.rstrip("\n"),
    ]))

    if compiler_proc.returncode != 0:
        reason = compiler_failure_reason(
            compiler_proc.returncode, compile_cmd, compiler_proc.stdout,
        )
        result = project_result_failure(project, reason)
        result["asm_arch"] = asm_arch
        return attach_failure_log(result, manifest_path, log_sections)

    asm_ok, asm_output, outputs_by_run, exit_codes, program_elapsed = \
        assemble_and_run(
            compiler_proc.stdout,
            debug=project["debug"],
            runs=[project["args"]],
            link_args=project["link_args"],
            log_sections=log_sections,
            asm_arch=asm_arch,
        )

    if project["debug"] and asm_ok:
        return {
            "file": str(manifest_path),
            "asm_arch": asm_arch,
            "ok": True,
            "critical": False,
            "warning": False,
            "diff": None,
            "metrics": None,
        }

    if not asm_ok:
        result = project_result_failure(
            project, asm_output or "Assembly/link step failed",
        )
        result["asm_arch"] = asm_arch
        return attach_failure_log(result, manifest_path, log_sections)

    actual_output = (outputs_by_run or [asm_output or ""])[0]
    expected_output = project["expected_output"]
    output_ok, output_why = matches_expected(
        normalize_output(expected_output),
        normalize_output(actual_output),
    )

    actual_exit_code = exit_codes[0] if exit_codes else None
    exit_ok = actual_exit_code == project["expected_exit_code"]

    if output_ok and exit_ok:
        return {
            "file": str(manifest_path),
            "asm_arch": asm_arch,
            "expected": normalize_output(expected_output),
            "actual": normalize_output(actual_output),
            "ok": True,
            "critical": False,
            "warning": False,
            "diff": None,
            "metrics": (
                f"compiler={compiler_elapsed:.6f}s, "
                f"program={format_duration(program_elapsed)}"
            ),
        }

    reasons: list[str] = []
    if not output_ok:
        reasons.append(output_why or "Output mismatch")
        diff = make_diff(
            normalize_output(expected_output),
            normalize_output(actual_output),
        )
        if diff:
            reasons.append(diff)
    if not exit_ok:
        reasons.append(
            f"Exit code mismatch: expected "
            f"{project['expected_exit_code']}, actual {actual_exit_code}"
        )

    result = project_result_failure(project, "\n\n".join(reasons))
    result["asm_arch"] = asm_arch
    return attach_failure_log(result, manifest_path, log_sections)
