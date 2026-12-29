#!/usr/bin/env python3
"""Link the game image with SN SLINK, the linker the demo was built with.

SLINK lays the sections out in script order, removes the functions and data
that nothing reaches, packs ``.bss`` at four bytes and orders each object's
common symbols by a hash of their names. Those rules give the demo's layout
from the objects as the compiler and assembler wrote them, so this tool only
writes the link script and runs the linker.

The link script, map, symbol file, the linker's console output and its static
coverage report (``statcov.txt``) are written beside the image.
"""

from __future__ import annotations

import argparse
import os
import sys
from pathlib import Path

from canonical_compiler import LIBRARY_DIR, SLINK, verify
from psyq_runner import RunnerConfigurationError, run_bounded, select_psyq_runner

# First use decides the order in which SLINK places library members.
LIBRARIES = ("SN", "GTE", "C", "GPU", "API", "CARD", "ETC", "CD", "PAD", "SPU", "SND", "PRESS", "DS")

TEXT_SECTIONS = (".text", ".rdata", ".data", ".ctors", ".dtors", ".sdata")
BSS_SECTIONS = (".sbss", ".bss")

# /c: case-sensitive names. /strip: remove what nothing reaches. /z: clear .bss
# in the image. /p: write a plain binary.
OPTIONS = ("/c", "/strip", "/z", "/p")

# SLINK reads the target and the routines /strip must keep from sn.ini here.
SETTINGS = Path(__file__).resolve().parent.parent / "toolchain/sn.ini"

# M3DASM exports Linktwin, as MAIN.SYM records, but only a branch in the same
# object reaches it. ASPSX resolves that branch, so the linker sees no use of
# Linktwin and /strip would remove it. The match is case-sensitive.
KEPT_FILES = ("M3DASM",)


def windows_path(path: Path) -> str:
    """The path as the Windows linker sees it through the runner's Z: drive."""

    return "Z:" + str(path.resolve()).replace("/", "\\")


def relative_path(path: Path, directory: Path) -> str:
    """The path as seen from the linker's working directory.

    SLINK splits its arguments at spaces and commas and refuses long lines, so
    the place of the repository stays out of them.
    """

    return os.path.relpath(path.resolve(), directory).replace("/", "\\")


def linker_environment() -> dict[str, str]:
    """The environment for SN's linker, which looks for sn.ini in SN_PATH."""

    return {**os.environ, "SN_PATH": windows_path(SETTINGS.parent)}


def link_script(objects: list[Path], libraries: list[Path], origin: int, directory: Path) -> str:
    """The script, whose paths start at the linker's working directory."""

    lines = [f"        ORG ${origin:08X}", "text    GROUP", "bss     GROUP BSS", "TheEnd  GROUP OBJ()"]
    lines += [f"        SECTION {name},text" for name in TEXT_SECTIONS]
    lines += [f"        SECTION {name},bss" for name in BSS_SECTIONS]
    lines += ["        SECTION .TheEnd,TheEnd"]
    lines += [f'        INCLUDE "{relative_path(path, directory)}"' for path in objects]
    lines += [f'        INCLIB "{relative_path(path, directory)}"' for path in libraries]
    lines += ["        REGS pc=__SN_ENTRY_POINT", ""]
    return "\r\n".join(lines)


def with_replacements(objects: list[Path], replacements: list[Path]) -> list[Path]:
    """The link's objects, each replacement standing in for the object of its file name.

    A unit under comparison is linked this way: its freshly assembled object
    takes its own place among the build's objects.
    """

    names = [path.name for path in objects]
    linked = list(objects)
    for replacement in replacements:
        if names.count(replacement.name) != 1:
            raise ValueError(f"{replacement.name} is not one object of the link")
        linked[names.index(replacement.name)] = replacement
    return linked


def differing_addresses(image: bytes, executable: bytes, origin: int) -> list[int] | None:
    """Addresses where the image and a PS-X EXE's contents differ.

    The EXE holds a 2048-byte header and then the image, padded with zeros to
    a whole sector. None means the image does not fit that shape at all.
    """

    body = executable[2048:]
    if len(image) > len(body) or len(body) - len(image) >= 2048 or any(body[len(image):]):
        return None
    return [origin + offset for offset, (ours, theirs) in enumerate(zip(image, body)) if ours != theirs]


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--objects-file", type=Path, required=True,
                        help="object paths in link order, one per line")
    parser.add_argument("--replace", type=Path, action="append", default=[], metavar="OBJECT",
                        help="link this object in place of the listed object with the same file name")
    parser.add_argument("--output", type=Path, required=True, help="the linked image")
    parser.add_argument("--image-origin", type=lambda text: int(text, 0), default=0x80010000)
    parser.add_argument("--reference", type=Path,
                        help="PS-X EXE to compare the image with, byte for byte")
    parser.add_argument("--runner", help="command that runs a Windows executable")
    args = parser.parse_args(argv)

    verify()
    reference = args.reference.resolve() if args.reference else None
    objects = [Path(line) for line in args.objects_file.read_text().split("\n") if line.strip()]
    try:
        objects = with_replacements(objects, [path.resolve() for path in args.replace])
    except ValueError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 2
    libraries = [LIBRARY_DIR / f"LIB{name}.LIB" for name in LIBRARIES]
    missing = [str(path) for path in (*objects, *libraries, SETTINGS) if not path.is_file()]
    if missing:
        print("link inputs are missing:", *missing, sep="\n  ", file=sys.stderr)
        return 1

    output = args.output.resolve()
    script, symbols, link_map, log = (output.with_suffix(s) for s in (".lnk", ".sym", ".map", ".slink.log"))
    for stale in (output, symbols, link_map, log, output.with_name("statcov.txt")):
        stale.unlink(missing_ok=True)
    script.write_bytes(link_script(objects, libraries, args.image_origin, output.parent).encode("ascii"))

    files = ",".join(path.name for path in (script, output, symbols, link_map))
    kept = ["-nostripfile", *KEPT_FILES, "-nostripfile"]
    try:
        runner = select_psyq_runner(args.runner)
    except RunnerConfigurationError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 2
    # The paths in the script start at the working directory. SLINK also writes
    # statcov.txt, its list of what /strip removed, there.
    os.chdir(output.parent)
    result = run_bounded(runner.argv(SLINK, *OPTIONS, *kept, "@" + files), env=linker_environment())
    log.write_text(result.text())
    if result.returncode != 0 or not output.is_file():
        reason = result.describe_kill() or f"status {result.returncode}"
        print(f"SLINK link failed ({reason}); see {log}", file=sys.stderr)
        print(result.text()[-2000:], file=sys.stderr)
        for partial in (output, symbols, link_map):
            partial.unlink(missing_ok=True)
        return 1

    image = output.read_bytes()
    print(f"linked {len(objects)} objects and {len(libraries)} libraries: {output} ({len(image):,} bytes)")
    if reference and not reference.is_file():
        print(f"{args.reference} is missing: the image is not compared")
    elif reference:
        wrong = differing_addresses(image, reference.read_bytes(), args.image_origin)
        if wrong is None:
            print(f"the image is not the size of {args.reference}")
        elif wrong:
            shown = " ".join(f"{address:08X}" for address in wrong[:16])
            print(f"{len(wrong):,} bytes differ from {args.reference}: {shown}{' ...' if len(wrong) > 16 else ''}")
        else:
            print(f"identical to the contents of {args.reference}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
