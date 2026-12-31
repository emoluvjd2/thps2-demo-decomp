# Archives and code modules

Almost every file of the game is in one large file, `CD.WAD`, and `CD.HED` is its directory. Some of the files in it are archives themselves (`.pre`), and the final game also keeps parts of its program there (`.bin` with `.rel`).

The movies (`*.STR`) and the streamed sound (`COMPILED.XA`) are separate files on the disc and are not covered here.

All numbers are little-endian. Sizes are in bytes. A sector is 2,048 bytes (`SECTORSIZE`).

| File | Demo | Final game |
|---|---|---|
| `CD.HED` | names, 214 entries | checksums of names, 1,531 entries |
| `CD.WAD` | 6,418,432 bytes | 50,405,376 bytes |
| `*.pre` | `player.pre` | 14 archives |
| `*.bin` with `*.rel` | none | 15 code modules |
| `*.zlb` | none | `title_h.zlb`, not used |

## CD.WAD

`CD.WAD` has no header. It is the contents of the files, one after another, in the order of the directory.

- Each file starts on a sector boundary. The rest of its last sector is zero.
- The files follow each other without a gap. The one exception is an empty file, which takes up one sector (two entries of the final game).
- Nothing in `CD.WAD` is compressed by the archive. A file is stored as it is.

## CD.HED in the final game

A list of 12-byte entries (`SHedEntry`), ended by a checksum of 0. The last entry is only that one word, so the file is 1,531 x 12 + 4 bytes long.

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 4 | `Checksum` | Checksum of the file's name. 0 ends the list. |
| 4 | 4 | `Offset` | Start of the file in `CD.WAD`, in bytes. Always a multiple of 2,048. |
| 8 | 4 | `Size` | Exact size of the file in bytes. |

The entries are not sorted by checksum. The names themselves are not stored, so a reader needs a list of names to compare with. The names in the game's code and in the `.pre` archives are a start.

### Checksum of a name

The checksum covers the name with its extension and without the zero at its end. Letters from `A` to `Z` are made lower case first. The start value is `NameChecksumStart` (0xFFFFFFFF) and the constant is `NameChecksumPolynomial` (0xEDB88320). It is not the common CRC-32, because the sum is rotated to the left:

```c
sum = 0xFFFFFFFF;
for each character c of the name, in lower case:
    c = (c ^ sum) & 0xFF;
    repeat 8 times:
        sum = (sum << 1) | (sum >> 31);
        if (c & 1) sum ^= 0xEDB88320;
        c >>= 1;
```

| Name | Checksum |
|---|---|
| `tricks.bin` | 0x9D9973E7 |
| `mainf.fnt` | 0xD8BA7FEE |

## CD.HED in the demo

The demo stores the names. The entries have different lengths:

| Size | Meaning |
|---|---|
| name length + 1 | Name of the file, ended by a zero byte. |
| 0 to 3 | Zero bytes up to the next multiple of 4, counted from the start of `CD.HED`. |
| 4 | Start of the file in `CD.WAD`, in bytes. Always a multiple of 2,048. |
| 4 | Exact size of the file in bytes. |

A byte 0xFF in the place of the first letter of a name ends the list. All names on the disc are in lower case and have at most 12 characters (eight, a period and three). The names are not sorted.

## PRE archives

A `.pre` file holds several small files, so that a screen can get all of them with one read. The layout is the same in both versions. There is no compression.

| Offset | Size | Meaning |
|---|---|---|
| 0 | 4 | Number of files (`num_files`) |
| 4 | | The files, one after another |

Each file:

| Size | Meaning |
|---|---|
| name length + 1 | Name, ended by a zero byte. |
| 0 to 3 | Zero bytes up to the next multiple of 4. |
| 4 | Size of the data in bytes, without the padding. |
| size | The data. |
| 0 to 3 | Zero bytes up to the next multiple of 4. |

