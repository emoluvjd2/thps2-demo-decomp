#!/bin/bash
# Take files out of the game's archive, CD.WAD.
#
#   bash tools/unpack_wad.sh FOLDER OUTPUT NAME...
#
# FOLDER has CD.HED and CD.WAD from the disc. The archive of the final game has no
# names in it, only a checksum of each, so you have to know what a file is called.
# The demos have the names: "strings CD.HED" lists them.
# docs/archives.md describes both files.

set -euo pipefail

if [ $# -lt 3 ]; then
    sed -n '2,/^$/s/^# \{0,1\}//p' "$0"
    exit 2
fi
folder="$1" output="$2"
shift 2
for file in CD.HED CD.WAD; do
    [ -f "$folder/$file" ] || { echo "there is no $file in $folder" >&2; exit 1; }
done
mkdir -p "$output"

# The place and the size of each file, by its checksum or its name.
declare -A entries
if [ "$(tail -c 4 "$folder/CD.HED" | od -An -tx1 | tr -d ' ')" = ffffffff ]; then
    # The demos: a name, filled up with zeros to a multiple of 4, then offset and size.
    names=1
    while read -r name offset size; do
        entries[${name,,}]="$offset $size"
    done < <(od -An -v -tu1 -w4 "$folder/CD.HED" | awk '
        part == 0 && $1 == 255 { exit }
        part == 0 { for (i = 1; i <= 4 && $i; i++) name = name sprintf("%c", $i); if (i <= 4) part = 1; next }
        { number = $1 + 256 * ($2 + 256 * ($3 + 256 * $4)) }
        part == 1 { offset = number; part = 2; next }
        { printf "%s %.0f %.0f\n", name, offset, number; name = ""; part = 0 }')
else
    # The final game: checksum, offset and size.
    names=0
    while read -r checksum offset size; do
        [ "$checksum" != 0 ] || break
        entries[$checksum]="$offset $size"
    done < <(od -An -v -tu4 -w12 "$folder/CD.HED")
fi

checksum() {
    local text="$1" sum=$((0xFFFFFFFF)) letter c i bit
    for ((i = 0; i < ${#text}; i++)); do
        printf -v letter '%d' "'${text:i:1}"
        c=$(((letter ^ sum) & 0xFF))
        for ((bit = 0; bit < 8; bit++)); do
            sum=$(((sum << 1 | sum >> 31) & 0xFFFFFFFF))
            if ((c & 1)); then sum=$((sum ^ 0xEDB88320)); fi
            c=$((c >> 1))
        done
    done
    echo "$sum"
}

for name in "$@"; do
    key="${name,,}"
    [ "$names" = 1 ] || key=$(checksum "$key")
    if [ -z "${entries[$key]:-}" ]; then
        echo "$name is not in the archive" >&2
        exit 1
    fi
    read -r offset size <<< "${entries[$key]}"
    tail -c +$((offset + 1)) "$folder/CD.WAD" | head -c "$size" > "$output/$name" || [ $? = 141 ]
done
