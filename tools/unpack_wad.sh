#!/bin/bash
# Take files out of the final game's archive, CD.WAD.
#
#   bash tools/unpack_wad.sh FOLDER OUTPUT NAME...
#
# FOLDER has CD.HED and CD.WAD from the disc. The archive has no names in it, only
# a checksum of each, so you have to know what a file is called.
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

# Each entry of the directory: checksum, offset and size.
declare -A entries
while read -r checksum offset size; do
    [ "$checksum" != 0 ] || break
    entries[$checksum]="$offset $size"
done < <(od -An -v -tu4 -w12 "$folder/CD.HED")

for name in "$@"; do
    lower="${name,,}"
    sum=$((0xFFFFFFFF))
    for ((i = 0; i < ${#lower}; i++)); do
        printf -v letter '%d' "'${lower:i:1}"
        c=$(((letter ^ sum) & 0xFF))
        for ((bit = 0; bit < 8; bit++)); do
            sum=$(((sum << 1 | sum >> 31) & 0xFFFFFFFF))
            if ((c & 1)); then sum=$((sum ^ 0xEDB88320)); fi
            c=$((c >> 1))
        done
    done
    if [ -z "${entries[$sum]:-}" ]; then
        echo "$name is not in the archive" >&2
        exit 1
    fi
    read -r offset size <<< "${entries[$sum]}"
    tail -c +$((offset + 1)) "$folder/CD.WAD" | head -c "$size" > "$output/$name" || [ $? = 141 ]
done