The archive ends after the padding of the last file. There are no offsets, so a reader has to walk from file to file. All names on the disc are in lower case and have at most 12 characters.

In the final game, each file in an archive is also in `CD.WAD` under the same name, with the same contents. In the demo that is true for 13 of the 25 files in `player.pre`. The other 12 are only in the archive.

## Code modules of the final game

The final game keeps the code of its menus and of the park editor out of the executable and loads each part when it is needed. A module is a pair of files with the same name.

`NAME.bin` is plain MIPS code with its data, linked as if it started at address 0. Its variables are in the file too. It has no header. The first instruction is the start of a function that takes a `reloc_mod *`. Addresses in the main program, of functions and of variables, are already final, because the module was linked against the executable. A module therefore fits only the executable it was made for.

`NAME.rel` lists the words in the code that hold an address inside the module. It is a list of 4-byte words, ended by 0xFFFFFFFF. An entry is one word, or two for the kind `RELOC_HIGH`:

| Bits of an entry | Meaning |
|---|---|
| 0 to 1 | Kind of change (`ERelocType`) |
| 2 to 31 | Offset of the word in `NAME.bin`. Clear the two low bits to get it in bytes. |

`base` is the address the code was loaded to:

| Kind | Name | What is changed |
|---|---|---|
| 0 | `RELOC_WORD` | A whole address, as in a table of pointers. `base` is added to the word. |
| 1 | `RELOC_HIGH` | The upper half of an address, in the low 16 bits of an instruction (`lui`). The next word of the table is the whole address, counted from the start of the module. The new half is (address + `base` + 0x8000) >> 16. |
| 2 | `RELOC_LOW` | The lower half of an address, in the low 16 bits of an instruction (`addiu`, or a load such as `lb`). The low 16 bits of `base` are added, without a carry into the upper half. |
| 3 | `RELOC_JUMP` | The target of a `j` or `jal`, in the low 26 bits. It counts words, so `base` / 4 is added. |

The 0x8000 is needed because the processor takes the lower half as a signed number.

In the files on the disc the entries are in ascending order of offset, no word is listed twice, and no address points past the end of `NAME.bin`.

The modules:

| Module | Source | Module | Source |
|---|---|---|---|
| `carsel` | [`CARSEL.cpp`](../src/thps2-final/CARSEL.cpp) | `levelsel` | [`LEVELSELECT2.cpp`](../src/thps2-final/LEVELSELECT2.cpp) |
| `credits` | [`CREDITS.cpp`](../src/thps2-final/CREDITS.cpp) | `mainmenu` | [`MAINMENU.cpp`](../src/thps2-final/MAINMENU.cpp) |
| `creedit` | [`CREEDITMODULE.cpp`](../src/thps2-final/CREEDITMODULE.cpp) | `multisel` | [`MULTISELECT.cpp`](../src/thps2-final/MULTISELECT.cpp) |
| `cresave` | [`CRESAVE.cpp`](../src/thps2-final/CRESAVE.cpp) | `options` | [`OPTIONS.cpp`](../src/thps2-final/OPTIONS.cpp) |
| `cresel` | [`CRESEL.cpp`](../src/thps2-final/CRESEL.cpp) | `playsel` | [`PLAYERSELECT.cpp`](../src/thps2-final/PLAYERSELECT.cpp) |
| `edmod` | [`LEVELEDITOR.cpp`](../src/thps2-final/LEVELEDITOR.cpp) | `statedit` | [`STATEDITMODULE.cpp`](../src/thps2-final/STATEDITMODULE.cpp) |
| `equipsel` | [`EQUIPSEL.cpp`](../src/thps2-final/EQUIPSEL.cpp) | `tricksel` | [`TRICKEDITOR.cpp`](../src/thps2-final/TRICKEDITOR.cpp) |
| `handicap` | [`HANDICAP.cpp`](../src/thps2-final/HANDICAP.cpp) | | |

