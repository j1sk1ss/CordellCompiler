"""nasm assembly, linking and executable runs for RUN_ASM tests."""

import json
import sys
import tempfile

from pathlib import Path

from test_compiler_in_general import asm_arch as arch
from test_compiler_in_general.log import append_log_section
from test_compiler_in_general.log import cmd_to_str, log
from test_compiler_in_general.process import capture_process
from test_compiler_in_general.process import debugger_cmd, pick_debugger
from test_compiler_in_general.process import run_interactive_command


def assemble_and_run(
    asm_text: str,
    debug: bool,
    runs: list[list[str]] | None = None,
    link_args: list[str] | None = None,
    log_sections: list[tuple[str, str]] | None = None,
    asm_arch: str | None = None,
) -> tuple[bool, str | None, list[str] | None, list[int] | None, float | None]:
    with tempfile.TemporaryDirectory(prefix="cpl_asm_") as tmp_dir:
        tmp_dir_path = Path(tmp_dir)

        asm_path = tmp_dir_path / "program.asm"
        obj_path = tmp_dir_path / "program.o"
        exe_path = tmp_dir_path / "program.out"

        log(f"[ASM] temporary asm: {asm_path}")
        log(f"[ASM] object file: {obj_path}")
        log(f"[ASM] executable path: {exe_path}")

        if log_sections is not None:
            append_log_section(log_sections, "ASM PATHS", json.dumps({
                "asm_path": str(asm_path),
                "obj_path": str(obj_path),
                "exe_path": str(exe_path),
            }, ensure_ascii=False, indent=2))

        asm_path.write_text(asm_text, encoding="utf-8")

        skip_reason = arch.host_asm_arch_skip_reason(asm_arch)
        if skip_reason is not None:
            return (False, f"{skip_reason}; host={sys.platform}",
                    None, None, None)

        nasm_format = arch.nasm_format_for(asm_arch)

        nasm_cmd = ["nasm", "-f", nasm_format]
        if debug:
            nasm_cmd.append("-g")
        nasm_cmd.extend([str(asm_path), "-o", str(obj_path)])

        log(f"[ASM] assembling command: {cmd_to_str(nasm_cmd)}")
        nasm_proc, _ = capture_process(nasm_cmd)
        if log_sections is not None:
            append_log_section(log_sections, "ASM ASSEMBLE", "\n".join([
                f"command: {cmd_to_str(nasm_cmd)}",
                f"exit_code: {nasm_proc.returncode}",
                "output:",
                nasm_proc.stdout.rstrip("\n"),
            ]))
        if nasm_proc.returncode != 0:
            return False, nasm_proc.stdout, None, None, None

        extra_link_args = link_args or []

        if arch.is_macho_link_target(asm_arch):
            link_cmd = [
                "ld",
                "-e", "_main",
                "-macos_version_min", "10.13",
                "-lSystem",
                "-o", str(exe_path),
                str(obj_path),
                *extra_link_args,
            ]
        elif asm_arch == "i386_nasm_gnu":
            link_cmd = [
                "ld",
                "-e", "_main",
                "-m", "elf_i386",
                "-o", str(exe_path),
                str(obj_path),
                *extra_link_args,
            ]
        else:
            link_cmd = [
                "ld",
                "-e", "_main",
                "-o", str(exe_path),
                str(obj_path),
                *extra_link_args,
            ]

        log(f"[ASM] linking command: {cmd_to_str(link_cmd)}")
        link_proc, _ = capture_process(link_cmd)
        if log_sections is not None:
            append_log_section(log_sections, "ASM LINK", "\n".join([
                f"command: {cmd_to_str(link_cmd)}",
                f"exit_code: {link_proc.returncode}",
                "output:",
                link_proc.stdout.rstrip("\n"),
            ]))
        if link_proc.returncode != 0:
            return False, link_proc.stdout, None, None, None

        run_cases = runs or [[]]

        if debug:
            debug_args = run_cases[0] if run_cases else []
            debug_cmd = debugger_cmd(pick_debugger(), str(exe_path), debug_args)

            log(f"[ASM] starting debugger for executable: {exe_path}")
            log(f"[ASM] debugger command: {cmd_to_str(debug_cmd)}")
            if log_sections is not None:
                append_log_section(log_sections, "ASM DEBUG", "\n".join([
                    f"command: {cmd_to_str(debug_cmd)}",
                    "interactive debugger session was started",
                ]))
            run_interactive_command(debug_cmd)
            return True, None, None, None, None

        outputs: list[str] = []
        exit_codes: list[int] = []
        program_elapsed = 0.0

        for run_index, run_args in enumerate(run_cases):
            run_cmd = [str(exe_path), *run_args]
            log(
                f"[ASM] run #{run_index}: "
                f"executable={exe_path} args={run_args}"
            )
            run_proc, run_elapsed = capture_process(run_cmd)
            outputs.append(run_proc.stdout.rstrip("\n"))
            exit_codes.append(run_proc.returncode)
            program_elapsed += run_elapsed
            if log_sections is not None:
                append_log_section(
                    log_sections,
                    f"ASM RUN #{run_index}",
                    "\n".join([
                        f"command: {cmd_to_str(run_cmd)}",
                        f"exit_code: {run_proc.returncode}",
                        f"elapsed: {run_elapsed:.6f}s",
                        "output:",
                        run_proc.stdout.rstrip("\n"),
                    ]),
                )

        return True, "\n".join(outputs), outputs, exit_codes, program_elapsed
