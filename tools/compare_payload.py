#!/usr/bin/env python3
"""Compare a PS-X EXE payload with a flat PSYLINK image in address order."""

import argparse
from pathlib import Path
import struct


HEADER_SIZE = 0x800
MAGIC = b"PS-X EXE"


def read_payload(path, load_address):
    exe = path.read_bytes()
    if len(exe) < HEADER_SIZE or not exe.startswith(MAGIC):
        raise ValueError("invalid or truncated PS-X EXE header")
    address, size = struct.unpack_from("<II", exe, 0x18)
    if address != load_address:
        raise ValueError(f"load address differs from EXE address 0x{address:08X}")
    if address % 4 or size % 4 or not size:
        raise ValueError("EXE payload must be nonempty and word-aligned")
    if len(exe) != HEADER_SIZE + size:
        raise ValueError(f"EXE length disagrees with declared payload of {size} bytes")
    return exe[HEADER_SIZE:]


def report(unit, matches, total):
    print(f"{matches}/{total} {unit} match ({matches / total:.2%}), {total - matches} differ")


def byte_at(data, offset):
    return f"0x{data[offset]:02X}" if offset < len(data) else "EOF"


def compare(original, rebuilt, address):
    span = max(len(original), len(rebuilt))
    overlap = min(len(original), len(rebuilt))
    print(f"Load address 0x{address:08X}")
    print(f"Original payload {len(original)} bytes, rebuilt image {len(rebuilt)} bytes")
    report("bytes", sum(a == b for a, b in zip(original, rebuilt)), span)
    # Each unmatched tail counts against the total, including any partial word.
    words = sum(original[i:i + 4] == rebuilt[i:i + 4] for i in range(0, overlap, 4))
    report("words", words, (span + 3) // 4)
    if original == rebuilt:
        return 0
    first = next((i for i in range(overlap) if original[i] != rebuilt[i]), overlap)
    print(f"First difference at 0x{address + first:08X} (offset 0x{first:X}), "
          f"original {byte_at(original, first)}, rebuilt {byte_at(rebuilt, first)}")
    return 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path, help="original PS-X EXE")
    parser.add_argument("rebuilt", type=Path, help="raw address-ordered PSYLINK output")
    parser.add_argument("--load-address", required=True,
                        help="address of byte zero in the raw image, e.g. 0x80010000")
    args = parser.parse_args()
    try:
        address = int(args.load_address, 0)
        original = read_payload(args.original, address)
        rebuilt = args.rebuilt.read_bytes()
        if not rebuilt or rebuilt.startswith(MAGIC):
            raise ValueError("expected a nonempty raw image without an EXE header")
        if address + max(len(original), len(rebuilt)) > 1 << 32:
            raise ValueError("image crosses the 32-bit address limit")
    except (OSError, ValueError) as error:
        parser.error(str(error))
    return compare(original, rebuilt, address)


if __name__ == "__main__":
    raise SystemExit(main())