Two other files end in `.bin` but are data, not code, and have no `.rel`: `tricks.bin` (the trick scripts, in both versions) and `cretex.bin` (the texture sets of created skaters, final game only).

## title_h.zlb

The final disc has one file with this extension. It is a normal gzip stream (it starts with 1F 8B 08) without a stored name. Unpacked it has 614,408 bytes, the size of a picture of 640 x 480 pixels with 16 bits each, plus eight zero bytes. No code reads it: neither the executable nor a module has its name, and the game has no code to unpack gzip.

## How the game reads it

### Start

[`FileIO_Init`](../src/thps2-final/FILEIO.cpp) starts the disc drive, finds `\CD.HED;1` and `\CD.WAD;1` with the library's `CdSearchFile`, loads the directory and keeps the number of the first sector of `CD.WAD` in `WadStart`. It tries without end to start the drive and to find the files. The read of the directory itself is not tried again if it fails.

- **Final game:** [`FileIO_LoadHed`](../src/thps2-final/FILEIO.cpp) reads the directory into the big heap, and `FileIO_UnloadHed` frees it. [`PlayAway`](../src/thps2-final/MAIN.cpp) frees it once a level is ready, so that the level has the memory. `FileIO_Open` and `FileIO_Exists` load it again when it is missing.
- **Demo:** the directory goes into the fixed buffer `Directory` of 11 sectors (22,528 bytes) and stays there. The size is not checked. The file on the disc takes three sectors.

### Opening a file

[`FileIO_Open`](../src/thps2-final/FILEIO.cpp) takes a name without a folder. Only one file can be open at a time, because its place and size are kept in global variables.

1. It asks `PREMgr->getFile` first, if there is a `PREMgr`. If a loaded `.pre` archive has the file, that copy is used, and the function returns its exact size.
2. Otherwise it searches the directory from the start. The final game compares checksums. The demo compares the names letter by letter, without regard to case ([`FileIO_Open`](../src/thps2-comp-demo/FILEIO.cpp)).
3. It sets `FileIO_Size` to the exact size and returns the size rounded up to whole sectors. The caller has to allocate the number of bytes that is returned, because the disc is read in whole sectors.

A missing file is not handled. The game draws a small blue box in both display buffers, then goes on: the final game reads the place of the file from address 0, and the demo searches on past the end of the directory.

`FileIO_Exists` only looks in the directory, not in the loaded archives. In the final game nothing calls it.

### Loading it

[`FileIO_Load`](../src/thps2-final/FILEIO.cpp) copies the data at once if the file is in a loaded archive. Otherwise it stops a running movie, computes the first sector as `WadStart` + offset / 2,048 and starts the read.

[`FileIO_Continue`](../src/thps2-final/FILEIO.cpp) takes the read one step further each time it is called. The steps are in `Loading`: `SEEKING`, `STARTREAD`, `LOADING`, then `NOTLOADING` when the file is there. The whole file is asked for with one `CdRead`. The code never reads a part of a file. `FileIO_SetSectorsPerFrame` stores a number that nothing uses. After five failures in a row (`MAXCDFAILURES`) the read starts over from the seek, and each failure draws a small red box.

`FileIO_Sync` calls `FileIO_Continue` until the file is there.

`FileIO_OpenLoad` does all of this for one file: it opens it, allocates a buffer, loads it, waits, and shrinks the buffer to the exact size rounded up to 4 bytes. The caller chooses the heap in the final game. The demo always uses the big heap.

### Loading files in the background

[`Spooler`](../src/thps2-final/SPOOLER.cpp) has a queue of up to 64 files (`MAX_SPOOL_ITEMS`) with names of at most 15 characters. It loads one after another in the background: the screens that use it call `Update` again and again. A name that ends in `.psx` or `.PSX` goes to [`Spool_PSX`](../src/thps2-final/SPOOL.cpp) unless the caller asks for the plain file. Every other file goes through `FileIO_Open` and `FileIO_Load`.

