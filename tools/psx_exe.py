#!/usr/bin/env python3
"""Write the PlayStation executable file from the linked image.

Sony's CPE2X did this for the original build. A PS-X EXE is a 2048-byte
header, then the image, padded with zeros to a whole 2048-byte sector. The
header holds the entry point, the address and padded size of the image, the
initial stack pointer and the license line of the sales region.
"""

from __future__ import annotations

import argparse
import re
import struct
import sys
from pathlib import Path

SECTOR = 2048
ENTRY_POINT = "__SN_ENTRY_POINT"
# CPE2X's defaults for a North American title.
STACK_POINTER = 0x801FFFF0
LICENSE_LINE = b"Sony Computer Entertainment Inc. for North America area"


def entry_point(link_map: str) -> int:
    """The address the link map gives the program's first instruction."""

    found = re.search(rf"^ ([0-9A-F]{{8}}) {ENTRY_POINT}$", link_map, re.MULTILINE)
    if not found:
        raise SystemExit(f"ERROR: the link map does not list {ENTRY_POINT}")
    return int(found.group(1), 16)


def executable(image: bytes, origin: int, entry: int) -> bytes:
    """The header, the image and its padding."""

    padded = image + bytes(-len(image) % SECTOR)
    header = bytearray(SECTOR)
    header[0:8] = b"PS-X EXE"
    struct.pack_into("<IIII", header, 0x10, entry, 0, origin, len(padded))
    struct.pack_into("<I", header, 0x30, STACK_POINTER)
    header[0x4C:0x4C + len(LICENSE_LINE)] = LICENSE_LINE
    return bytes(header) + padded


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", type=Path, required=True, help="the linked image")
    parser.add_argument("--map", type=Path, required=True, help="the link map")
    parser.add_argument("--image-origin", type=lambda text: int(text, 0), default=0x80010000)
    parser.add_argument("--output", type=Path, required=True, help="the executable to write")
    parser.add_argument("--reference", type=Path,
                        help="original executable to compare with, byte for byte")
    args = parser.parse_args(argv)

    built = executable(args.image.read_bytes(), args.image_origin,
                       entry_point(args.map.read_text()))
    args.output.write_bytes(built)
    print(f"{args.output}: {len(built):,} bytes")
    if args.reference:
        original = args.reference.read_bytes()
        if built != original:
            count = sum(a != b for a, b in zip(built, original)) + abs(len(built) - len(original))
            print(f"ERROR: {count:,} byte(s) differ from {args.reference}", file=sys.stderr)
            return 1
        print(f"identical to {args.reference}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
