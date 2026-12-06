"""Test root and ``.cpl`` file discovery."""

import os
import sys

from pathlib import Path

from test_compiler_in_general.asm_arch import ASM_ARCH_BY_BASE_NAME
from test_compiler_in_general.projects import PROJECT_MANIFEST_NAME
from test_compiler_in_general.projects import project_entry_from_manifest
from test_compiler_in_general.projects import project_test_for_source


def find_arch_base_files(root: Path) -> list[tuple[str, Path]]:
    result: list[tuple[str, Path]] = []
    for base_name, asm_arch in ASM_ARCH_BY_BASE_NAME.items():
        base_path = root / base_name
        if base_path.is_file():
            result.append((asm_arch, base_path))

    result.sort(key=lambda item: item[0])
    return result


def find_module_base_variants(root: Path) -> list[tuple[str | None, Path]]:
    base = root / "base.c"
    if base.is_file():
        return [(None, base)]

    return find_arch_base_files(root)


def is_test_root(path: Path) -> bool:
    return (
        path.is_dir()
        and (path / "dependencies.json").is_file()
        and bool(find_module_base_variants(path))
    )


def find_nearest_test_root(start_path: Path) -> Path | None:
    current = start_path if start_path.is_dir() else start_path.parent
    for candidate in [current, *current.parents]:
        if is_test_root(candidate):
            return candidate

    return None


def find_test_roots(start_path: Path) -> list[Path]:
    roots = []
    for root, _, _ in os.walk(start_path):
        root_path = Path(root)
        if is_test_root(root_path):
            roots.append(root_path)

    return roots


def collect_cpl_files_from_path(
    path: Path,
    all_roots: set[Path],
) -> list[Path]:
    if path.is_file():
        if path.name == PROJECT_MANIFEST_NAME:
            return [project_entry_from_manifest(path)]
        if path.suffix != ".cpl":
            return []
        project = project_test_for_source(path)
        return [project["entry"]] if project is not None else [path]

    if path.is_dir():
        return collect_cpl_files(path, all_roots)

    return []


def collect_cpl_files(root: Path, all_roots: set[Path]) -> list[Path]:
    manifest = root / PROJECT_MANIFEST_NAME
    if manifest.is_file():
        # A project directory is one test. Its auxiliary .cpl files must
        # not be scheduled independently by the legacy recursive collector.
        return [project_entry_from_manifest(manifest)]

    cpl_files = []
    try:
        for entry in root.iterdir():
            if entry.is_dir():
                if entry in all_roots:
                    continue
                cpl_files.extend(collect_cpl_files(entry, all_roots))
            elif entry.suffix == ".cpl":
                cpl_files.append(entry)
    except PermissionError:
        pass
    return cpl_files


def test_file_has_only_this(path: Path) -> bool:
    try:
        for line in path.read_text(encoding="utf-8").splitlines():
            if line.strip() == ":/ OUTPUT":
                break
            if line.strip() == ": ONLY_THIS :":
                return True
    except Exception:
        pass

    return False


def select_only_this_tests(cpl_files: list[Path]) -> list[Path]:
    return [cpl for cpl in cpl_files if test_file_has_only_this(cpl)]


def resolve_test_selection(
    raw_path: Path,
) -> tuple[Path, list[Path], dict[Path, Path]]:
    if raw_path.is_file():
        if raw_path.suffix != ".cpl" and raw_path.name != PROJECT_MANIFEST_NAME:
            print(
                f"Error: Test file '{raw_path}' is neither a .cpl file "
                "nor project.json",
                file=sys.stderr,
            )
            sys.exit(1)

        root = find_nearest_test_root(raw_path)
        if root is None:
            print(
                f"Error: No test module root found above '{raw_path}'",
                file=sys.stderr,
            )
            sys.exit(1)

        return root, [root], {root: raw_path}

    if not raw_path.is_dir():
        print(f"Error: Test path '{raw_path}' wasn't found", file=sys.stderr)
        sys.exit(1)

    roots = find_test_roots(raw_path)
    if roots:
        return raw_path, roots, {}

    root = find_nearest_test_root(raw_path)
    if root is None:
        print(
            f"No test modules found (no base.c/architecture base + "
            f"dependencies.json) under {raw_path}",
            file=sys.stderr,
        )
        sys.exit(1)

    return root, [root], {root: raw_path}


def build_jobs_for_roots(
    all_roots: list[Path],
    cpl_files_by_root: dict[Path, list[Path]],
    only_this_active: bool,
) -> list[tuple[Path, str | None, Path]]:
    build_jobs: list[tuple[Path, str | None, Path]] = []
    for root in all_roots:
        if only_this_active and not cpl_files_by_root[root]:
            continue
        for asm_arch, base in find_module_base_variants(root):
            build_jobs.append((root, asm_arch, base))
    return build_jobs


def select_cpl_files_for_roots(
    all_roots: list[Path],
    cpl_scope_by_root: dict[Path, Path],
    all_roots_set: set[Path],
) -> dict[Path, list[Path]]:
    cpl_files_by_root: dict[Path, list[Path]] = {}
    for root in all_roots:
        scope = cpl_scope_by_root.get(root, root)
        cpl_files = collect_cpl_files_from_path(scope, all_roots_set)
        cpl_files_by_root[root] = cpl_files
    return cpl_files_by_root
