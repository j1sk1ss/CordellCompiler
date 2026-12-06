"""Expected-output pattern matching, normalization and diffs."""

import re
import difflib

from enum import Enum, auto
from collections import Counter


class MatchPlanKind(Enum):
    """Kind of a positional entry in an expected-output match plan."""

    POSITIONAL = auto()
    BLOCK = auto()


def is_anywhere_line(line: str) -> bool:
    stripped = line.strip()
    return (
        stripped.startswith("{")
        and stripped.endswith("}")
        and stripped != "{X}"
    )


def extract_anywhere_pattern(line: str) -> str:
    stripped = line.strip()
    return stripped[1:-1]


def token_counter(text: str) -> Counter:
    return Counter(text.split())


def unordered_tokens_match(expected: str, actual: str) -> bool:
    return token_counter(expected) == token_counter(actual)


def compile_special_pattern(
    pattern: str,
    anywhere: bool,
) -> tuple[re.Pattern, list[tuple[str, str]]]:
    parts: list[str] = []
    unordered_groups: list[tuple[str, str]] = []

    i = 0
    group_id = 0
    plen = len(pattern)

    while i < plen:
        if pattern.startswith("{X}", i):
            parts.append(".*?")
            i += 3
            continue

        if pattern.startswith("<<", i):
            j = pattern.find(">>", i + 2)
            if j == -1:
                parts.append(re.escape(pattern[i:]))
                break

            inner = pattern[i + 2:j]
            group_name = f"unordered_{group_id}"
            group_id += 1

            tail = pattern[j + 2:]
            if len(tail) > 0:
                parts.append(f"(?P<{group_name}>.+?)")
            else:
                parts.append(f"(?P<{group_name}>.+)")

            unordered_groups.append((group_name, inner))
            i = j + 2
            continue

        parts.append(re.escape(pattern[i]))
        i += 1

    regex_body = "".join(parts)

    if anywhere:
        if pattern.rstrip().endswith(">>"):
            regex = re.compile(regex_body + r"$")
        else:
            regex = re.compile(regex_body)
    else:
        regex = re.compile(r"^" + regex_body + r"$")

    return regex, unordered_groups


def match_special_pattern(
    pattern: str,
    actual_line: str,
    anywhere: bool,
) -> bool:
    regex, unordered_groups = compile_special_pattern(pattern, anywhere=anywhere)

    if not unordered_groups:
        if anywhere:
            return regex.search(actual_line) is not None
        return regex.match(actual_line) is not None

    if anywhere:
        for m in regex.finditer(actual_line):
            ok = all(
                unordered_tokens_match(expected_inner, m.group(group_name))
                for group_name, expected_inner in unordered_groups
            )
            if ok:
                return True
        return False

    m = regex.match(actual_line)
    if not m:
        return False

    return all(
        unordered_tokens_match(expected_inner, m.group(group_name))
        for group_name, expected_inner in unordered_groups
    )


def line_matches(expected_line: str, actual_line: str) -> bool:
    return match_special_pattern(expected_line, actual_line, anywhere=False)


def line_contains_pattern(pattern: str, actual_line: str) -> bool:
    return match_special_pattern(pattern, actual_line, anywhere=True)


def matches_expected(
    expected_text: str,
    actual_text: str,
) -> tuple[bool, str | None]:
    exp_lines = expected_text.splitlines()
    act_lines = actual_text.splitlines()

    anywhere_patterns: list[str] = []
    plan: list[tuple[MatchPlanKind, object]] = []

    in_block = False
    block_lines: list[str] = []

    for e in exp_lines:
        s = e.strip()

        if s == "#":
            if not in_block:
                in_block = True
                block_lines = []
            else:
                in_block = False
                plan.append((MatchPlanKind.BLOCK, block_lines))
                block_lines = []
            continue

        if is_anywhere_line(e):
            anywhere_patterns.append(extract_anywhere_pattern(e))
            continue

        if in_block:
            block_lines.append(e)
        else:
            plan.append((MatchPlanKind.POSITIONAL, e))

    if in_block:
        return False, "Unclosed block marker '#': expected closing #"

    for pattern in anywhere_patterns:
        if not any(line_contains_pattern(pattern, a) for a in act_lines):
            return False, f"Anywhere pattern not found: {pattern}"

    act_idx = 0
    for kind, payload in plan:
        if kind is MatchPlanKind.POSITIONAL:
            pos_line: str = payload
            while (
                act_idx < len(act_lines)
                and not line_matches(pos_line, act_lines[act_idx])
            ):
                act_idx += 1
            if act_idx >= len(act_lines):
                return False, f"Positional line not matched: {pos_line}"
            act_idx += 1
            continue

        if kind is MatchPlanKind.BLOCK:
            blines: list[str] = payload
            if not blines:
                continue

            used_indices: set[int] = set()
            matched_indices: list[int] = []

            for b in blines:
                found = None
                for j in range(act_idx, len(act_lines)):
                    if j in used_indices:
                        continue
                    if line_matches(b, act_lines[j]):
                        found = j
                        break
                if found is None:
                    return False, f"Block line not matched: {b}"
                used_indices.add(found)
                matched_indices.append(found)

            act_idx = max(matched_indices) + 1
            continue

        return False, f"Internal error: unknown plan kind {kind}"

    if "<<ERROR>>" in actual_text:
        err_lines = [
            ln for ln in actual_text.splitlines() if "<<ERROR>>" in ln
        ]
        msg = "Output contains <<ERROR>>:\n" + "\n".join(
            f"> {ln}" for ln in err_lines[:10]
        )
        return False, msg

    return True, None


def make_diff(expected: str, actual: str) -> str:
    expected_lines = expected.splitlines()
    actual_lines = actual.splitlines()

    diff = difflib.unified_diff(
        expected_lines,
        actual_lines,
        fromfile="expected",
        tofile="actual",
        lineterm="",
    )

    return "\n".join(diff)


def normalize_output(text: str) -> str:
    lines = []
    for line in text.splitlines():
        line = line.rstrip()
        if line:
            lines.append(line)
    return "\n".join(lines)