In the final game the caller can also choose the heap and the size of the buffer. The queue can be paused with `Pause` and `Continue`. The demo has neither.

### PRE archives

[`PREManager`](../src/thps2-final/PRE.cpp) keeps up to 16 archives in memory (`SlotCount`), each with its name of at most 15 characters. Its only instance is `PREMgr`. `PRE_Init` makes it when the menus start and `PRE_Cleanup` deletes it before a level starts. The final game also makes one for a moment while a level loads, to read `panel.pre`.

- `spoolPRE` starts loading an archive as a plain file into the first free slot, and `loadPRE` also waits for it. `unloadPRE` frees it by name.
- The archive stays in memory exactly as it is on the disc. No pointers are set up.
- `getFile` searches the archives in the order of the slots, and `parsePRE` walks through one archive and compares the names with `strcmp`. It returns a pointer into the archive and the exact size. `FileIO_Load` then copies the data to the caller's buffer.

| | Demo | Final game |
|---|---|---|
| Case of the wanted name | has to match exactly | is made lower case first, in a buffer of 16 bytes without a length check |
| File in more than one archive | see below | the first archive that has it wins |
| All 16 slots in use | the archive is not loaded | not checked, and the archive goes behind the last slot |
| Heap | small heap | the caller chooses, small if nothing is said |
| Archive that is already in memory | `spoolPREData` gives it a slot | not there |

The demo's [`getFile`](../src/thps2-comp-demo/PRE.cpp) has a mistake: it does not stop when it has found the file, and each archive replaces the result of the one before. A file is found only if the last loaded archive has it. This does no harm there, because the demo uses only one archive. The demo loads `player.pre` in the background with [`FrontPreLoader`](../src/thps2-comp-demo/FRONTPRE.cpp), which hands it to `spoolPREData`.

A module can come out of an archive too. `levelsel.pre` and `equipsel.pre` contain the two files of their modules, and the game loads the archive first.

### Code modules

All of this is in [`RELOC.cpp`](../src/thps2-final/RELOC.cpp), and only the final game has it.

1. `Reloc_Load` takes the name without an extension. It returns at once if a module with the same checksum is loaded. This checksum works like that of `CD.HED`, but upper case letters stay as they are. A module has to be called and freed with the same spelling it was loaded with.
2. It allocates a `reloc_mod` in the small heap and puts it at the front of the list `pModules`.
3. It loads `NAME.bin` and `NAME.rel` with `FileIO_OpenLoad` into the heap the caller chose.
4. `Reloc_Relocate` goes through the table and changes the code in place. Then the table is freed.
5. It calls the first instruction of the code. That function, for example `MainMenu_InitModule`, writes `pCleanup` and the functions the module offers into the `reloc_mod`.

`Reloc_Call` finds a module by its name and calls one of its functions by number, with a pointer to the input and one to the result. It does nothing if the module is not loaded or the function is 0. `Reloc_Unload` calls `pCleanup`, frees the code and removes the module from the list.

A loaded module (`reloc_mod`, only in memory):

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 4 | `pCleanup` | Function called before the module is freed. |
| 4 | 4 | `p_memory_block` | The loaded code. |
| 8 | 4 | `module_name_checksum` | Checksum of the name. |
| 12 | 32 | `user_functions[8]` | Functions the main program can call. |
| 44 | 4 | `p_next` | Next module in the list. |
| 48 | 4 | `p_prev` | Previous module in the list. |

`edmod` offers four functions: start the editor, build a park, throw a built park away, and make a copy of a park to save. [`EditorGlobal_LoadModule`](../src/thps2-final/EDITORGLOBAL.cpp) loads it. Each other module offers one function, number 0, which runs its screen. [`FrontEnd2_Main`](../src/thps2-final/FRONTEND2.cpp) loads the module of a screen, calls it and frees it again.

## Not known

- What `title_h.zlb` was for, and why eight zero bytes follow its picture data.
