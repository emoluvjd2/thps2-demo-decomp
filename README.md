# THPS2 Demo Decompilation

I started this project to study the animation format used by games built on
the Big Guns engine. It grew into a decompilation of the PlayStation demo of
_Tony Hawk's Pro Skater 2_ (`SLUS_900.86`). The goal is to rebuild the original
executable byte for byte from readable source, and to use the demo's debug
symbols to help study the final game.

## How close is the rebuild?

**The rebuilt executable is identical to the demo's.** This repository now has
the whole build: with your own copies of the period tools, `build.sh` makes the
file and compares it with the original.

| Measurement | Matches | Percent |
| --- | ---: | ---: |
| Complete functions | 1,646 / 1,646 | 100% |
| Instruction words | 138,725 / 138,725 | 100% |
| Bytes of the linked image | 878,644 / 878,644 | 100% |
| Bytes of the executable file | 882,688 / 882,688 | 100% |

A function counts only if its length and every instruction word agree,
including the relocation fields. The functions are the ones that the demo's
symbols list, so the hand-written assembly is not in that count, but it is in
the bytes. [The progress report](build/report.json) has the count for each
function. The [GitHub workflow](.github/workflows/progress.yml) checks that the
report adds up and uploads it for [decomp.dev](https://decomp.dev).

The symbols also record the local variables and jump labels of each function.
1,640 of the 1,646 functions have exactly the original's, and 1,611 have them
in the same nesting and order.

Nothing is copied from the original file into the result. The original is only
needed for the comparison.

### What changed since December 27

- **The whole build is here.** Until now this repository stopped at the
  compiler's output. It now runs the assembler and the linker too.
- **The assembly is written source.** The developers wrote five units in
  assembly. [MIPS](src/MIPS.S), [VLC_BIT](src/VLC_BIT.S),
  [M3DASM](src/M3DASM.S), [M3DMATHS](src/M3DMATHS.S) and
  [ADDRESS](src/ADDRESS.S) now have commented source of their own. Before, the
  first two were described in C++ that was not used for the match, and the
  others were missing.
- **More of the developers' names.** Many names that I had made up are replaced
  with genuine ones. [Sources of evidence](docs/evidence.md) says where they
  come from.
- **The source was read again in full.** Many bare numbers have names, wrong
  comments are corrected, needless casts are gone, and `goto` went from 46 uses
  to 19.

## What is not settled

The bytes match, but these parts are not known to be as the developers had them:

- **The compiler is a community build.** It is EGCS 1.1.1 from
  [decompals/old-gcc](https://github.com/decompals/old-gcc) with that project's
  PlayStation patches. I have not found Sony's own build of this version. A
  [small wrapper](toolchain/egcs-1.1.1-psx/cc1plus) moves each unit's functions
  after its data, as Sony's compilers do. It changes no instruction.
- **Some code is a best guess.** In a few places the original compiler removed
  code and left a trace, such as an empty loop. The source fills these in, and
  the comment there says so. The same goes for functions that the linker left
  out of the demo.
- **Some statements look odd.** They are the plainest form found so far that
  gives the same bytes.

[Open points](docs/open_points.md) lists all of these places, and how many other
forms were tried there. It also lists the game's own mistakes, which the source
keeps.

The source has no `register`, `__attribute__` or `#pragma`, and no `extern` in
a `.cpp` file. The only inline assembly in C++ is in
[gte_extensions.h](src/gte_extensions.h), a few macros for the PlayStation's 3D
coprocessor in the style of Sony's own `INLINE_C.H`. Sized integers use the
game's own names, `Uint8` to `Sint32`. `python3 tools/hygiene_audit.py` counts
the keywords, the `extern` declarations and any inline assembly outside that
header.

## What you need to supply

You need Linux or WSL with Bash, Python 3.10 or later and GNU `cpp`. These files
can't be distributed here:

| What | Where it goes | Needed for |
| --- | --- | --- |
| Psy-Q 4.6 SDK headers (DTL-S2360) | `toolchain/psyq-4.6-sdk/INCLUDE/` | Compiling |
| EGCS 1.1.1, `gcc-2.91.60-psx` | `toolchain/gcc-2.91.60-psx.zip` | Compiling |
| Sony `ASPSX.EXE` 2.81, Psy-Q 4.5 | `toolchain/psyq-4.5/bin/` | The executable |
| Sony `DMPSX.EXE` 3.05, Psy-Q 4.4 | `toolchain/psyq-4.4/bin/` | The executable |
| SN `SLINK.EXE` Beta 3.0, Psy-Q 4.4 | `toolchain/slink-3.0b/` | The executable |
| Thirteen Psy-Q 4.5 libraries, `LIB*.LIB` | `toolchain/psyq-4.5/lib/` | The executable |
| `wibo`, which runs the Windows programs | `toolchain/wibo` | The executable |
| `SLUS_900.86` | `original/` | The comparison |
| `MAIN.SYM` | `original/` | Comparing the variables |

Setup checks the tools by their hashes. [Toolchain setup](docs/toolchain_setup.md)
says more about each file.

**The compiler.** No old-gcc release includes this version yet. It comes from
that project's build run, which needs a GitHub sign-in. Open
[the run](https://github.com/decompals/old-gcc/actions/runs/38361860199),
download the artifact `gcc-2.91.60-psx` and save it as
`toolchain/gcc-2.91.60-psx.zip`. The GitHub CLI can fetch it too. It leaves
`toolchain/gcc-2.91.60-psx.tar.gz`, which setup also accepts.

```bash
gh run download 38361860199 --repo decompals/old-gcc --name gcc-2.91.60-psx --dir toolchain
```

GitHub keeps the artifact until January 11, 2027. After that, the compiler has
to be built from old-gcc's `gcc-2.91.60-psx.Dockerfile` at commit `cf70ec5`.
Setup accepts only the hash of the build above, so it may refuse a local one.

## Building

```bash
bash setup_toolchain.sh   # once: prepare the headers, unpack the compiler, check the tools
bash build.sh             # build the executable and compare it with the original
```

The result is `output/native/SLUS_900.86`. The build ends with an error if a
single byte differs. Without the original it writes the same file, says that
nothing was compared, and ends with an error too.

Each unit goes through these steps:

1. GNU `cpp` with the definitions of SN's compiler driver
2. EGCS 1.1.1 `cc1plus`, run by the wrapper
3. ASPSX, after [a script](tools/prepare_for_aspsx.py) has written the line ends for DOS
4. DMPSX, which fills in the commands for the 3D coprocessor

SLINK then links the objects, in [the order of the original](tools/link_order.txt),
with Sony's libraries. It is told to keep one assembly routine that only its
own unit uses, because it would leave that out. [The last step](tools/psx_exe.py)
puts the header in front and pads the file. The units in assembly skip steps 2
and 4.

To compare the variables with the symbols, put all of the tools above in place
and run

```bash
python3 tools/compare_locals.py            # every unit
python3 tools/compare_locals.py --blocks VIDEO
```

### Only compiling

Without the programs of Sony and SN you can still check that the source
compiles. This needs the headers and the compiler.

```bash
bash test_all_tu.sh
```

It compiles all 90 C++ units and discards the output; `--listings` keeps it in
`output/assembly/`. The compiler can print warnings.

There is a way without a GitHub sign-in as well. EGCS 1.1.2 is in an
[old-gcc release](https://github.com/decompals/old-gcc/releases/tag/0.13), and
setup downloads it with `wget`. It compiles the same source, but it is not the
demo's compiler, and `build.sh` does not use it.

```bash
bash setup_toolchain.sh --egcs-1.1.2
bash test_all_tu.sh --egcs-1.1.2
```

## Details worth exploring

- The [results screen](src/FRONT.cpp#L1640) still has the Big Score
  Competition's messages and a passcode line. The switch is off in the demo, so
  none of it is drawn.
- The [HUD](src/PANEL.cpp#L741) counts one multiplier for each trick, but the
  [score](src/PANEL.cpp#L1080) adds only half of one after the fourteenth. A
  15-trick chain worth 1,500 points shows `x15` and scores 21,750. The HUD can
  show halves, but it never gets one.
- [Career_Init](src/CAREER.cpp#L122) fills 16 high-score tables from ten level
  records. The last six take their scores from whatever follows the list in
  memory.
- [PHYSICS.cpp](src/PHYSICS.cpp) stands on the line numbers of the original
  file. It passes `__LINE__` to functions such as `Debug_RunAnim` and
  `StateTransition` in 110 places, and the demo holds the original numbers. A
  third of its lines are blank, where the original had lines that left no code.
- [MIPS.S](src/MIPS.S#L18) has a list of file sizes under the names `common`,
  `skate_t`, `skschl_t` and `skvans_t`. The game takes note of its address, and
  nothing reads it.
- The symbols show that the last two parameters of
  [Dust::get_terrain_parameters](src/DUST.h#L36), both pointers to a 32-bit
  number, had two different type names. The source keeps one `int *` there for
  that reason.

## Scope and rights

This unofficial research project is independent of Neversoft, Activision, Sony
and the other rights holders. The repository has no game executables, assets,
original debug files, SDKs, compiler binaries, disassembly listings, objects or
link products. Use only inputs you are authorized to possess.

The source is reconstructed from the demo, its symbols, Sony's headers and
libraries, and experiments with the tools. For functions that the demo leaves
out, other released versions of the game were used too. Some names come from
developer files that were left in a PC beta. No code and no comments were taken
from them. [Sources of evidence](docs/evidence.md) has the details.

There is no blanket open-source license. See [LICENSE_SCOPE.md](LICENSE_SCOPE.md).
