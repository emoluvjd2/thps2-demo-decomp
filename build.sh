#!/usr/bin/env bash
# Compile every C++ file to the compiler's unedited assembly listing.
set -euo pipefail
cd -- "$(dirname -- "$0")"

check=false
psyq=false
for arg in "$@"; do
    case "$arg" in
        --check) check=true ;;
        --compile) check=false ;;
        --psyq) psyq=true ;;
        *) echo "Usage: bash build.sh [--check|--compile] [--psyq]" >&2; exit 2 ;;
    esac
done

verify=(python3 toolchain/verify_egcs_1_1_2.py --check)
if "$psyq"; then
    verify+=(--psyq)
    compiler=(toolchain/wibo toolchain/psyq-4.5/bin/CC1PLPSX.EXE)
    output=output/assembly-psyq
else
    compiler=(toolchain/gcc-2.91.66-psx/cc1plus)
    output=output/assembly
fi
"${verify[@]}" >/dev/null
include=$(python3 tools/psyq_sdk_headers.py --check --print-include-root)

source tools/tu_compiler_flags.sh
read -r -a flags <<< "${THPS2_COMPILER_FLAGS:?}"
flags+=("-G${THPS2_GP_SIZE:?}" -msoft-float -mno-abicalls)

shopt -s nullglob
sources=(src/*.cpp)
if (( ${#sources[@]} == 0 )); then
    echo "No C++ sources found under src/" >&2
    exit 1
fi

tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
failures=0
for file in "${sources[@]}"; do
    name=$(basename "$file" .cpp)
    if cpp -E -nostdinc -Isrc -I"$include" "$file" -o "$tmp/$name.i" &&
       "${compiler[@]}" -quiet "${flags[@]}" <"$tmp/$name.i" >"$tmp/$name.s" &&
       [[ -s "$tmp/$name.s" ]]; then
        echo "OK   $file"
    else
        echo "FAIL $file" >&2
        (( failures += 1 ))
    fi
done

"${verify[@]}" >/dev/null
python3 tools/psyq_sdk_headers.py --check >/dev/null
echo "$(( ${#sources[@]} - failures )) passed, $failures failed"
(( failures == 0 )) || exit 1
if ! "$check"; then
    mkdir -p "$output"
    cp -- "$tmp"/*.s "$output/"
    echo "Assembly written to $output/"
fi
