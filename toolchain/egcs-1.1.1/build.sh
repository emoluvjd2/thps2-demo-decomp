#!/bin/bash
# Build the C++ compiler, cc1plus of EGCS 1.1.1, from the official source.
#
#   bash toolchain/egcs-1.1.1/build.sh egcs-1.1.1.tar.bz2
#
# The source is on https://gcc.gnu.org/pub/gcc/old-releases/egcs/. On Ubuntu the
# build needs the packages make, bzip2, patch, bison, flex and gcc-multilib. It
# takes a few minutes and leaves toolchain/egcs-1.1.1/cc1plus behind. It was tested
# with GCC 13; newer ones are stricter about C of this age.
#
# Patches 1 to 3 and the options are those of decompals/old-gcc, at commit
# cf70ec58bce58128732062bc9930045c82904cbb. README.md here explains patch 4.

set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
if [ $# -ne 1 ] || [ ! -f "$1" ]; then
    echo "usage: bash $0 egcs-1.1.1.tar.bz2" >&2
    exit 2
fi
archive="$(realpath "$1")"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
echo "unpacking"
tar xf "$archive" --strip-components=1
grep -q '"egcs-2.91.60 19981201 (egcs-1.1.1 release)"' gcc/version.c || {
    echo "$archive is not the source of EGCS 1.1.1" >&2
    exit 1
}

echo "patching"
find . -name '*.c' -exec sed -i 's/include <varargs.h>/include <stdarg.h>/' {} +
patch -s -p1 < "$here/patches/1-psx.patch"
patch -s gcc/config/mips/mips.h "$here/patches/2-mips.patch"
patch -s gcc/obstack.h "$here/patches/3-obstack.patch"
patch -s -p1 < "$here/patches/4-data-first.patch"

run() {
    "$@" > log 2>&1 || { tail -n 30 log >&2; echo "failed: $*" >&2; exit 1; }
}

echo "compiling"
for part in libiberty gcc; do
    (cd "$part" && run ./configure --target=mips-sony-psx --prefix=/opt/cross \
        --with-endian-little --with-gnu-as --disable-gprof --disable-gdb \
        --disable-werror --host=i386-pc-linux --build=i386-pc-linux)
done
# The source is C of 1998 for 32-bit computers.
flags="-std=gnu89 -m32 -static -fcommon -w"
run make -C libiberty CFLAGS="$flags"
run make -C gcc -j"$(nproc)" cc1plus CFLAGS="$flags"

bash "$here/check.sh" gcc/cc1plus
cp gcc/cc1plus "$here/cc1plus"
echo "built $here/cc1plus"
