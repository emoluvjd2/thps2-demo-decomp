# Tony Hawk's Pro Skater 2 for the PlayStation

This is the source code of *Tony Hawk's Pro Skater 2*, reconstructed from the game itself. It is C++ that you can read, change and build, and it builds into **the same program files that are on the discs**, byte for byte, apart from some [line numbers](#compare-it-with-the-original-optional) that the game doesn't use.

| Version | Source | Build it with | State |
| --- | --- | --- | --- |
| Competition Demo, spring 2000 (`SLUS_900.86`) | [src/thps2-comp-demo](src/thps2-comp-demo/) | `make thps2-comp-demo` | Identical, apart from line numbers |
| Competition Demo, European disc (`SLED_030.48`) | [src/thps2-comp-demo-europe](src/thps2-comp-demo-europe/) | `make thps2-comp-demo-europe` | Identical, apart from line numbers |
| Competition Demo, Australian disc (`SLED_028.79`) | [src/thps2-comp-demo-australia](src/thps2-comp-demo-australia/) | `make thps2-comp-demo-australia` | Identical, apart from line numbers |
| E3 demo, May 2000 (`PSX.EXE`) | [src/thps2-e3-demo](src/thps2-e3-demo/) | `make thps2-e3-demo` | Identical, apart from line numbers, with its 3 code modules |
| Prototype of July 10, 2000 (`PSX.EXE`) | [src/thps2-july-prototype](src/thps2-july-prototype/) | `make thps2-july-prototype` | Identical, apart from line numbers, with its 14 code modules |
| Final US release, September 2000 (`SLUS_010.66`) | [src/thps2-final](src/thps2-final/) | `make thps2-final` | Identical, apart from line numbers, with all 15 code modules |

Each folder is one version, complete in itself. They share no source files, so you can compare them to see how the game changed in its last months.

The game's graphics, sound and levels are not here. You need your own copy of the game for those.

## File formats

These pages describe the game's files and the code that reads them. In them, "the demo" is the Competition Demo:

- [Archives and code modules](docs/archives.md): `CD.WAD`, `CD.HED`, `.pre`, `.bin` with `.rel`
- [Models and textures](docs/models.md): `.psx`
- [Animations](docs/animations.md)
- [Levels](docs/levels.md): `.trg`, collision and rails
- [Parks](docs/parks.md) made in the editor
- [Images, fonts, sound and movies](docs/images-and-sound.md)
- [Tricks, replays and saved games](docs/game-data.md)

## Build it

You need Linux on an Intel or AMD computer, or WSL on Windows.

**1. Install the packages.** On Ubuntu and Debian:

```bash
sudo apt-get install make cpp bzip2 patch bison flex gcc-multilib
```

**2. Get the tools of the time.** Sony's and SN's tools are not free software, so they are not here and there is no link to them. Copies of the developer discs are kept by preservation and homebrew communities.

| What | Where it is from | What it is for |
| --- | --- | --- |
| Psy-Q 4.6: headers and `ASPSX.EXE` | Sony's developer disc DTL-S2360 | Compiling and assembling |
| Psy-Q 4.5: the `.LIB` files | Sony's developer disc | Linking |
| `DMPSX.EXE` 3.05 | The disc of Psy-Q 4.4 | Commands for the 3D coprocessor |
| `SLINK.EXE` Beta 3.01 and 4.00d | SN Systems | Linking |
| `egcs-1.1.1.tar.bz2` | [gcc.gnu.org](https://gcc.gnu.org/pub/gcc/old-releases/egcs/) | The C++ compiler, which the setup builds |
| `wibo` | [decompals/wibo](https://github.com/decompals/wibo/releases) | Runs the Windows programs in this list on Linux |

The setup takes the versions that were tested, which [files.sha256](toolchain/files.sha256) lists. The libraries can't be of any other version: their code is part of the game, and the game has that of 4.5. `wibo` was tested with release 0.6, and building the compiler with GCC 13 on Ubuntu 24.04.

**3. Run the setup** with the folders you have these in:

```bash
bash toolchain/setup.sh ~/psyq ~/Downloads
```

It searches the folders for the right files, whatever their arrangement, copies them to `toolchain/sdk`, builds the compiler and says what is still missing. Unpack `.zip` and `.iso` files first. [files.sha256](toolchain/files.sha256) lists every file it looks for.

**4. Build:**

```bash
make -j8 all
```

The result is in `build/`. The compiler prints many warnings, and they are normal. The build has worked when its last lines say how many files it built.

| Command | What it does |
| --- | --- |
| `make` | Lists the games |
| `make -j8 thps2-final` | Builds one game |
| `make thps2-final-diff` | Names the functions that differ from the original, after you have changed something. It needs the original, see below. |
| `make thps2-final-clean` | Removes what the build made |

### Compare it with the original (optional)

The build doesn't need the original game. If you have it, put its files here, and `make` compares them with the result:

- `original/thps2-comp-demo/SLUS_900.86`
- `original/thps2-comp-demo-europe/SLED_030.48`
- `original/thps2-comp-demo-australia/SLED_028.79`
- `original/thps2-e3-demo/PSX.EXE`
- `original/thps2-july-prototype/PSX.EXE`
- `original/thps2-final/SLUS_010.66`
- `original/thps2-e3-demo/modules/`, `original/thps2-july-prototype/modules/` and `original/thps2-final/modules/`, with the code modules. This takes those of the final game out of the disc's archive. For the others, write `thps2-e3-demo` or `thps2-july-prototype` instead of `thps2-final`:

```bash
bash tools/unpack_wad.sh /path/to/disc original/thps2-final/modules \
    $(sed -n 's/^\([a-z]*\): .*/\1.bin \1.rel/p' src/thps2-final/modules.txt)
```

The line numbers are the only difference. Some functions are passed the number of the line that calls them, for debugging, and do nothing with it. The original has the numbers of Neversoft's own files: 102 in the Competition Demo on each of its three discs, 103 in the E3 demo, 197 in the July prototype and 202 in the final game. `make` counts them and accepts them, and anything else that differs is an error.

### Formatting

The code is formatted with clang-format and the settings in [.clang-format](.clang-format), with lines of up to 180 characters.

## How it was made

The code was written from the machine code of the six versions, function by function, until each one compiled to the same bytes.

**The names** of functions, variables and types come from the Competition Demo, which was released with its debug symbols. Code that isn't in it has names from other releases of the game where those have them, and our own where they don't.

### What is not certain

Identical bytes don't prove identical source. These points are open:

- **The compiler** is EGCS 1.1.1, built from the official source with four small patches. Sony's own build of it has not been found. [Its page](toolchain/egcs-1.1.1/README.md) says how it was checked.
- **The E3 demo, the July prototype and the final game take two versions of the linker**, one for the code and one for the address tables of the modules. The developers probably had a version between them.
- **Some code is a best guess.** The compiler removed parts that do nothing but leave a trace. The source fills them in, and the comment there says so.

## Legal

This is an unofficial project, made to preserve and study the game. It is not affiliated with its developers, publishers or rights holders. See [license scope and third-party notices](LICENSE_SCOPE.md).
