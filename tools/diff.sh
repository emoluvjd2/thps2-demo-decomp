#!/bin/bash
# Compare a built file with the original.
#
#   bash tools/diff.sh BUILT ORIGINAL SOURCE [MAP HEADER ORIGIN]
#
# With a map it names the functions and data that differ. HEADER is the number of
# bytes in front of the code, ORIGIN the address of the first byte after them, in
# hexadecimal.
#
# The original holds line numbers of the developers' files: the C++ passes
# __LINE__ to some functions, which do nothing with it. Our lines are others, so
# these numbers are counted and don't make the file a wrong one. A difference is
# taken for a line number only if both files load a constant into the same register
# there (addiu REGISTER,$zero,NUMBER), and ours is the number of a line with
# __LINE__ in the folder SOURCE.
#
# The map doesn't have static functions, so a difference in one is shown under the
# function in front of it. When a function gets another size, everything behind it
# moves and the addresses in most other functions change too: start with the
# functions you have worked on.

set -euo pipefail

built="$1" original="$2" source="$3" map="${4:-/dev/null}" header="${5:-0}" origin="${6:-0}"
if cmp -s "$built" "$original"; then
    [ $# -eq 3 ] || echo "$built: identical"
    exit 0
fi
size=$(stat -c %s "$built") original_size=$(stat -c %s "$original")
[ "$size" = "$original_size" ] || echo "$built: $size bytes, the original has $original_size"

words() { od -An -v -t u4 -w4 --endian=little "$1"; }
{
    grep -n -h '__LINE__' "$source"/*.cpp "$source"/*.h | sed -n 's|^\([0-9]*\): *[^ /*].*|L \1|p'
    # The symbols in the order of their addresses, without those that the linker
    # makes for the sections.
    tr -d '\r' < "$map" | sed -n 's/^ \([0-9A-F]\{8\}\) \([^ ]*\)$/S \1 \2/p' |
        { grep -v -E ' (_.*_(obj|objend|org|orgend|size)|__SN_GP_BASE)$' || true; } | LC_ALL=C sort -s -k 2,2
    paste -d ' ' <(words "$built") <(words "$original") | awk '$1 != $2 { print "D", (NR - 1) * 4, $1, $2 }'
} | awk -v built="$built" -v header="$header" -v origin="$origin" -v resized="$((size != original_size))" -v named="$(($# > 3))" '
    function number(hex,   i, value) {
        for (i = 1; i <= length(hex); i++)
            value = value * 16 + index("0123456789ABCDEF", substr(hex, i, 1)) - 1
        return value
    }
    BEGIN { start = number(origin) }
    $1 == "L" { line[$2]; next }
    $1 == "S" && number($2) < start { next }
    $1 == "S" { address[++count] = number($2); name[count] = $3; next }
    {
        # 0x2400 to 0x241F: addiu with $zero as its source.
        instruction = int($3 / 65536)
        if (instruction == int($4 / 65536) && instruction >= 9216 && instruction < 9248 && $3 % 65536 in line) {
            lines++
            next
        }
        place = $2 - header + start
        while (at < count && address[at + 1] <= place) at++
        if (!(at in words)) order[++found] = at
        words[at]++
        wrong++
    }
    END {
        if (!wrong && !resized) print built ": identical, except for " lines " line numbers"
        else if (!named) print built ": " wrong + 0 " words differ from the original"
        if (named)
            for (i = 1; i <= found; i++)
                printf "%8d words  %s\n", words[order[i]], order[i] ? name[order[i]] : "(header)"
        exit (wrong || resized)
    }'
