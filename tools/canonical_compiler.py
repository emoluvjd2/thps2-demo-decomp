#!/usr/bin/env python3
"""Canonical toolchain paths for Python tools, from toolchain/verify_toolchain.py.

The verifier is the single definition of which compiler, assembler and linker
are canonical and of their pinned SHA-256 identities.  This module only loads
it, so a tool that invokes one of them directly (the
assembler driver, the comparison of variables) runs exactly what build.sh runs.

    python3 tools/canonical_compiler.py    # verify and print the paths
    python3 tools/canonical_compiler.py --preprocessor SOURCE
                                           # one argument of the command per line
"""

from __future__ import annotations

import argparse
import functools
import importlib.util
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
VERIFIER_PATH = REPO / "toolchain" / "verify_toolchain.py"


def _load_verifier():
    spec = importlib.util.spec_from_file_location("thps2_compiler_verifier", VERIFIER_PATH)
    if spec is None or spec.loader is None:
        raise ImportError(f"cannot load the canonical compiler verifier at {VERIFIER_PATH}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


verifier = _load_verifier()

#: The canonical C++ compiler (the EGCS 1.1.1 wrapper), the assembler, and the
#: program that writes the GTE commands into its objects.
CXX_COMPILER: Path = verifier.canonical_path("cxx")
ASSEMBLER: Path = verifier.canonical_path("aspsx")
DMPSX: Path = verifier.canonical_path("dmpsx")

#: SLINK, which links the image, and the directory of Psy-Q 4.5 libraries.
SLINK: Path = verifier.canonical_path("slink")
LIBRARY_DIR: Path = verifier.canonical_path("libraries")

#: What SN's CCPSX 3.06 defines when it calls the preprocessor with -O2, and what
#: it adds for the language of the source. It also defines ``psx``, which game
#: source uses as a name.
DEFINITIONS = ("__GNUC__=2", "__OPTIMIZE__", "mips", "__mips__", "__mips", "__psx__", "__psx", "_PSYQ",
               "__EXTENSIONS__", "_MIPSEL", "__CHAR_UNSIGNED__")
LANGUAGE = {".cpp": ("_LANGUAGE_C_PLUS_PLUS",), ".S": ("_LANGUAGE_ASSEMBLY", "LANGUAGE_ASSEMBLY")}


def preprocessor(source: Path) -> list[str]:
    """The command that preprocesses a source file, without search paths and file names.

    The original build used SN's CPPPSX.EXE. ``wibo`` cannot run it: CPPPSX asks
    for each search path as ``PATH\\.``, ``wibo`` does not find such a name, and
    CPPPSX drops the path. So the host's GNU preprocessor does this step, with
    SN's definitions and none of its own (``-undef``).
    """
    if source.suffix not in LANGUAGE:
        raise ValueError(f"a translation unit is C++ or assembly; no definitions for {source}")
    return ["/usr/bin/cpp", "-undef", "-nostdinc",
            *(f"-D{name}" for name in (*DEFINITIONS, *LANGUAGE[source.suffix]))]


def verify() -> None:
    """Exit with a diagnostic unless the complete canonical set is intact."""
    try:
        verifier.verify_canonical()
    except verifier.VerificationError as error:
        raise SystemExit(f"canonical compiler validation failed: {error}") from error


@functools.lru_cache(maxsize=None)
def verified_cxx_compiler() -> Path:
    """The canonical C++ compiler path, after verifying the canonical set once per process."""
    verify()
    return CXX_COMPILER


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--preprocessor", type=Path, metavar="SOURCE",
                        help="print the command that preprocesses SOURCE, one argument per line")
    args = parser.parse_args(argv)
    if args.preprocessor:
        print(*preprocessor(args.preprocessor), sep="\n")
        return 0
    verify()
    print(f"cxx:   {CXX_COMPILER}")
    print(f"aspsx: {ASSEMBLER}")
    print(f"dmpsx: {DMPSX}")
    print(f"slink: {SLINK}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
