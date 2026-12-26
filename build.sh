#!/usr/bin/env bash
# Compile every C++ file to the compiler's assembly listing.
set -euo pipefail
cd -- "$(dirname -- "$0")"

check=false
fallback=false
for arg in "$@"; do
    case "$arg" in
        --check) check=true ;;
        --compile) check=false ;;
        --egcs-1.1.2) fallback=true ;;
        *) echo "Usage: bash build.sh [--check|--compile] [--egcs-1.1.2]" >&2; exit 2 ;;
    esac
done

verify=(python3 toolchain/verify_compiler.py --check)
if "$fallback"; then
    # EGCS 1.1.2 compiles the source but is not the demo's compiler.
    verify+=(--egcs-1.1.2)
    compiler=(toolchain/gcc-2.91.66-psx/cc1plus)
    output=output/assembly-egcs-1.1.2
else
    # The wrapper runs toolchain/gcc-2.91.60-psx/cc1plus and writes data before functions.
    compiler=(python3 toolchain/egcs-1.1.1-psx/cc1plus)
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
