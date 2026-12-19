#!/usr/bin/env python3
"""Verify the stock EGCS 1.1.2 binaries for the selected compile check."""

from __future__ import annotations

import argparse
import hashlib
import os
import stat
import sys
from pathlib import Path


PSYQ_SHA256 = {
    "psyq-4.5/bin/CC1PLPSX.EXE": "f7f419e98a71f46f1d6ad986ccbc3cbfe67cbedac3a8203c2d8ecdcf5272293a",
    "wibo": "8a8490a6172aa4f0f6ddcadb144ca96f51da6e90e6648ce9adaf4f6babb6e00b",
}

EXPECTED_SHA256 = {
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
    parser.add_argument("--psyq", action="store_true", help="verify the Psy-Q compiler and runner")
    parser.add_argument("compiler_dir", nargs="?", type=Path, help="alternate compiler directory")
    args = parser.parse_args(argv)
    root = Path(__file__).resolve().parent
    default = root if args.psyq else root / "gcc-2.91.66-psx"
    directory = args.compiler_dir or default
    hashes = PSYQ_SHA256 if args.psyq else EXPECTED_SHA256
    try:
        for name, expected in hashes.items():
            path = directory / name
            digest = sha256_file(path)
            if digest != expected:
                raise VerificationError(f"{path} has SHA-256 {digest}, expected {expected}")
            if name in ("wibo", "cc1plus") and not os.access(path, os.X_OK):
                raise VerificationError(f"{path} needs execute permission")
            print(f"{name} verified ({digest})")
    except VerificationError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
