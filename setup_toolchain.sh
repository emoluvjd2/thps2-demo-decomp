#!/usr/bin/env bash
# Prepare the build on Linux or WSL.
#
#   bash setup_toolchain.sh                # headers, EGCS 1.1.1, and a check of the other tools
#   bash setup_toolchain.sh --egcs-1.1.2   # headers and the fallback compiler, for test_all_tu.sh only
#
# It downloads only the fallback compiler. docs/toolchain_setup.md lists the files to supply.
set -euo pipefail
cd -- "$(dirname -- "$0")"

if (( $# > 1 )) || [[ $# == 1 && "$1" != --egcs-1.1.2 ]]; then
    echo "Usage: bash setup_toolchain.sh [--egcs-1.1.2]" >&2
    exit 2
fi

for program in cpp python3; do
    command -v "$program" >/dev/null || { echo "Missing $program" >&2; exit 1; }
done
python3 tools/psyq_sdk_headers.py --prepare

verify=toolchain/verify_compiler.py
mode=${1:-}
if [[ -n "$mode" ]]; then
    # The fallback. It compiles the source but is not the demo's compiler.
    compiler=toolchain/gcc-2.91.66-psx
    archive=gcc-2.91.66-psx.tar.gz
    sha256=25667f9cc2be6fcce38ada9b466fdf9dccf7fd02f86af2fda7019173f308c833
else
    # EGCS 1.1.1, the compiler the demo matches.
    compiler=toolchain/gcc-2.91.60-psx
    archive=gcc-2.91.60-psx.tar.gz
    sha256=249f9dc0a5553c8a52b35c88802515bed0200cb23d4fbf0bb13c2fa2ec0b1bec
fi

if [[ ! -e "$compiler" ]]; then
    stage=$(mktemp -d toolchain/.download.XXXXXXXX)
    trap 'rm -rf -- "$stage"' EXIT
    if [[ -n "$mode" ]]; then
        wget -O "$stage/$archive" \
            "https://github.com/decompals/old-gcc/releases/download/0.13/$archive"
    elif [[ -f toolchain/$archive ]]; then
        cp -- "toolchain/$archive" "$stage/$archive"
    elif [[ -f toolchain/gcc-2.91.60-psx.zip ]]; then
        # The artifact as a browser saves it: a ZIP that holds the archive.
        python3 -c 'import sys, zipfile; zipfile.ZipFile(sys.argv[1]).extract(sys.argv[2], sys.argv[3])' \
            toolchain/gcc-2.91.60-psx.zip "$archive" "$stage" 2>/dev/null || {
            echo "toolchain/gcc-2.91.60-psx.zip is not the artifact with $archive. Download it again; see the README." >&2
            exit 1
        }
    else
        cat >&2 <<'MESSAGE'
The EGCS 1.1.1 compiler is missing. No old-gcc release includes it yet, so
it comes from the build run of decompals/old-gcc, which needs a GitHub sign-in:

  1. Open https://github.com/decompals/old-gcc/actions/runs/38361860199
  2. Download the artifact gcc-2.91.60-psx.
  3. Save it as toolchain/gcc-2.91.60-psx.zip and run this script again.

The README has the GitHub CLI command and a fallback that needs no sign-in.
MESSAGE
        exit 1
    fi
    printf '%s  %s\n' "$sha256" "$stage/$archive" | sha256sum --check
    mkdir "$stage/compiler"
    tar xzf "$stage/$archive" -C "$stage/compiler"
    chmod +x "$stage/compiler/cc1" "$stage/compiler/cc1plus"
    python3 "$verify" --check ${mode:+"$mode"} "$stage/compiler" >/dev/null
    mv -T "$stage/compiler" "$compiler"
fi

python3 "$verify" --check ${mode:+"$mode"}
echo "Ready to compile the source: bash test_all_tu.sh${mode:+ $mode}"
[[ -z "$mode" ]] || exit 0

# The whole build also needs the programs and libraries of Sony and SN.
if python3 toolchain/verify_toolchain.py --check >/dev/null; then
    echo "Ready to build the executable: bash build.sh"
    [[ -f original/SLUS_900.86 ]] ||
        echo "original/SLUS_900.86 is missing, so there is nothing to compare the result with."
else
    echo "The line above names the first file that build.sh still needs. See docs/toolchain_setup.md." >&2
fi
