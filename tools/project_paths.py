#!/usr/bin/env python3
"""Where the files of the original are, which this repository does not have."""

from __future__ import annotations

import os
from pathlib import Path

ORIGINAL = Path(__file__).resolve().parent.parent / "original"

# The variable names the file when it is somewhere else.
DEFAULT_SYM = Path(os.environ.get("THPS2_SYM") or ORIGINAL / "MAIN.SYM").expanduser()


def require_original(path: Path) -> Path:
    """The path of a file of the original, or a clear message when it is not there."""

    if not path.is_file():
        raise SystemExit(f"ERROR: {path} is missing. The original's files are not in this repository; "
                         "README.md lists the ones to supply.")
    return path
