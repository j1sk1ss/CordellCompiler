"""Command line entry and build/test orchestration."""

import os
import sys
import json
import io
import argparse

from pathlib import Path
from contextlib import redirect_stdout, redirect_stderr

from tqdm import tqdm

from test_compiler_in_general.builder import CCBuilder, CCBuilderConfig, default_compiler

from test_compiler_in_general import discovery
from test_compiler_in_general.asm_arch import format_current_asm_arch
from test_compiler_in_general.asm_arch import format_result_subject
from test_compiler_in_general.log import log, show_skipped_tests
from test_compiler_in_general.log import verbose_logs, write_captured_output
from test_compiler_in_general.projects import PROJECT_MANIFEST_NAME
from test_compiler_in_general.projects import project_test_for_source
from test_compiler_in_general.runner import run_test
from test_compiler_in_general.projects import run_project_test


def _build_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Compiler simple unit testing script",
    )
    parser.add_argument("--output-dir", default="./bin")
    parser.add_argument("--path", required=True, help="Unit test path")
    parser.add_argument("--base", default="../")
    parser.add_argument("--compiler", default=default_compiler())
    parser.add_argument(
        "--force-rewrite",
        action="store_true",
        help="Rewrite OUTPUT blocks for all tests",
    )
    return parser.parse_args()


def _needs_leak_binary(
    cpl_files: list[Path],
) -> bool:
    for cpl in cpl_files:
        try:
            project = project_test_for_source(cpl)
            if project is not None:
                if project["leak_trace"]:
                    return True
            elif ": LEAK_TRACE :" in cpl.read_text(encoding="utf-8"):
                return True
        except Exception:
            pass

    return False


def _run_build_jobs(
    args: argparse.Namespace,
    test_top: Path,
    build_jobs: list[tuple[Path, str | None, Path]],
    cpl_files_by_root: dict[Path, list[Path]],
) -> None:
    results: list[dict] = []
    failed_modules = 0

    compile_pbar = tqdm(
        total=len(build_jobs),
        desc="Modules compiled",
        unit="module",
        dynamic_ncols=True,
        position=0,
        disable=not verbose_logs(),
    )

    for root, asm_arch, base in build_jobs:
        rel: Path = root.relative_to(test_top)
        module_out_dir: Path = Path(args.output_dir) / rel
        if asm_arch is not None:
            module_out_dir = module_out_dir / asm_arch
        os.makedirs(module_out_dir, exist_ok=True)

        deps = root / "dependencies.json"

        log(f"[BUILD] module root: {root}")
        log(f"[BUILD] asm arch: {asm_arch or 'base'}")
        log(f"[BUILD] base source: {base}")
        log(f"[BUILD] dependencies: {deps}")
        log(f"[BUILD] output dir: {module_out_dir}")

        with deps.open("r", encoding="utf-8") as f:
            bconf_raw = json.load(f)

        bconf = CCBuilderConfig(
            include=args.base,
            target="unit_test",
            config=bconf_raw,
            compiler=args.compiler,
        )

        builder = CCBuilder(settings=bconf)
        buf = io.StringIO()
        with redirect_stdout(buf), redirect_stderr(buf):
            binary: str | None = builder.build(
                test_file=str(base),
                output_dir=str(module_out_dir),
                extra_flags=[
                    "Wno-int-conversion",
                    "Wno-unused-function",
                    "Wno-ignored-qualifiers",
                ],
            )
        out: str = buf.getvalue()
        compile_pbar.update(1)

        if not binary:
            print(
                f"Failed to build module {root} "
                f"[{format_current_asm_arch(asm_arch)}], "
                "skipping its tests.",
                file=sys.stderr,
            )
            write_captured_output(out)
            failed_modules += 1
            continue
        elif verbose_logs():
            write_captured_output(out)

        log(f"[BUILD] executable path: {binary}")

        cpl_files: list[Path] = cpl_files_by_root[root]

        binary_leak: str | None = None
        if _needs_leak_binary(cpl_files):
            leak_out_dir = module_out_dir / "_leak"
            os.makedirs(leak_out_dir, exist_ok=True)
            log(f"[BUILD] building leak binary in: {leak_out_dir}")
            buf = io.StringIO()
            with redirect_stdout(buf), redirect_stderr(buf):
                binary_leak = builder.build(
                    test_file=str(base),
                    output_dir=str(leak_out_dir),
                    extra_flags=[
                        "Wno-int-conversion",
                        "Wno-unused-function",
                        "DMEM_OPERATION_LOGS",
                    ],
                )
            out = buf.getvalue()
            if verbose_logs():
                write_captured_output(out)
            if binary_leak:
                log(f"[BUILD] leak executable path: {binary_leak}")
            elif out:
                write_captured_output(out)

        if not cpl_files:
            print(f"Module {root} has no .cpl files to test.")

        for cpl in tqdm(
            cpl_files,
            desc=f"Module {rel}",
            leave=False,
            position=1,
            disable=not verbose_logs(),
        ):
            try:
                project = project_test_for_source(cpl)
            except Exception as ex:
                results.append({
                    "file": str(cpl.parent / PROJECT_MANIFEST_NAME),
                    "asm_arch": asm_arch,
                    "ok": False,
                    "critical": True,
                    "warning": False,
                    "diff": str(ex),
                    "metrics": None,
                })
                continue

            if project is not None:
                results.append(run_project_test(
                    binary,
                    binary_leak,
                    project,
                    asm_arch=asm_arch,
                ))
            else:
                results.append(run_test(
                    binary,
                    binary_leak,
                    cpl,
                    force_rewrite=args.force_rewrite,
                    asm_arch=asm_arch,
                ))

    compile_pbar.close()
    _print_summary(results, failed_modules)


