#!/usr/bin/env bash
# Prepare the public source check on Linux or WSL.
set -euo pipefail
cd -- "$(dirname -- "$0")"

if (( $# > 1 )) || [[ $# == 1 && "$1" != --egcs-1.1.1 ]]; then
    echo "Usage: bash setup_toolchain.sh [--egcs-1.1.1]" >&2
    exit 2
fi

for program in cpp python3; do
    command -v "$program" >/dev/null || { echo "Missing $program" >&2; exit 1; }
done
python3 tools/psyq_sdk_headers.py --prepare

compiler=toolchain/gcc-2.91.66-psx
archive=gcc-2.91.66-psx.tar.gz
sha256=25667f9cc2be6fcce38ada9b466fdf9dccf7fd02f86af2fda7019173f308c833
verify=toolchain/verify_compiler.py

if [[ ${1:-} == --egcs-1.1.1 ]]; then
    python3 "$verify" --check --egcs-1.1.1
    echo "Ready to run bash test_all_tu.sh --egcs-1.1.1"
    exit 0
fi

if [[ ! -e "$compiler" ]]; then
    stage=$(mktemp -d toolchain/.download.XXXXXXXX)
    trap 'rm -rf -- "$stage"' EXIT
    wget -O "$stage/$archive" \
        "https://github.com/decompals/old-gcc/releases/download/0.13/$archive"
    printf '%s  %s\n' "$sha256" "$stage/$archive" | sha256sum --check
    mkdir "$stage/compiler"
    tar xzf "$stage/$archive" -C "$stage/compiler"
    chmod +x "$stage/compiler/cc1" "$stage/compiler/cc1plus"
    python3 "$verify" --check "$stage/compiler" >/dev/null
    mv -T "$stage/compiler" "$compiler"
fi

python3 "$verify" --check "$compiler"
[[ -x "$compiler/cc1plus" ]] || { echo "$compiler/cc1plus needs execute permission" >&2; exit 1; }
echo "Ready to run bash test_all_tu.sh"
