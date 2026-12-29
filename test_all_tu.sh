#!/usr/bin/env bash
# Compile every C++ unit, without the assembler and the linker.
#
#   bash test_all_tu.sh                # with EGCS 1.1.1, the demo's compiler
#   bash test_all_tu.sh --egcs-1.1.2   # with the fallback, which needs no sign-in
#   bash test_all_tu.sh --listings     # also keep the listings in output/assembly/
#
# It needs the Psy-Q headers and the compiler, but no Sony or SN program.
set -euo pipefail
cd -- "$(dirname -- "$0")"

keep=false
verify=(python3 toolchain/verify_compiler.py --check)
# The wrapper runs toolchain/gcc-2.91.60-psx/cc1plus and writes data before functions.
compiler=(python3 toolchain/egcs-1.1.1-psx/cc1plus)
output=output/assembly
for arg in "$@"; do
    case "$arg" in
        --listings) keep=true ;;
        --egcs-1.1.2)
            verify+=(--egcs-1.1.2)
            compiler=(toolchain/gcc-2.91.66-psx/cc1plus)
            output=output/assembly-egcs-1.1.2
            ;;
        *) echo "Usage: bash test_all_tu.sh [--egcs-1.1.2] [--listings]" >&2; exit 2 ;;
    esac
done
"${verify[@]}" >/dev/null
include=$(python3 tools/psyq_sdk_headers.py --check --print-include-root)
mapfile -t preprocess < <(python3 tools/canonical_compiler.py --preprocessor UNIT.cpp)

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
    if "${preprocess[@]}" -Isrc -I"$include" "$file" -o "$tmp/$name.i" &&
       "${compiler[@]}" -quiet "${flags[@]}" "$tmp/$name.i" -o "$tmp/$name.s" &&
       [[ -s "$tmp/$name.s" ]]; then
        echo "OK   $file"
    else
        echo "FAIL $file" >&2
        (( failures += 1 ))
    fi
done

echo "$(( ${#sources[@]} - failures )) passed, $failures failed"
(( failures == 0 )) || exit 1
if "$keep"; then
    mkdir -p "$output"
    cp -- "$tmp"/*.s "$output/"
    echo "Listings written to $output/"
fi
