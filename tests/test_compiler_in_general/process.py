"""Subprocess helpers for running and debugging test executables."""

import time
import signal
import subprocess
import sys


def capture_process(cmd: list[str]) -> tuple[subprocess.CompletedProcess, float]:
    started_at = time.perf_counter()
    proc = subprocess.run(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )
    elapsed = time.perf_counter() - started_at
    return proc, elapsed


def run_interactive_command(cmd: list[str]) -> int:
    from test_compiler_in_general.log import log

    log(
        "[DEBUG] interactive session started; "
        "Ctrl+C will be handled by the debugger, not by the Python runner"
    )
    sys.stdout.flush()
    sys.stderr.flush()

    old_sigint = signal.getsignal(signal.SIGINT)
    try:
        signal.signal(signal.SIGINT, signal.SIG_IGN)
        return subprocess.run(cmd).returncode
    finally:
        signal.signal(signal.SIGINT, old_sigint)


def pick_debugger() -> str:
    return "lldb" if sys.platform == "darwin" else "gdb"


def debugger_cmd(debugger: str, target: str, args: list[str]) -> list[str]:
    if debugger == "gdb":
        return [debugger, "--args", target, *args]
    return [debugger, "--", target, *args]


def compiler_failure_reason(
    returncode: int,
    cmd: list[str],
    stdout: str,
) -> str:
    from test_compiler_in_general.log import cmd_to_str

    if returncode < 0:
        signal_number = -returncode
        try:
            signal_name = signal.Signals(signal_number).name
        except ValueError:
            signal_name = f"signal {signal_number}"
        reason = (
            f"Compiler terminated by {signal_name} "
            f"(signal {signal_number})."
        )
    else:
        reason = f"Compiler failed with exit code {returncode}."

    reason += f"\nCommand: {cmd_to_str(cmd)}"
    if stdout:
        reason += f"\nCompiler output:\n{stdout.rstrip()}"
    return reason
