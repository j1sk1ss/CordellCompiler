"""Architecture tables, aliases and host support checks for asm tests."""

import re
import sys

ASM_ARCH_BY_BASE_NAME: dict[str, str] = {
    "x86_64_macho_nasm_base.c": "x86_64_nasm_macho",
    "x86_64_gnu_nasm_base.c":   "x86_64_nasm_gnu",
    "i386_gnu_nasm_base.c":     "i386_nasm_gnu",
    "i386_gnu_nasm_base":       "i386_nasm_gnu",
}

ASM_ARCH_ALIASES: dict[str, str] = {
    "x86_64_macho_nasm": "x86_64_nasm_macho",
    "x86_64_nasm_macho": "x86_64_nasm_macho",
    "x86_64_gnu_nasm":   "x86_64_nasm_gnu",
    "x86_64_nasm_gnu":   "x86_64_nasm_gnu",
    "i386_gnu_nasm":     "i386_nasm_gnu",
    "i386_nasm_gnu":     "i386_nasm_gnu",
}


def normalize_asm_arch(raw: str) -> str:
    value = raw.strip()
    return ASM_ARCH_ALIASES.get(value, value)


def parse_asm_arch_directive(line: str) -> set[str] | None:
    stripped = line.strip()
    if stripped.startswith(":") and stripped.endswith(":"):
        stripped = stripped[1:-1].strip()

    m = re.fullmatch(r"ASM_ARCH\s*=\s*(.+)", stripped)
    if not m:
        return None

    return {
        normalize_asm_arch(part)
        for part in m.group(1).split(",")
        if part.strip()
    }


def format_asm_arches(archs: set[str] | None) -> str:
    if not archs:
        return ""
    return ",".join(sorted(archs))


def format_current_asm_arch(asm_arch: str | None) -> str:
    return asm_arch or "base"


def format_result_subject(result: dict) -> str:
    return (
        f"[{format_current_asm_arch(result.get('asm_arch'))}] "
        f"{result['file']}"
    )


def test_matches_asm_arch(flags: dict, asm_arch: str | None) -> bool:
    requested: set[str] | None = flags.get("asm_arches")
    if not requested:
        return True
    if asm_arch is None:
        return True
    return asm_arch in requested


def asm_arch_can_run_on_host(asm_arch: str | None) -> bool:
    if asm_arch is None:
        return True
    if asm_arch == "x86_64_nasm_macho":
        return sys.platform == "darwin"
    if asm_arch in {"x86_64_nasm_gnu", "i386_nasm_gnu"}:
        return sys.platform != "darwin"
    return True


def host_asm_arch_skip_reason(asm_arch: str | None) -> str | None:
    if asm_arch_can_run_on_host(asm_arch):
        return None

    if asm_arch == "x86_64_nasm_macho":
        return "x86_64_nasm_macho executable tests are supported only on macOS"

    return f"{asm_arch} executable tests are not supported on this host"


def nasm_format_for(asm_arch: str | None) -> str:
    if asm_arch == "x86_64_nasm_macho":
        return "macho64"
    if asm_arch == "x86_64_nasm_gnu":
        return "elf64"
    if asm_arch == "i386_nasm_gnu":
        return "elf32"
    if sys.platform == "darwin":
        return "macho64"
    return "elf64"


def is_macho_link_target(asm_arch: str | None) -> bool:
    if asm_arch == "x86_64_nasm_macho":
        return True
    return asm_arch is None and sys.platform == "darwin"
