# Tony Hawk's Pro Skater 2 for the PlayStation

This is the source code of *Tony Hawk's Pro Skater 2*, reconstructed from the game itself. It is C++ that you can read, change and build, and it builds into **exactly the same program files that are on the discs**, byte for byte.

| Version | Source | Build it with | State |
| --- | --- | --- | --- |
| Competition Demo, spring 2000 (`SLUS_900.86`) | [src/thps2-comp-demo](src/thps2-comp-demo/) | `make thps2-comp-demo` | Identical |
| Final US release, September 2000 (`SLUS_010.66`) | [src/thps2-final](src/thps2-final/) | `make thps2-final` | Identical, with all 15 code modules |

Each folder is one version, complete in itself. They share no source files, so you can compare them to see how the game changed in its last months.

The game's graphics, sound and levels are not here. You need your own copy of the game for those.

## Where to start reading

You don't have to build anything to read the code.

| To see | Open |
| --- | --- |
| How the skater moves | [PHYSICS.cpp](src/thps2-final/PHYSICS.cpp) |
| How tricks and their points are stored | [TRICKDATABASE.cpp](src/thps2-final/TRICKDATABASE.cpp) |
| How a level's objects get their scripts | [TRIG.cpp](src/thps2-final/TRIG.cpp), [BADDY.cpp](src/thps2-final/BADDY.cpp) |
| How the park editor works | [LEVELEDITOR.cpp](src/thps2-final/LEVELEDITOR.cpp) |
| How a frame is drawn | [M3D.cpp](src/thps2-final/M3D.cpp), [M3DASM.S](src/thps2-final/M3DASM.S) |

`PHYSICS.cpp` and four other files have long stretches of blank lines. The game passes the line numbers of some statements to its debugging code, so those statements have to stay on the lines they had in the original.

## File formats

These pages describe the game's files and the code that reads them:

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
- `original/thps2-final/SLUS_010.66`
- `original/thps2-final/modules/`, with the code modules. This takes them out of the disc's archive:

```bash
bash tools/unpack_wad.sh /path/to/disc original/thps2-final/modules \
    $(sed -n 's/^\([a-z]*\): .*/\1.bin \1.rel/p' src/thps2-final/modules.txt)
```

### Formatting

The code is formatted with clang-format and the settings in [.clang-format](.clang-format), with lines of up to 180 characters.

## How it was made

The code was written from the machine code of the two games, function by function, until each one compiled to the same bytes.

**The names** of functions, variables and types come from the demo, which was released with its debug symbols. Code that exists only in the final game has names from other releases of the game where those have them, and our own where they don't.

**The developers' source is not used here.** The disc of a PC beta from June 2000 has some of their source files on it. One pass read those files and collected only names. A separate one, without access to them, put the names in place of our invented ones. Parts of three of the files had been read early in the project. What came from that was taken out and written again from the machine code. Later the whole overlap was checked. Where our code still resembles those files, the machine code and the symbols leave no other natural way to write it.

**No tricks force a match.** There are no compiler directives for single functions and no step that rewrites the output of the tools. The only inline assembly is a set of commands for the 3D coprocessor, in the style of Sony's own header, because C++ has no other way to give them. `M3DASM.S`, `M3DMATHS.S`, `MIPS.S` and `VLC_BIT.S` are in assembly because the developers or Sony wrote them in assembly too. `GAMETEXT.S` has the game's messages, and `ADDRESS.S` two addresses.

### What is not certain

Identical bytes don't prove identical source. These points are open:

- **The compiler** is EGCS 1.1.1, built from the official source with four small patches. Sony's own build of it has not been found. [Its page](toolchain/egcs-1.1.1/README.md) says how it was checked.
- **The final game takes two versions of the linker**, one for the code and one for the address tables of the modules. The developers probably had a version between them.
- **Some code is a best guess.** The compiler removed parts that do nothing but leave a trace. The source fills them in, and the comment there says so.

## Legal

This is an unofficial project, made to preserve and study the game. It is not affiliated with its developers, publishers or rights holders. See [license scope and third-party notices](LICENSE_SCOPE.md).
