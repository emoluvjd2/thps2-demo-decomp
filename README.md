# THPS2 Demo Decompilation

This project was started in order to study the animation format of the Big Guns engine games and evolved into a full decomplication. PlayStation demo's animation format. It's still a work in progress,
but most functions are matched and I have made an effort to clean up a lot of the slop that AI tooling left behind in the process. This does not yet create a byte-identical binary to the original game,
with a couple functions still being a few instructions different than the original, and the overall layout needs work via the linker. The below readme was AI generated and slightly out of date, as the
match is now up to 1,644 of 1,646 functions.

---

Source-only work-in-progress reconstruction of the PlayStation THPS2 demo.

This minimal public snapshot contains the recovered C/C++ under `src/` and the scripts needed to compile-check every translation unit. It is an unofficial research project and is not affiliated with
or endorsed by Neversoft, Activision, Sony, or any other rights holder.

## Status

**1,635 of 1,646 functions reproduce the original object code exactly (99.33%).** "Exactly" means every instruction agrees, relocations included — not merely equivalent behavior.

## Not included

This repository intentionally excludes:

- the original executable, game assets, `MAIN.SYM`, and `MAIN_STRUCTS.h`;
- Psy-Q SDK files, ASPSX, PSYLINK, and other Sony software;
- downloaded compiler or assembler binaries;
- target disassembly, generated objects, link products, and matcher caches;
- recovered or leaked original source and development-project files; and
- local development files and machine-specific paths.

Use only external inputs that you are legally authorized to possess.

## Compile check

The supported environment is Linux or WSL with Bash, Python 3, GNU `cpp`,
`wget`, and `tar`. Supply your licensed Psy-Q 4.6 (DTL-S2360) SDK headers at:

```text
toolchain/psyq-4.6-sdk/INCLUDE/
```

Then run:

```bash
bash setup_toolchain.sh
bash test_all_tu.sh
```

`setup_toolchain.sh` validates the user-supplied SDK headers and downloads the
separately distributed GCC compiler. It does not download Sony software or
game files.

`test_all_tu.sh` compiles every recovered translation unit as a
source-integrity check. It does not link a game executable or perform binary
matching; those workflows require proprietary and target-derived inputs that
are deliberately outside this repository.

`build.sh` is included for reference only. It drives the full assemble, link
and match pipeline and depends on tooling and target data this snapshot
excludes, so it will not run here.

### Compiler verification

The compile check uses stock egcs 1.1.2. Both `setup_toolchain.sh` and
`test_all_tu.sh` run `toolchain/verify_egcs_1_1_2.py` to compare the SHA-256
hashes of `cc1` and `cc1plus` with the expected values. A mismatch stops
the check. Only results from unmodified compilers count toward progress.

## Evidence and rights

The reconstruction is based on permitted binary/debug evidence and
reproducible compiler experiments. Unlicensed original source, editor/tag
databases, and development-project files are not accepted as evidence.

This repository has no blanket open-source license. See
[`LICENSE_SCOPE.md`](LICENSE_SCOPE.md) for the copyright and third-party-rights
scope.
