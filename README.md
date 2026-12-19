# THPS2 Demo Decompilation

I started this project to study the animation format used by games built on
the Big Guns engine. It grew into a decompilation of the PlayStation THPS2
demo (`SLUS_900.86`). The goal is to rebuild the original executable byte for
byte from readable source and use the demo's debug symbols to help study
the final game.

## How close is the rebuild?

**The rebuilt image cannot replace the demo executable.** A function can
match when measured at its original address and still land in a different
place in the linked game.

| Measurement with stock Psy-Q 4.5 | Matches | Percent |
| --- | ---: | ---: |
| Complete functions at original addresses | 1,625 / 1,646 | 98.72% |
| Instruction words at original addresses | 135,914 / 138,725 | 97.97% |
| Payload bytes at the same offsets in a diagnostic link | 238,945 / 880,640 | 27.13% |

The function comparison resolves references using the demo's symbol
addresses. A function counts only if its length and every instruction word
agree, including the relocation fields. [The progress report](build/report.json)
counts partial matches by whole instruction words. The [GitHub workflow](.github/workflows/progress.yml)
validates the report and uploads it for [decomp.dev](https://decomp.dev).

The normal build in the research environment stopped before linking because
16 of 262 section checks failed. A separate diagnostic link of the same
objects produced 877,716 bytes, 2,924 fewer than the demo payload. The first
difference was at `0x8001007C`. For example, `Front_Display` starts at
`0x80027E4C` in that link, 256 bytes after its original address. Even
identical code moved by that amount will compare against the wrong bytes.

### What changed

Earlier work reached 1,644 functions under different source and compiler
conditions. This update removes register pins, section attributes, assembly
aliases, artificial stack arrays and unreachable code used to influence the
compiler. The remaining inline assembly in [gte_extensions.h](src/gte_extensions.h)
accesses the PlayStation geometry coprocessor. Compiler symbols still identify
functions in the report. Casts and some recovered types still need review.

The public build passes [one set of flags](tools/tu_compiler_flags.sh) to
every C++ file and saves the compiler's own output. It does not edit assembly
or insert original instructions. The report uses the stock Psy-Q compiler,
which emits data before functions. The Linux compiler produced the same
function bodies in this check, with different placement of data.

That placement matters to the assembler. In a separate EGCS 1.1.1 experiment
on this source, moving whole functions after the data changed the assembled
code in 55 of 90 C++ objects. With the compiler's original order, 1,224
functions matched. With data first, 1,631 matched and the diagnostic link
matched 68.40% of payload bytes. ASPSX can use shorter `$gp`-relative
addresses when it has already seen a small object's definition. Neither
experiment supplies the published report.

## Compile the source

Use Linux or WSL with Bash, Python 3.10 or later, GNU `cpp`, `wget`, `tar`
and `sha256sum`. Put your licensed Psy-Q 4.6 (DTL-S2360) headers in
`toolchain/psyq-4.6-sdk/INCLUDE/`. From the repository root, run

```bash
bash setup_toolchain.sh
bash test_all_tu.sh
bash build.sh
```

Setup validates the headers and downloads the [Linux EGCS 1.1.2 PSX build](https://github.com/decompals/old-gcc/releases/tag/0.13)
if absent. It verifies the archive and compiler hashes. The test compiles
all 92 C++ files and discards the output. The build keeps the listings in
`output/assembly/`. Both checks can emit warnings.

To use the same compiler as the report, supply your licensed Psy-Q 4.5
`CC1PLPSX.EXE` at `toolchain/psyq-4.5/bin/CC1PLPSX.EXE` and the executable
[Wibo 0.6.16](https://github.com/decompals/wibo/releases/tag/0.6.16) at
`toolchain/wibo`. This mode checks both hashes and writes listings to
`output/assembly-psyq/`.

```bash
bash setup_toolchain.sh --psyq
bash build.sh --psyq
```

The public build stops at assembly. Reproducing the report or linking the
image also requires ASPSX, PSYLINK, libraries, target data and research
tools outside this repository. [MIPS.cpp](src/MIPS.cpp) and
[VLC_BIT.cpp](src/VLC_BIT.cpp) describe hand-written routines in C++.
The function count excludes those two files. The diagnostic link uses
separately reconstructed assembly for the hand-written routines.

### Compare a raw link

If you have an address-ordered PSYLINK image, check it against your own
copy of the executable with

```bash
python3 tools/compare_payload.py original/SLUS_900.86 output/rebuilt.bin --load-address 0x80010000
```

[The comparison](tools/compare_payload.py) checks the EXE header, then
compares the payload at fixed offsets. It skips the 2,048-byte header,
counts any missing or extra bytes as differences and reports the first
difference. It returns 0 for identical payloads, 1 for differences and 2
for invalid input. It does not move functions or adjust addresses.

## Details worth exploring

- The [results screen](src/FRONT.cpp#L1828) still has a passcode format
  and font name. The demo never draws the passcode there.
- The [HUD](src/PANEL.cpp#L729) shows whole multipliers. The [score calculation](src/PANEL.cpp#L1226)
  adds half a step per trick after the fourteenth. A 15-trick chain worth
  1,500 base points shows `x15` and scores 21,750.
- [Career_Init](src/CAREER.cpp#L146) initializes 16 high-score tables from
  ten level records. The final six tables take their base scores from adjacent
  memory-card data. This behavior depends on the original memory layout.

## Scope and rights

This unofficial research project is independent of Neversoft, Activision,
Sony and the other rights holders. The repository excludes game executables,
assets, original debug files, SDKs, compiler binaries, target disassembly,
generated objects and link products. Use only inputs you are authorized to
possess. Unlicensed original source, editor databases and development
projects are excluded as evidence.

There is no blanket open-source license. See [LICENSE_SCOPE.md](LICENSE_SCOPE.md).
