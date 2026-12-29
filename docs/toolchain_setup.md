# Toolchain setup

Put the files below in their places, then run this from the repository root:

```bash
bash setup_toolchain.sh
```

It checks the headers, unpacks and checks the compiler, and then checks the
other programs. It names the first file that is missing or not the expected one.
Without Sony's and SN's programs you can still compile the source with
`bash test_all_tu.sh`. Copy the files. A symbolic link is refused.

It installs nothing. It downloads only the fallback compiler, and only with
`--egcs-1.1.2`.

## The programs

[verify_toolchain.py](../toolchain/verify_toolchain.py) has the SHA-256 hash of
every program and library here, except for the host's `cpp`. Sony's and SN's
files are proprietary. Use your own copies.

| Step | Program | Place |
| --- | --- | --- |
| Preprocess | the host's GNU `cpp`, in place of SN's `CPPPSX.EXE` | `/usr/bin/cpp` |
| Compile | EGCS 1.1.1 `cc1plus`, run by the wrapper `egcs-1.1.1-psx/cc1plus` | `toolchain/gcc-2.91.60-psx/` |
| Assemble | Sony `ASPSX.EXE` 2.81, Psy-Q 4.5 | `toolchain/psyq-4.5/bin/` |
| Fill in the coprocessor's commands | Sony `DMPSX.EXE` 3.05, Psy-Q 4.4 | `toolchain/psyq-4.4/bin/` |
| Link | SN `SLINK.EXE` Beta 3.0, in `pssn/Slink/slink3b.zip` on the Psy-Q 4.4 disc | `toolchain/slink-3.0b/` |
| Link | `LIBAPI`, `LIBC`, `LIBCARD`, `LIBCD`, `LIBDS`, `LIBETC`, `LIBGPU`, `LIBGTE`, `LIBPAD`, `LIBPRESS`, `LIBSN`, `LIBSND` and `LIBSPU`, each with `.LIB`, Psy-Q 4.5 | `toolchain/psyq-4.5/lib/` |
| Run the Windows programs | `wibo` | `toolchain/wibo` |

**The compiler** is an unmodified build by
[decompals/old-gcc](https://github.com/decompals/old-gcc), from the official
source with that project's PlayStation patches. The [README](../README.md) says
where to download it. Setup accepts `toolchain/gcc-2.91.60-psx.zip` or
`toolchain/gcc-2.91.60-psx.tar.gz` and unpacks it.

The wrapper runs the compiler and writes each unit's data before its functions,
as Sony's compiler does. ASPSX uses the shorter address through `$gp` only for a
small object that it has already seen defined, so the order matters.

**The linker** reads its target, and the library routines that it must keep,
from [sn.ini](../toolchain/sn.ini).

**`wibo`** is a small program that runs Windows command-line tools on Linux. I
didn't record which release this one is, and setup accepts only this one by its
hash.

## The headers

Copy the `INCLUDE` folder of the Psy-Q 4.6 SDK (DTL-S2360) to
`toolchain/psyq-4.6-sdk/INCLUDE/`. Every file in it has to be the original:
[the list of hashes](../tools/psyq_4_6_headers.sha256) names all of them, and a
file that is missing, changed or added is an error.

Setup then makes a folder of links, `toolchain/psyq-4.6-sdk/.casefold-include/`,
because Linux tells `SYS/TYPES.H` and `sys/types.h` apart. If you move the SDK,
make the links again:

```bash
python3 tools/psyq_sdk_headers.py --prepare
```

SN's `CPPPSX.EXE` doesn't run under `wibo`, so the host's `cpp` takes its place.
It gets the definitions of SN's `CCPSX.EXE` 3.06 and none of its own.
`python3 tools/canonical_compiler.py --preprocessor UNIT.cpp` prints the command.

## The original files

The build reads the first one only to compare its result with it. The second is
only for `tools/compare_locals.py`. Setup does not check them, but these are the
hashes of the ones used here:

| File in `original/` | What it is | SHA-256 |
| --- | --- | --- |
| `SLUS_900.86` | The demo's executable, 882,688 bytes | `a48cdeeda479e6841f9137492a80cbda4675d24f0d65361e0971edaf47a1034f` |
| `MAIN.SYM` | The debug symbols of the same build | `6c56f8e5e839f2d1a8ef96345be9bc726d16ee60f6dc0bebc90abb202d14f2e9` |

If `MAIN.SYM` is somewhere else, the variable `THPS2_SYM` can name it.
