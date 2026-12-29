#!/usr/bin/env python3
"""Verify the canonical THPS2 toolchain: stock binaries pinned by SHA-256.

This file is the single definition of which compiler, assembler and linker are
canonical.  Shell drivers obtain their paths from it only after verification
succeeds (``--check --print cxx``); Python tools load it through
``tools/canonical_compiler.py``.  It is deliberately read-only: it never
patches, repairs, or installs toolchain code.

* ``cc1plus`` -- EGCS 1.1.1 (``egcs-2.91.60 19981201``), built by decompals/old-gcc
  from the official source with its patches for the PlayStation, and used as
  downloaded. No Sony or SN compiler of this version has been found.
  The README says where that build comes from. The tracked
  wrapper ``egcs-1.1.1-psx/cc1plus`` runs it and puts data before functions,
  as Sony's compiler does. Both files are pinned. Of the 95 units in
  ``src/``, 90 are C++ and five are assembly.
* ``ASPSX.EXE`` 2.81 -- the assembler of the Sony Psy-Q 4.5 release, run
  through the pinned ``wibo``.
* ``DMPSX.EXE`` 3.05 of the Psy-Q 4.4 release -- it puts the GTE commands in
  the place of the marks that Sony's ``INLINE_C.H`` leaves for them.
* ``SLINK.EXE`` Beta 3.0 of 5 January 1999 -- SN's linker from the Psy-Q 4.4
  disc (``pssn/Slink/slink3b.zip``), which links the image, also for the
  comparison of one unit. It reads its target and the routines it must keep
  from the tracked ``sn.ini``.
* The thirteen Psy-Q 4.5 libraries the image links against.
"""

from __future__ import annotations

import argparse
import hashlib
import os
import stat
import sys
from pathlib import Path


TOOLCHAIN_DIR = Path(__file__).resolve().parent

# Paths below are relative to the toolchain directory.
CXX_COMPILER = "egcs-1.1.1-psx/cc1plus"
CXX_EXECUTABLE = "gcc-2.91.60-psx/cc1plus"
RUNNER = "wibo"
ASSEMBLER = "psyq-4.5/bin/ASPSX.EXE"
GTE_COMMANDS = "psyq-4.4/bin/DMPSX.EXE"
LINKER = "slink-3.0b/SLINK.EXE"
LIBRARY_DIR = "psyq-4.5/lib"

CANONICAL_SHA256 = {
    CXX_COMPILER: "8539bfe98396f2667df1c1559aaf7b6c396035484ab91a3b78caa7e8a2c34ae0",
    CXX_EXECUTABLE: "558334b8f5c3f83796033fcda54a7d9e3641564b31148e05ca3e963df05b1f25",
    RUNNER: "8a8490a6172aa4f0f6ddcadb144ca96f51da6e90e6648ce9adaf4f6babb6e00b",
    ASSEMBLER: "0e98d9561a3fa6452545fd038ea29f43c26b82d7f29722a8531525f0429bd4b8",
    GTE_COMMANDS: "6c58b943d21e50dbe1968edfc7111d26be82ea5145afd9a4b7998959198f7319",
    LINKER: "ad2f8cce35f4eac1d0f1e811e60259ddc3c2943c59f91af506f9c561653a0adb",
    f"{LIBRARY_DIR}/LIBAPI.LIB": "efc557a4cc234fe07f01798f61a2511f556614a1ea56039b4fa225b46c8df33d",
    f"{LIBRARY_DIR}/LIBC.LIB": "456a7aa16e6f686ac4efb39531522cc9f99e323bc5ba9ff2e6f5a4d903c2eba2",
    f"{LIBRARY_DIR}/LIBCARD.LIB": "f0c6be3ec56a4ffc8fb2c2e44d0af95f7e04d2e1ad1f4bb8e848096cd58ca79d",
    f"{LIBRARY_DIR}/LIBCD.LIB": "a60e6300f95d1d225c16e8c3199094bcdd7253791cca34392f0fa667fa296697",
    f"{LIBRARY_DIR}/LIBDS.LIB": "16981784ec88bab63b3804f79d2396dd776e82a5b0162c04bc3fa7b0164ad6de",
    f"{LIBRARY_DIR}/LIBETC.LIB": "ec49bfeb589e55a0fa8ad1b8806e9339c4cc165c02141f0f07513a71c6198375",
    f"{LIBRARY_DIR}/LIBGPU.LIB": "278ca0310d281975dab82fffcbfcd63b3c332dd02ac6bbb4fd65f0f1a29cd74d",
    f"{LIBRARY_DIR}/LIBGTE.LIB": "2bfe86a7170d832c75403406b394ac0a75fd0ecf19e0e0d70b1e0b2e68ae1300",
    f"{LIBRARY_DIR}/LIBPAD.LIB": "ee7a63610ac40518593dbccdb01a3d84b31b0e598ce6e2f1358af4ac5748a9cd",
    f"{LIBRARY_DIR}/LIBPRESS.LIB": "a25ef092d8be1bb8ac682f06b6bb9ed643473ffa01ad78ef90adb9ca804452e6",
    f"{LIBRARY_DIR}/LIBSN.LIB": "1ef99108b065166613a4bf6c5b46a74bd0f584e8a570926e8e0c66497e64f547",
    f"{LIBRARY_DIR}/LIBSND.LIB": "61091820e89ba3737761cde5b2b33b561d576497d1a42229a9c2c993337d28c7",
    f"{LIBRARY_DIR}/LIBSPU.LIB": "c6bbd2f768f2a1146492e28423fb22dfd3742f1ecd7f8c7820ef66f892b67688",
}

