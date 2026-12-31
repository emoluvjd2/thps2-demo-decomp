# License scope and third-party notice

This repository is not distributed under a single blanket license.

## Project-authored material

The build files, the scripts in `tools/` and `toolchain/` and the documentation
were written for this project. A license applies only to a file that carries an
SPDX license identifier or is named below under its license. At present that is
only the patches for the compiler: no other file here has a license, and none is
licensed merely because it appears in this repository. Third-party tools remain
under their respective licenses.

## Reconstructed and target-derived material

Unless a file explicitly states otherwise, no license is granted by this
project for:

- reconstructed or decompiled target-program source;
- target-derived assembly, symbols, types, constants, strings, tables, or data;
- original executable, debug, SDK, asset, or toolchain files;
- generated exports or files containing material from the target; or
- material carrying a separate third-party notice.

This includes the source under `src/`, which is derived from the shipped programs.

## Patches for the compiler

The patches in `toolchain/egcs-1.1.1/patches/` change GCC and are under its
license, the GNU General Public License, version 2 or later. Its text is in
`COPYING` there. The first three come
from [decompals/old-gcc](https://github.com/decompals/old-gcc).

The project makes no claim of ownership over THPS2 or other third-party
material and cannot grant permission on behalf of its rights holders.

## Trademarks and affiliation

This is an unofficial project. It is not affiliated with, sponsored by, or
endorsed by the game's developers, publishers, platform owner, athletes, or
other rights holders. All names and marks remain the property of their
respective owners.
