"""Verbose logging helpers shared by the whole test runner."""

import os
import json

from pathlib import Path
from collections.abc import Sequence

from tqdm import tqdm

_TRUE_VALUES = {"1", "true", "yes", "on"}


def is_ci() -> bool:
    return os.environ.get("CI", "").strip().lower() in _TRUE_VALUES


def verbose_logs() -> bool:
    env = os.environ.get("CPL_TEST_VERBOSE", "").strip().lower()
    return not is_ci() or env in _TRUE_VALUES


def show_skipped_tests() -> bool:
    return verbose_logs()


def cmd_to_str(cmd: Sequence[object]) -> str:
    return " ".join(str(part) for part in cmd)


def log(message: str) -> None:
    if verbose_logs():
        tqdm.write(str(message))


def write_captured_output(text: str) -> None:
    if not text:
        return

    for line in text.rstrip("\n").splitlines():
        tqdm.write(line)


def append_log_section(
    sections: list[tuple[str, str]],
    title: str,
    content: object,
) -> None:
    text = "" if content is None else str(content)
    sections.append((title, text.rstrip("\n")))


def attach_failure_log(
    result: dict,
    test_file: Path,
    sections: list[tuple[str, str]],
) -> dict:
    if result.get("ok", False):
        return result

    append_log_section(sections, "RESULT", json.dumps({
        "file": result.get("file"),
        "ok": result.get("ok"),
        "critical": result.get("critical"),
        "warning": result.get("warning"),
        "metrics": result.get("metrics"),
    }, ensure_ascii=False, indent=2))

    if result.get("diff"):
        append_log_section(sections, "FAILURE REASON", result["diff"])
        result["diff"] = f"{result['diff']}\n"

    return result