TOOL_PATHS = {
    "cxx": CXX_COMPILER,
    "aspsx": ASSEMBLER,
    "dmpsx": GTE_COMMANDS,
    "slink": LINKER,
    "libraries": LIBRARY_DIR,
}
PRINTABLE = (*TOOL_PATHS, "identity")


class VerificationError(RuntimeError):
    """Raised when a compiler input is missing, altered, or surprising."""


def sha256_file(path: Path) -> str:
    """Hash one regular compiler file without following a symbolic link."""

    try:
        path_stat = path.lstat()
    except FileNotFoundError as exc:
        raise VerificationError(f"{path}: the file is missing") from exc
    except OSError as exc:
        raise VerificationError(f"{path}: cannot inspect the file: {exc}") from exc

    if stat.S_ISLNK(path_stat.st_mode):
        raise VerificationError(f"{path}: the file must be a copy, not a symbolic link")
    if not stat.S_ISREG(path_stat.st_mode):
        raise VerificationError(f"{path}: not a regular file")

    digest = hashlib.sha256()
    try:
        with path.open("rb") as compiler:
            for chunk in iter(lambda: compiler.read(1024 * 1024), b""):
                digest.update(chunk)
    except OSError as exc:
        raise VerificationError(f"{path}: cannot read the file: {exc}") from exc
    return digest.hexdigest()


def _reject_linked_parents(root: Path, relative: str) -> None:
    """Refuse a pinned file reached through a symbolic-link directory."""

    current = root
    for part in Path(relative).parts[:-1]:
        current = current / part
        try:
            if stat.S_ISLNK(current.lstat().st_mode):
                raise VerificationError(
                    f"{current}: compiler directory must not be a symbolic link"
                )
        except FileNotFoundError as exc:
            raise VerificationError(f"{root / relative}: the file is missing") from exc


def verify_files(root: Path, expected: dict[str, str]) -> tuple[tuple[str, str], ...]:
    """Require every pinned file below ``root`` and return its identities."""

    verified: list[tuple[str, str]] = []
    for relative, digest in expected.items():
        _reject_linked_parents(root, relative)
        path = root / relative
        actual = sha256_file(path)
        if actual != digest:
            raise VerificationError(
                f"{path}: SHA-256 {actual} is not the pinned stock identity {digest}"
            )
        if relative == RUNNER and not os.access(path, os.X_OK):
            raise VerificationError(f"{path}: needs execute permission (chmod +x toolchain/{RUNNER})")
        verified.append((relative, actual))
    return tuple(verified)


def verify_canonical(toolchain_dir: Path = TOOLCHAIN_DIR) -> tuple[tuple[str, str], ...]:
    """Verify the complete canonical compiler set."""

    return verify_files(toolchain_dir, CANONICAL_SHA256)


def canonical_path(kind: str, toolchain_dir: Path = TOOLCHAIN_DIR) -> Path:
    """Absolute path of a canonical tool, or of the ``libraries`` directory."""

    relative = TOOL_PATHS[kind]
    return toolchain_dir / relative


def identity_line(verified: tuple[tuple[str, str], ...]) -> str:
    """One-line compiler identity, suitable for a cache dependency stamp."""

    return " ".join(f"{relative}={digest}" for relative, digest in verified)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "--check",
        action="store_true",
        required=True,
        help="require the complete canonical compiler set",
    )
    parser.add_argument(
        "--print",
        dest="print_values",
        action="append",
        choices=PRINTABLE,
        default=[],
        help="after a successful --check, print only this value on its own "
        "line (repeatable): a tool path, the libraries directory, or the identity line",
    )
    parser.add_argument(
        "--toolchain-dir",
        type=Path,
        default=TOOLCHAIN_DIR,
        help=argparse.SUPPRESS,
    )
    parser.add_argument("legacy_compiler_dir", nargs="?", help=argparse.SUPPRESS)
    args = parser.parse_args(argv)

    if args.legacy_compiler_dir is not None:
        print(
            "ERROR: the canonical compiler set is fixed; use --check without a "
            "directory",
            file=sys.stderr,
        )
        return 2
    try:
        verified = verify_canonical(args.toolchain_dir)
    except VerificationError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1

    if not args.print_values:
        for relative, digest in verified:
            print(f"{relative}: pinned canonical compiler input verified ({digest})")
        return 0
    for value in args.print_values:
        if value == "identity":
            print(identity_line(verified))
        else:
            print(canonical_path(value, args.toolchain_dir))
    return 0


if __name__ == "__main__":
    sys.exit(main())
