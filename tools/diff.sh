#!/bin/bash
# Name the functions and data in which a built file differs from the original.
#
#   bash tools/diff.sh BUILT ORIGINAL MAP HEADER ORIGIN
#
# HEADER is the number of bytes in front of the code, ORIGIN the address of the
# first byte after them, in hexadecimal.
#
# The map doesn't have static functions, so a difference in one is shown under the
# function in front of it. When a function gets another size, everything behind it
# moves and the addresses in most other functions change too: start with the
# functions you have worked on.

set -euo pipefail

built="$1" original="$2" map="$3" header="$4" origin="$5"
if cmp -s "$built" "$original"; then
    echo "$built: identical"
    exit 0
fi
echo "$built: $(stat -c %s "$built") bytes, the original has $(stat -c %s "$original")"

# The symbols in the order of their addresses, then the places that differ.
{
    # without those that the linker makes for the sections.
    tr -d '\r' < "$map" | sed -n 's/^ \([0-9A-F]\{8\}\) \([^ ]*\)$/S \1 \2/p' |
        grep -v -E ' (_.*_(obj|objend|org|orgend|size)|__SN_GP_BASE)$' | LC_ALL=C sort -s -k 2,2
    { cmp -l "$built" "$original" 2> /dev/null || true; } | sed 's/^/D /'
} | awk -v header="$header" -v origin="$origin" '
    function number(hex,   i, value) {
        for (i = 1; i <= length(hex); i++)
            value = value * 16 + index("0123456789ABCDEF", substr(hex, i, 1)) - 1
        return value
    }
    BEGIN { start = number(origin) }
    $1 == "S" && number($2) < start { next }
    $1 == "S" { address[++count] = number($2); name[count] = $3; next }
    {
        place = $2 - 1 - header + start
        while (at < count && address[at + 1] <= place) at++
        if (!(at in bytes)) order[++found] = at
        bytes[at]++
    }
    END {
        for (i = 1; i <= found; i++)
            printf "%8d bytes  %s\n", bytes[order[i]], order[i] ? name[order[i]] : "(header)"
    }'
