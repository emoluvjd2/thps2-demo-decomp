#!/usr/bin/env python3
"""Write the PlayStation executable file from the linked image, and read ranges of one.

This is packaging and makes no code. Sony's CPE2X.EXE did it for the original
build; it is a DOS program, and neither wibo nor Wine runs those. SN meant SLINK
to write this format too, but Beta 3.0 refuses its own /pse option.

A PS-X EXE is a 2048-byte header, then the image, padded with zeros to a whole
2048-byte sector. The header holds the entry point, the address and padded size
of the image, the initial stack pointer and the license line of the sales
region.
"""

from __future__ import annotations

import argparse
import re
import struct
import sys
from pathlib import Path

SECTOR = 2048
MAGIC = b"PS-X EXE"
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
    header[0:8] = MAGIC
    struct.pack_into("<IIII", header, 0x10, entry, 0, origin, len(padded))
    struct.pack_into("<I", header, 0x30, STACK_POINTER)
    header[0x4C:0x4C + len(LICENSE_LINE)] = LICENSE_LINE
    return bytes(header) + padded


def executable_slice(image: bytes, address: int, size: int) -> bytes:
    """Return a runtime-addressed range from a complete PS-X EXE image."""
    if len(image) < SECTOR or image[:8] != MAGIC:
        raise ValueError("input is not a complete PS-X EXE")
    if size < 0:
        raise ValueError("requested range has a negative size")

    load_address = int.from_bytes(image[0x18:0x1C], byteorder="little")
    payload_size = int.from_bytes(image[0x1C:0x20], byteorder="little")
    payload_end = SECTOR + payload_size
    if payload_end > len(image):
        raise ValueError(
            f"PS-X EXE declares {payload_size} payload bytes but only "
            f"{max(0, len(image) - SECTOR)} are present"
        )

    relative = address - load_address
    if relative < 0 or relative + size > payload_size:
        raise ValueError(
            f"runtime range 0x{address:08X}-0x{address + size:08X} is outside "
            f"the loaded payload"
        )
    start = SECTOR + relative
    return image[start:start + size]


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
    if args.reference and not args.reference.is_file():
        print(f"ERROR: {args.reference} is missing: {args.output} was written but not compared", file=sys.stderr)
        return 1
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
