"""The main testing framework which shows how the compiler works.

Package layout:

- ``log``        verbose logging helpers and failure log sections;
- ``process``    subprocess capture and interactive debugger sessions;
- ``asm_arch``   architecture tables, aliases and host support checks;
- ``matching``   expected-output pattern matching and diffs;
- ``annotations`` output annotations (``@exit_code``, ``@case_index``, ...);
- ``directives`` enum-based parsing of test-file commands;
- ``test_file``  test file parsing and OUTPUT rewriting;
- ``assembly``   nasm assembly, linking and executable runs;
- ``runner``     per-test execution loop;
- ``projects``   ``project.json`` multi-file project tests;
- ``discovery``  test root and ``.cpl`` file discovery;
- ``builder``    test module builder (``CCBuilder``/``CCBuilderConfig``);
- ``cli``        command line entry and build/test orchestration.
"""

from test_compiler_in_general.cli import main

__all__ = ["main"]
