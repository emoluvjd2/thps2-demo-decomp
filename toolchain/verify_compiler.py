#!/usr/bin/env python3
"""Verify the compiler binaries for the compile check."""

from __future__ import annotations

import argparse
import hashlib
import os
import stat
import sys
from pathlib import Path


# The decompals build of egcs-2.91.60 (EGCS 1.1.1), the compiler the demo matches.
EGCS_1_1_1_SHA256 = {
    "cc1plus": "558334b8f5c3f83796033fcda54a7d9e3641564b31148e05ca3e963df05b1f25",
}

# The decompals build of egcs-2.91.66 (EGCS 1.1.2), the fallback from a release.
EGCS_1_1_2_SHA256 = {
    "cc1": "dfd5077618c62b4e439d6efdbfec8b9a6a157d5c15a515ca50752f7f76b8e30a",
    "cc1plus": "75d1f249a5c879ca583cbb9ad99e9e88f5b7e8d766f8a792735c6c58e80b0890",
}


class VerificationError(RuntimeError):
    """Raised when a compiler input is missing, altered, or surprising."""


def sha256_file(path: Path) -> str:
    """Hash one regular compiler file without following a symbolic link."""

    try:
        path_stat = path.lstat()
    except FileNotFoundError as exc:
        raise VerificationError(f"{path}: compiler binary is missing") from exc
    except OSError as exc:
        raise VerificationError(f"{path}: cannot inspect compiler binary: {exc}") from exc

    if stat.S_ISLNK(path_stat.st_mode):
        raise VerificationError(f"{path}: compiler binary must not be a symbolic link")
    if not stat.S_ISREG(path_stat.st_mode):
        raise VerificationError(f"{path}: compiler binary is not a regular file")

    digest = hashlib.sha256()
    try:
        with path.open("rb") as compiler:
            for chunk in iter(lambda: compiler.read(1024 * 1024), b""):
                digest.update(chunk)
    except OSError as exc:
        raise VerificationError(f"{path}: cannot read compiler binary: {exc}") from exc
    return digest.hexdigest()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", required=True)
    parser.add_argument("--egcs-1.1.2", dest="egcs_1_1_2", action="store_true",
                        help="verify the EGCS 1.1.2 fallback instead of EGCS 1.1.1")
    parser.add_argument("compiler_dir", nargs="?", type=Path, help="alternate compiler directory")
    args = parser.parse_args(argv)
    root = Path(__file__).resolve().parent
    default = root / ("gcc-2.91.66-psx" if args.egcs_1_1_2 else "gcc-2.91.60-psx")
    directory = args.compiler_dir or default
    hashes = EGCS_1_1_2_SHA256 if args.egcs_1_1_2 else EGCS_1_1_1_SHA256
    try:
        for name, expected in hashes.items():
            path = directory / name
            digest = sha256_file(path)
            if digest != expected:
                raise VerificationError(f"{path} has SHA-256 {digest}, expected {expected}")
            if name == "cc1plus" and not os.access(path, os.X_OK):
                raise VerificationError(f"{path} needs execute permission")
            print(f"{name} verified ({digest})")
    except VerificationError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
