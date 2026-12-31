#!/bin/bash
# Pack the linked program as a PlayStation executable.
#
#   bash tools/psx_exe.sh IMAGE MAP OUTPUT
#
# This makes no code. Sony's CPE2X.EXE did it for the original build; it is a DOS
# program, which wibo cannot run. The file is a header of 2,048 bytes, then the
# image, filled up with zeros to a multiple of 2,048.

set -euo pipefail

image="$1" map="$2" output="$3"
origin=0x80010000
stack=0x801FFFF0        # CPE2X's own choice
license="Sony Computer Entertainment Inc. for North America area"

entry="$(tr -d '\r' < "$map" | sed -n 's/^ \([0-9A-F]\{8\}\) __SN_ENTRY_POINT$/\1/p' | head -n 1)"
if [ -z "$entry" ]; then
    echo "$map does not have the address where the program starts" >&2
    exit 1
fi
size=$(( ($(stat -c %s "$image") + 2047) / 2048 * 2048 ))

# A number as four bytes, the lowest first.
word() {
    local shift
    for shift in 0 8 16 24; do
        printf "\\x$(printf %02x $(( $1 >> shift & 255 )))"
    done
}

zeros() {
    head -c "$1" /dev/zero
}

{
    printf 'PS-X EXE'; zeros 8              # 00
    word 0x$entry; word 0                   # 10  start, global pointer
    word $origin; word $size                # 18  address and size of the image
    zeros 16                                # 20
    word $stack; zeros 24                   # 30
    printf %s "$license"                    # 4C
    zeros $(( 2048 - 0x4C - ${#license} ))
    cat "$image"
    zeros $(( size - $(stat -c %s "$image") ))
} > "$output"
