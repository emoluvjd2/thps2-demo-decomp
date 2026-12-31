#!/bin/bash
# Check that a compiler is EGCS 1.1.1 with the patches of this folder.
#
#   bash toolchain/egcs-1.1.1/check.sh [CC1PLUS]
#
# The file differs with the computer that built it, so no hash can identify it.
# This compares its version, and what it writes for check.ii, with what is
# expected. check.ii has small and large variables behind the functions that use
# them, a virtual function, an address that is split in two, and loops. Without an
# argument this checks the cc1plus in this folder.

set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
compiler="$(realpath -m "${1:-$here/cc1plus}")"
if [ ! -x "$compiler" ]; then
    echo "$compiler is missing: build it with toolchain/egcs-1.1.1/build.sh" >&2
    exit 1
fi
cd "$here"
version="$("$compiler" -quiet -version < /dev/null 2>&1 > /dev/null | head -n 1)"
if [[ "$version" != *"egcs-2.91.60 19981201 (egcs-1.1.1 release)"* ]]; then
    echo "$compiler is not EGCS 1.1.1: $version" >&2
    exit 1
fi
if ! "$compiler" -quiet -O2 -fno-exceptions -fno-rtti -fvtable-thunks -G16 \
        -msoft-float -mno-abicalls check.ii -o - | cmp -s - check.s; then
    echo "$compiler does not write what the patched EGCS 1.1.1 writes for check.ii" >&2
    exit 1
fi
