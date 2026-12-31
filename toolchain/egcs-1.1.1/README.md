# The C++ compiler

`cc1plus` of EGCS 1.1.1, built from the official source with four patches. Sony's
own build of this version has not been found, so this is a recreation.

```bash
sudo apt-get install make bzip2 patch bison flex gcc-multilib
bash toolchain/egcs-1.1.1/build.sh egcs-1.1.1.tar.bz2
```

The source is in <https://gcc.gnu.org/pub/gcc/old-releases/egcs/>. The build takes
a few minutes and puts `cc1plus` into this folder. Git ignores it.

| Patch | From | What it does |
| --- | --- | --- |
| `1-psx.patch` | [decompals/old-gcc](https://github.com/decompals/old-gcc) | adds the PlayStation as a target |
| `2-mips.patch` | the same | allows named sections |
| `3-obstack.patch` | the same | lets a modern compiler read one line |
| `4-data-first.patch` | this repository | writes data before functions |

The first three and the build options are those of old-gcc at commit
`cf70ec58bce58128732062bc9930045c82904cbb`. The patches change GCC, so they are
under its license, the GNU General Public License, version 2 or later.

## Data before functions

The PlayStation's assembler reads a file once. It can only use the short form of
an access to a small variable when it has already seen the variable. Sony's
compilers therefore write the variables of a file first and its functions last.

GCC has this built in and calls it file switching: functions go to a temporary
file that is added at the end. The official source turns it on for the assembler
of MIPS, which reads a file once too, and off for GNU's. The PlayStation target
says it uses GNU's, because the compiler then splits addresses in two, as the game
needs. Patch 4 turns file switching on there as well. It changes two lines and has
no effect on the instructions.

The evidence that Sony did the same: with these two lines, EGCS 1.1.2 writes the
same as Sony's own EGCS 1.1.2 from Psy-Q 4.5. That was compared for all C++ files
of the demo and the final game. Only the numbers in `.file` lines differ, which
name the source file and are no code.

## The check

The finished file differs with the computer it was built on, so no hash can
identify it. `check.sh` compares its version and its output for a small file,
`check.ii`, with `check.s`. The comparison of the finished game with the original
is the real test.
