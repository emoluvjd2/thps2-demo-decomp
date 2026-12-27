# THPS2 Demo Decompilation

I started this project to study the animation format used by games built on
the Big Guns engine. It grew into a decompilation of the PlayStation THPS2
demo (`SLUS_900.86`). The goal is to rebuild the original executable byte for
byte from readable source and use the demo's debug symbols to help study
the final game.

## How close is the rebuild?

**The rebuilt executable is identical to the demo's.** Every function matches.

| Measurement | Matches | Percent |
| --- | ---: | ---: |
| Complete functions | 1,646 / 1,646 | 100% |
| Instruction words | 138,725 / 138,725 | 100% |
| Bytes of the linked image | 878,644 / 878,644 | 100% |
| Bytes of the executable file | 882,688 / 882,688 | 100% |

A function counts only if its length and every instruction word agree,
including the relocation fields. [The progress report](build/report.json)
counts partial matches by whole instruction words. The [GitHub workflow](.github/workflows/progress.yml)
validates the report and uploads it for [decomp.dev](https://decomp.dev).

The image is compared with the demo's payload at the same offsets. The
research build then writes the PS-X EXE header and the zero padding to a
2,048-byte boundary, and compares the whole file with `SLUS_900.86`. This
repository has the source and that last step, but not the assembler, linker
or libraries needed to link the image.

### What changed since December 19

The earlier report used the stock Psy-Q 4.5 compiler and counted 1,625
functions, and its link put code away from the original addresses. Three
findings closed most of that gap.

- **Compiler.** The demo matches EGCS 1.1.1 (`egcs-2.91.60`), not 1.1.2. The
  build uses the unmodified [decompals](https://github.com/decompals/old-gcc)
  build of the official source.
- **Order of data and functions.** Sony's compiler writes a unit's data
  before its functions. ASPSX uses the shorter `$gp`-relative address only
  for a small object it has already seen defined. [A small wrapper](toolchain/egcs-1.1.1-psx/cc1plus)
  moves each complete function after the unit's data. It changes no
  instruction or directive.
- **Linker.** The demo was linked with SN's SLINK, not PSYLINK. With SLINK
  Beta 3.0 from the Psy-Q 4.4 disc, the image has the demo's layout.

The source went through a cleanup as well.

- It has no `register`, `asm`, `__attribute__` or `#pragma`, no `extern` in
  a `.cpp` file beyond `extern "C"`, and no compiler symbol names. The
  remaining inline assembly in [gte_extensions.h](src/gte_extensions.h)
  accesses the PlayStation geometry coprocessor.
- Notes about addresses, registers and the compiler are gone. Every function
  has a comment that says what it does.
- `goto` went from 336 uses to 46. In 15 of them no other form has matched
  yet. The other 31 read as the original's own, such as retry loops and
  shared exits.
- Sized integers use the game's own names, `Uint8`, `Sint8`, `Uint16`,
  `Sint16`, `Uint32` and `Sint32`, as `MAIN.SYM` records them. `long` and
  plain `char` keep their names because they are distinct types.

About 1,000 casts and 174 `do`/`while` loops still need review.

## Compile the source

Use Linux or WSL with Bash, Python 3.10 or later, GNU `cpp`, `tar` and
`sha256sum`. Two inputs are not in this repository.

- **Psy-Q headers.** Put your licensed Psy-Q 4.6 (DTL-S2360) headers in
  `toolchain/psyq-4.6-sdk/INCLUDE/`.
- **The compiler.** The demo matches EGCS 1.1.1 (`egcs-2.91.60`), and the
  project uses the unmodified [decompals/old-gcc](https://github.com/decompals/old-gcc)
  build of it. No old-gcc release includes it yet. It comes from that
  project's build run, which needs a GitHub sign-in. Open [the run](https://github.com/decompals/old-gcc/actions/runs/38361860199),
  download the artifact `gcc-2.91.60-psx` and save it as
  `toolchain/gcc-2.91.60-psx.zip`.

The GitHub CLI can fetch the compiler instead. It leaves
`toolchain/gcc-2.91.60-psx.tar.gz`, which setup also accepts.

```bash
gh run download 38361860199 --repo decompals/old-gcc --name gcc-2.91.60-psx --dir toolchain
```

Then, from the repository root, run

```bash
bash setup_toolchain.sh
bash test_all_tu.sh
bash build.sh
```

Setup validates the headers, checks the archive's hash, unpacks the compiler
to `toolchain/gcc-2.91.60-psx/` and checks the hash of `cc1plus`. The test
compiles all 92 C++ files and discards the output. The build keeps the
listings in `output/assembly/`. Both checks can emit warnings. The compiler
runs through [the wrapper](toolchain/egcs-1.1.1-psx/cc1plus) that writes each
unit's data before its functions.

GitHub keeps the artifact until January 11, 2027. After that, the compiler
has to be built from old-gcc's `gcc-2.91.60-psx.Dockerfile` at commit
`cf70ec5`. Setup accepts only the hash of the CI build, so it may refuse a
local build.

### Without a GitHub sign-in

EGCS 1.1.2 (`egcs-2.91.66`) is in an [old-gcc release](https://github.com/decompals/old-gcc/releases/tag/0.13),
so setup can download it without an account. It compiles the same source,
which is enough to check that a change still compiles. It is not the demo's
compiler, and nothing in the report comes from it.

```bash
bash setup_toolchain.sh --egcs-1.1.2
bash test_all_tu.sh --egcs-1.1.2
bash build.sh --egcs-1.1.2
```

This mode needs `wget`. It writes the listings to
`output/assembly-egcs-1.1.2/`.

The public build stops at assembly. Reproducing the report or linking the
image also requires ASPSX and the libraries from Psy-Q 4.5, SLINK, target
data and research tools outside this repository. [MIPS.cpp](src/MIPS.cpp) and
[VLC_BIT.cpp](src/VLC_BIT.cpp) describe hand-written routines in C++.
The function count excludes those two files. The link uses separately
reconstructed assembly for the hand-written routines.

### Compare a raw link

If you have a linked raw image, check it against your own copy of the
executable with

```bash
python3 tools/compare_payload.py original/SLUS_900.86 output/rebuilt.bin --load-address 0x80010000
```

[The comparison](tools/compare_payload.py) checks the EXE header, then
compares the payload at fixed offsets. It skips the 2,048-byte header,
counts any missing or extra bytes as differences and reports the first
difference. It returns 0 for identical payloads, 1 for differences and 2
for invalid input. It does not move functions or adjust addresses. An image
without the payload's padding therefore reports the padding as missing.

### Write the executable

[The last step of the build](tools/psx_exe.py) turns a raw image and SLINK's
link map into a PS-X EXE. It takes the entry point from the map and adds the
header and the padding. With `--reference`, it compares the result with your
own copy of the executable, byte for byte.

```bash
python3 tools/psx_exe.py --image output/rebuilt.bin --map output/rebuilt.map --reference original/SLUS_900.86 --output output/SLUS_900.86
```

It returns 0 for an identical file and 1 for any difference.

## Details worth exploring

- The [results screen](src/FRONT.cpp#L1685) still has the Big Score
  Competition messages and a passcode line. The competition switch is off
  in the demo, so none of it is drawn.
- The [HUD](src/PANEL.cpp#L662) shows whole multipliers. The [score calculation](src/PANEL.cpp#L1100)
  adds half a step per trick after the fourteenth. A 15-trick chain worth
  1,500 base points shows `x15` and scores 21,750.
- [Career_Init](src/CAREER.cpp#L138) initializes 16 high-score tables from
  ten level records. The final six tables take their base scores from adjacent
  memory-card data. This behavior depends on the original memory layout.
- [PHYSICS.cpp](src/PHYSICS.cpp#L4920) stands on the line numbers of the
  original file. Its 71 calls to `Debug_RunAnim` and its siblings pass
  `__LINE__`, and the demo holds the original numbers. Blank runs stand where
  the original had lines that left no code.
- The demo's symbol for [Dust::get_terrain_parameters](src/DUST.h#L35)
  shows that its last two parameters, both pointers to a 32-bit integer, were
  declared with two different type names. The source keeps one `int *` there
  for that reason.

## Scope and rights

This unofficial research project is independent of Neversoft, Activision,
Sony and the other rights holders. The repository excludes game executables,
assets, original debug files, SDKs, compiler binaries, target disassembly,
generated objects and link products. Use only inputs you are authorized to
possess. Unlicensed original source, editor databases and development
projects are excluded as evidence.

There is no blanket open-source license. See [LICENSE_SCOPE.md](LICENSE_SCOPE.md).