def _print_summary(results: list[dict], failed_modules: int) -> None:
    passed = 0
    failed = 0
    skipped = 0
    critical_failed = False

    for r in results:
        metrics_suffix = f" [{r['metrics']}]" if r.get("metrics") else ""
        if r.get("skipped", False):
            skipped += 1
            if show_skipped_tests():
                print(f"Skipped: {format_result_subject(r)}{metrics_suffix}")
        elif r.get("ok", False):
            passed += 1
            print(f"Succeed: {format_result_subject(r)}{metrics_suffix}")
        else:
            failed += 1
            if r.get("warning", False):
                print(f"\nWarning (BUG): "
                      f"{format_result_subject(r)}{metrics_suffix}")
                print(r["diff"])
            elif r.get("critical", False):
                print(f"\nCRITICAL (BLOCK_TEST): "
                      f"{format_result_subject(r)}{metrics_suffix}")
                print(r["diff"])
                critical_failed = True
            else:
                print(f"\nFailed: {format_result_subject(r)}{metrics_suffix}")
                print(r["diff"])

    print(
        f"\nSummary: {len(results)} tests run, {passed} passed, "
        f"{skipped} skipped, {failed} failed, "
        f"{failed_modules} modules failed to build."
    )
    if critical_failed:
        print("\nCritical failure detected. Stopping immediately.")
        sys.exit(2)

    if failed > 0 or failed_modules > 0:
        sys.exit(1)


def main() -> None:
    args = _build_arguments()

    test_top, all_roots, cpl_scope_by_root = discovery.resolve_test_selection(
        Path(args.path)
    )

    os.makedirs(args.output_dir, exist_ok=True)

    if not all_roots:
        print(
            f"No test modules found (no base.c/architecture base + "
            f"dependencies.json) under {test_top}",
            file=sys.stderr,
        )
        sys.exit(1)

    all_roots_set: set[Path] = set(all_roots)
    cpl_files_by_root = discovery.select_cpl_files_for_roots(
        all_roots, cpl_scope_by_root, all_roots_set,
    )

    selected_by_root = {
        root: discovery.select_only_this_tests(cpl_files)
        for root, cpl_files in cpl_files_by_root.items()
    }

    only_this_active = any(selected_by_root[root] for root in all_roots)
    if only_this_active:
        cpl_files_by_root = selected_by_root
        selected_count = sum(
            len(cpl_files) for cpl_files in cpl_files_by_root.values()
        )
        log(f"[ONLY_THIS] selected tests: {selected_count}")

    build_jobs = discovery.build_jobs_for_roots(
        all_roots, cpl_files_by_root, only_this_active,
    )

    _run_build_jobs(args, test_top, build_jobs, cpl_files_by_root)


if __name__ == "__main__":
    main()
