#!/usr/bin/env python3
"""The main testing framework which shows how the compiler works.

This file is a thin entry point; the actual logic lives in the
``test_compiler_in_general`` package located next to it:

- ``directives`` enum-based parsing of test-file commands;
- ``runner`` / ``projects`` test execution;
- ``cli`` build orchestration and summary reporting.

Usage:
    python3 test_compiler_in_general.py --path <test-path> [--base ../]
        [--compiler <cc>] [--output-dir ./bin] [--force-rewrite]
"""

import sys
from pathlib import Path

# Make the package importable when this script is executed directly
# (the script directory is already on sys.path, but running via
# `python -m` or embedders may not have it).
_TESTS_DIR = str(Path(__file__).resolve().parent)
if _TESTS_DIR not in sys.path:
    sys.path.insert(0, _TESTS_DIR)

from test_compiler_in_general.cli import main

if __name__ == "__main__":
    main()
