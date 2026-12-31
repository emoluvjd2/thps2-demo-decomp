#!/bin/bash
# Collect the tools that the build needs in toolchain/sdk.
#
#   bash toolchain/setup.sh FOLDER...
#
# The folders are where you have the unpacked Psy-Q discs, the linkers, wibo and
# the source of the compiler, egcs-1.1.1.tar.bz2. How they are arranged and
# whether names are in capitals makes no difference: this looks for the names in
# files.sha256 and takes a file when its hash is right. It can run more than
# once and says what is still missing. Nothing in the folders is changed.

set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
sdk="$here/sdk"
compiler="$here/egcs-1.1.1/cc1plus"
if [ $# -eq 0 ]; then
    sed -n '2,/^$/s/^# \{0,1\}//p' "$0"
    exit 2
fi

for folder in "$@"; do
    [ -d "$folder" ] || { echo "$folder is not a folder" >&2; exit 2; }
done
echo "looking through $*"
files="$(find -L "$@" -type f 2> /dev/null || true)"
# find_file NAME: print each file of that name in the folders.
find_file() { grep -i "/${1//./\\.}\$" <<< "$files" || true; }

mkdir -p "$sdk/bin" "$sdk/include"
missing=0
declare -A done_with
while read -r hash place name; do
    case "$hash" in '#'*|'') continue ;; esac
    # Several lines may name the same place: each of those versions will do.
    [ -z "${done_with[$place]:-}" ] || continue
    if [ -f "$sdk/$place" ] && [ "$(sha256sum < "$sdk/$place")" = "$hash  -" ]; then
        done_with[$place]=yes
        continue
    fi
    while IFS= read -r file; do
        if [ "$(sha256sum < "$file")" = "$hash  -" ]; then
            mkdir -p "$(dirname "$sdk/$place")"
            cat "$file" > "$sdk/$place"
            done_with[$place]=yes
            break
        fi
    done < <(find_file "${name:-$(basename "$place")}")
done < "$here/files.sha256"

while read -r hash place name; do
    case "$hash" in '#'*|'') continue ;; esac
    if [ -z "${done_with[$place]:-}" ]; then
        name="${name:-$(basename "$place")}"
        if [ -n "$(find_file "$name")" ]; then
            echo "missing: $place. There is a $name, but not a version that files.sha256 names."
        else
            echo "missing: $place. There is no $name in the folders."
        fi
        done_with[$place]=missing
        missing=1
    fi
done < "$here/files.sha256"

# Sony's headers include each other in lower case and have names in capitals.
# That is no difference on DOS but is one on Linux, so keep them under both.
(cd "$sdk" && find include -type f) | while read -r header; do
    if [ "$header" != "${header,,}" ]; then
        mkdir -p "$(dirname "$sdk/${header,,}")"
        cmp -s "$sdk/$header" "$sdk/${header,,}" || cp "$sdk/$header" "$sdk/${header,,}"
    fi
done

if [ ! -x "$sdk/bin/wibo" ]; then
    # The releases for Linux are called wibo, wibo-i686 or wibo-x86_64.
    wibo="$(command -v wibo || { find_file wibo; find_file wibo-i686; find_file wibo-x86_64; } | head -n 1)"
    if [ -n "$wibo" ]; then
        cp "$wibo" "$sdk/bin/wibo"
        chmod +x "$sdk/bin/wibo"
    else
        echo "missing: wibo, from https://github.com/decompals/wibo/releases"
        missing=1
    fi
fi

if ! bash "$here/egcs-1.1.1/check.sh" 2> /dev/null; then
    source="$(find_file egcs-1.1.1.tar.bz2 | head -n 1)"
    if [ -n "$source" ]; then
        bash "$here/egcs-1.1.1/build.sh" "$source"
    else
        echo "missing: egcs-1.1.1.tar.bz2, from https://gcc.gnu.org/pub/gcc/old-releases/egcs/"
        missing=1
    fi
fi

[ "$missing" = 0 ] && echo "Everything is there. Now run: make -j8 all"
exit "$missing"
