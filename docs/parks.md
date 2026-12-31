# Park maps

A park made in the park editor is saved as a small map: which piece stands on which square. The disc has ready-made parks in `park0.prk` to `park49.prk` (`park0.prk` to `park9.prk` in the demo). A park on a memory card has the same data.

There is no model data in a map. The game builds the level from the map and the pieces of a theme. The final game and the demo use different file formats, and their piece numbers are different.

All numbers are little-endian. Sizes are in bytes.

## File of the final game

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 4 | `ParkVersion` | 20005. See below for 20004. |
| 4 | 4 | `gridSizeIndex` | Size of the park, 0 to 4 |
| 8 | 4 | `theme` | Theme, 0 to 3 |
| 12 | 8 x squares | `SavedCell` | One entry for each square |
| | 10 x 36 | `SavedGap` | The gaps |
| | 8 x 8 | `SHighScore` | The high scores of the park |
| | | | Unused bytes up to a multiple of 128 |

| `gridSizeIndex` | Squares (X x Z) | File size |
|---|---|---|
| 0 | 16 x 16 | 2,560 |
| 1 | 24 x 24 | 5,120 |
| 2 | 30 x 30 | 7,680 |
| 3 | 30 x 18 | 4,864 |
| 4 | 60 x 6 | 3,328 |

### Squares

The squares are in rows. X counts within a row, and Z counts the rows. Each square has five slots, one above the other.

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 5 | `modelIndex` | Saved number of the piece in each slot, 0xFF for none |
| 5 | 1 | | Not used |
| 6 | 2 | `rotInfo` | Bits 0 to 2: number of slots in use, 1 to 5. Then two bits for each slot, the lowest slot first: quarter turns of the piece. |

- The number of slots in use is the height of the ground on this square. An empty square has 1. Pieces in higher slots are ignored.
- A piece that covers more than one square is stored once, on its square with the lowest column and row. The other squares say nothing about it. Its size comes from the bounding box of its model.
- Risers lift the ground. The squares that they cover have more slots in use, and the next piece stands above them.

### Gaps

There are always ten entries. Each gap has two sides, and each side is a line along one side of a piece.

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 2 x 1 | `X` | Square of the piece, for the first and the second side |
| 2 | 2 x 1 | `Y` | Slot of the piece |
| 4 | 2 x 1 | `Z` | Row of the piece |
| 6 | 2 | `Widths` | Four numbers of 4 bits, the lowest first: how many squares the line goes past the piece to the left and to the right, for the first side, then for the second. The editor allows up to 3. Left is toward low Z, high X, high Z and low X for the sides 0 to 3. |
| 8 | 2 | `Bits` | Bits 0 and 1: side of the first piece. Bits 2 and 3: side of the second piece. The rest: type. |
| 10 | 1 | `Points` | Entry in the table of points |
| 11 | 25 | `Name` | Name, ends with a zero byte |

The side is 0 for high X, 1 for high Z, 2 for low X and 3 for low Z of the world (`GapSide`). It does not turn with the piece. Z of the world becomes smaller from row to row.

| Type | Meaning |
|---|---|
| 0x17 | Jump. Lost by rolling, a grind, a wall ride or a manual. |
| 0x1D | Ends with a grind |
| 0x47 | Ends with a manual |
| 0x33 | Wall ride. Lost by rolling, a grind, a manual or being in the air. |
| 0x80 | Not used. The other fields have no meaning. |
| 0x81 | Has one side only. Exists in the editor and is saved as 0x80. |

The first four are the flags of `SGapTrick`, see [Levels and trigger files](levels.md#gaps).

The points are 50, 100, 150, 200, 300, 400, 500, 750, 1000, 1250, 1500, 1750, 2000, 2500, 3000 and 5000 for entries 0 to 15 (`EditorGapPoints` in [`EDITORGLOBAL.cpp`](../src/thps2-final/EDITORGLOBAL.cpp)).

### High scores

Eight entries (`SHighScore`) of three letters, one byte for the skater, and a 32-bit score. They are empty in the ready-made parks (`AAA`, 0, 0), except in one file where they were never filled in.

### Version 20004

The game also reads this older version (`OldParkVersion`). None of the files on the disc uses it. Only the gaps differ:

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 8 | | As above |
| 8 | 1 | `Bits` | The two sides, and only 4 bits for the type |
| 9 | 1 | `Points` | |
| 10 | 26 | `Name` | |

With any other version the game takes no data from the file.

### Names of the ready-made parks

The names are in the text file `cdparks.txt`. Each name stands between a `$` and the end of its line, and the lines are in the order of the park numbers.

## File of the demo

The demo's files are a copy of the map in memory, without a header. The park is always 24 x 24 squares, so a file has 576 entries (`GridCell`) of 16 bytes, 9,216 bytes in all.

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 5 x 2 | `modelIndex` | Saved number of the piece in each slot, signed, -1 for none |
| 10 | 5 x 1 | `rot` | Quarter turns |
| 15 | 1 | `numUsedSlots` | Slots in use, 1 to 5 |

Slots above the used ones hold old numbers, so ignore them. With the sizes of the demo's models, a few pieces in the ten files overlap and one (in `park3.prk`) reaches past the edge. The theme is not in the file, and there are no gaps and no scores. The saved numbers are those of `SaveMap` in the demo's [`EDITORPIECES.cpp`](../src/thps2-comp-demo/EDITORPIECES.cpp).

`LevelGenerator::LoadMap` in [`LEVELGEN.cpp`](../src/thps2-comp-demo/LEVELGEN.cpp) reads a file. It always leaves the fifth slot empty. The demo's menu does not let the player choose Load or Save, so the ten files are not used.

## Pieces

A map holds saved numbers. The table `SaveMap` in [`EDITORPIECES.cpp`](../src/thps2-final/EDITORPIECES.cpp) turns them into piece numbers, so that the order of the models could change without breaking old parks. A piece number is the number of the model in the file of the theme. `PieceMap` could give each theme its own numbers, but they are equal in all four.

This list has the pieces of the final game as `saved number/piece number`:

| Category | Pieces |
|---|---|
| Starts | Player 1 start point 144/114; Player 2 start point 145/115; Horse start point 146/116 |
| Risers | low quad 128/72; low double 127/71; low single 43/34; medium quad 131/73; medium double 130/74; medium single 129/75; high quad 134/76; high double 133/77; high single 132/78 |
| Quarter pipes | low quad 16/5; low single 45/2; low corner 41/17; low outside corner 42/18; low single low side rail 189/145; low single high side rail 186/143; low single low rail 180/139; low single high rail 183/141; low rollin 39/138; high quad 15/4; high single 46/1; high corner 2/0; high outside corner 3/3; low to high 21/99; high to low 17/6; low spine 18/7; low hump 19/8 |
| Quarter pipes 2 | low quad 54/106; low single 52/103; low corner 55/109; low outside corner 56/110; low single low side rail 201/146; low single high side rail 198/144; low single low rail 194/140; low single high rail 195/142; low rollin wood 67/111; high quad 60/105; high single 58/102; high corner 61/101; high outside corner 62/104; low to high 63/112; high to low 57/107; low spine 64/108; low hump 65/100 |
| Rails | low quad 14/26; low single 70/44; low angle 44/41; low corner 29/28; low junction 81/49; low double slope 162/126; high double slope 165/127; low single slope 163/128; high single slope 164/125; high quad 95/61; high single 93/64; high angle 97/63; high corner 96/62; high junction 98/60; low double slope 166/130; high double slope 169/131; low single slope 167/132; high single slope 168/129 |
| Offset Rails | low quad 74/45; low single 72/46; low angle 108/79; low corner 110/81; high quad 101/65; high single 99/66; high angle 109/80; high corner 111/82 |
| Low Walls | low double 31/30; low single 30/29; medium double 32/31; medium single 33/32 |
| Slopes | low single 27/16; low single low rail 89/56; low single high rail 102/67; low single corner 171/12; low double 22/9; low double low rail 90/58; low double high rail 103/69; low double corner 172/14; high single 24/11; high single low rail 91/57; high single high rail 104/68; high single corner 25/13; high double 23/10; high double low rail 92/59; high double high rail 105/70; high double corner 26/15 |
| Stairs | Double set 75/51; double set low rail 78/52; double set high rail 119/86; double set corner 82/53; double set inside corner 85/55; double set high inside corner 204/149; quad set 77/47; quad set low rail 80/48; quad set high rail 117/85; quad set corner 84/50; quad set inside corner 87/54; quad set high inside corner 205/150 |
| Pools | bowl 88/83; pool 136/98; clover pool 147/117; side 113/89; corner 114/91; outside corner 115/92; floor 116/90; pungee pit 112/84 |
| Funboxes | small 12/24; large 6/20; octagonal 13/25; long oct 141/113; spine box 28/27; Wall box 174/134; Taxi 38/147; Pyramid hip 36/33 |
| Kickers | small kicker 8/22; large kicker 4 or 149/19 |
| Benches | park bench 121/87; angle park bench 123/88; bench 122/94; angle bench 124/96; lunch table 120/93; angle lunch table 125/95; slope lunch table 126/97 |
| Signs | med sign 1 156/121; med sign 2 157/119; med sign 3 158/120; large sign 1 159/122; large sign 2 160/123; large sign 3 161/124 |
| Floor | Neversoft 48/40; Alt Floor 1 47/37; Alt Floor 2 49/39; Alt Floor 3 51/38 |
| Foliage | Planter 175/135; Small planter 177/136; Tree 179/137 |
| Misc | Wall piece 34/133; Pillar 170/35 |

The other saved numbers up to 205 stand for pieces that no longer exist. The slot is then empty.

Seven more pieces are for the program only: the floor on the ground (21, 23 and 118 for 1 x 1, 1 x 2 and 2 x 2 squares) and the floor above it (36, 43 and 42). Their names in the table are left from older pieces, such as `crate`. The gap piece 148 (saved number 173) is a tool of the editor and is in none of the files.

`PieceMap` also has flags for each piece (`EditorPieceFlag`). In the demo 0x20 and 0x40 do not exist, and 0x80 means that the piece is locked.

| Flag | Meaning |
|---|---|
| 0x01 | Keep all faces, even where another piece covers them |
| 0x02 | There is no floor under this piece |
| 0x04 | There is no floor under this piece when it stands above the ground (not in the editor) |
| 0x08 | Part of a pool, or a changed floor |
| 0x10 | Riser: takes as many slots as it is high. All other pieces take one slot. |
| 0x20 | Not visible in the game: the starts and the gap piece |
| 0x40 | The cursor shows the squares under the piece |
| 0x80 | Too large for the park of 60 x 6 squares |

## Themes

| File | Content |
|---|---|
| `sked1.psx` to `sked4.psx` | One model for each piece (151 models) |
| `sked1_l.psx` ... | Textures of the theme |
| `sked1_w1.psx` to `sked1_w5.psx` ... | The surroundings, one file for each size of the park |
| `sked1_t.trg` ... | Rails of the pieces |

The demo has the themes `sked1` and `sked2` with 150 models each, one file of surroundings (`sked1_w.psx`), and no file for the textures.

The trigger file of a theme has the pieces standing in one place, with rails on them. A rail node that links to a `TRICKOB` node starts a rail of the piece with that checksum. `LoadRails` follows the rail and stores its points relative to the piece.

Some values depend on the theme. The kind of ground in the faces of the models and the rail flags 13 to 15 are replaced:

| In the piece | Theme 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| Ground 1 | 0 | 12 | 2 | 0 |
| Ground 4 | 2 | 2 | 2 | 12 |
| Ground 5 | 0 | 0 | 2 | 12 |
| Ground 6 | 0 | 2 | 2 | 12 |
| Ground 8 | 0 | 2 | 0 | 2 |
| Ground 14 | 0 | 12 | 2 | 2 |
| Rail 13 | 0 | 1 | 0 | 1 |
| Rail 14 | 2 | 1 | 2 | 1 |
| Rail 15 | 0 | 2 | 0 | 2 |

The colors of the fog and the sky (`EditorBackgroundColors`) also depend on the theme. The lights (`TheLightInfo`) depend on the theme and the size of the park, and the fog distance (`EditorFogging`) on the size. The demo has none of these tables.

## How the game reads it

1. [`ParkLoader`](../src/thps2-final/EDITORGLOBAL.cpp) loads the file into the memory of the map (`GenerateMap`, at most 7,680 bytes). The map is then marked as packed (`MAP_PACKED`). From a memory card, the editor loads the same data.
2. The editor's code is a module, `EdMod`, that is loaded only when it is needed. `EdMod_GeneratePark` in [`LEVELEDITOR.cpp`](../src/thps2-final/LEVELEDITOR.cpp) calls the steps below.
3. `LevelGenerator::LoadMapFromBuffer` in [`LEVELGEN.cpp`](../src/thps2-final/LEVELGEN.cpp) unpacks the map into one `GridCell` for each square and the gaps into `GapInfo` entries. The high scores go into the career.
4. `NewThemeOrMap` loads the files of the theme. `EditorInModel::SetData` in [`GENOBJS.cpp`](../src/thps2-final/GENOBJS.cpp) finds the size of each piece from its bounding box: the width divided by 340, and one more if the rest is above 336. The height works the same way with 170 and 166, but only risers use it. All other pieces are one slot high.
5. `CreatePSX` builds the geometry.
6. `FakeTrig` builds the trigger file.

After this, the park is a normal level. `Trig_ParseTRGFile` and `Rail_CreateRails` read the built trigger file as they read one from the disc.

### Where a piece stands

A square is 340 units wide (`SquareWidth`) and a slot is 170 units high (`SlotHeight`). The middle of the park is at the origin.

- The low X side of column x is at `(x - GridSizeX / 2) * 340`.
- The high Z side of row z is at `(GridSizeZ / 2 - z) * 340`.
- The bottom of slot y is at `-y * 170`. Smaller Y is higher.

A piece is turned first. Then it is moved so that its bounding box begins at the low X and the high Z side of its square. The height 0 of the model goes to the bottom of the slot. The turn changes the points of the model like this:

| Quarter turns | New X | New Z |
|---|---|---|
| 0 | X | Z |
| 1 | -Z | X |
| 2 | -X | -Z |
| 3 | Z | -X |

With 1 or 3 quarter turns, the piece covers its length along X and its width along Z.

### Geometry

`CreatePSX` makes a complete `.psx` file in memory:

1. `ProcessGrid` finds the floor. Each slot in use gets a floor tile, except where a piece takes it away (flags 0x02, 0x04 and 0x10). It joins four equal tiles to one of 2 x 2, then two tiles to one of 1 x 2.
2. `GenerateOutModels` makes a model for each piece, and `GenerateFloorModels` one for each floor tile.
3. `RemoveAllHiddenFaces` removes the upright faces that neighboring pieces hide. Pieces with flag 0x01 keep theirs.
4. `CreateModelData` writes the turned models. It gives each corner a color from the lights and replaces the kinds of ground.
5. The models of the surroundings are copied. Each pungee pit gets a hidden model at its bottom, and each side of a gap gets a hidden upright grid on its line, 4,080 units high.
6. `CreateZonePacket` sorts the items into 20 x 20 zones over the longer side of the park.

The order of the models is: pieces, floor, surroundings, pungee pits, gaps. The checksum of a model is its number, counted from 1. The version in the header is 0x20004.

The editor allows 4,000 faces (`MAX_FACES`). It has room to sort 1,200 models (`MAX_OUT_MODELS`).

### Trigger file

`FakeTrig` makes these nodes with the classes in [`FAKENODE.cpp`](../src/thps2-final/FAKENODE.cpp):

| Nodes | From |
|---|---|
| `RESTART` | The two starts, named `HO_1P` and `RE_2P`. If one is missing, the skater starts near the middle of the park. Then up to six places for Horse, `HO_A` to `HO_F`. Each has the command `SETSKYCOLOR`. |
| `RAILPOINT` | The rails of all pieces. `CreateRails` first joins rails that meet. |
| `TRICKOB` | One each time a rail goes on to another piece, and one for every piece |
| `COMMANDPOINT` | Two for each gap, each with the command `GAPPOLYHIT` and the checksum of the other side. The gap numbers begin at 2,700. |
| `COMMANDPOINT` | One for each pungee pit, with the command `KILLBRUCE`. The skater goes back to the first start. |
| `TERMINATOR` | |

The name, points and type of the gaps go into `GeneratedGapTricks`. The game shows the names in square brackets.

The nodes are in the final game's form, but `RAILPOINT` and `TRICKOB` nodes end with an extra word 0xFFFF, and the offsets are already addresses. If a game of Horse has its own places and the park has no first start, that start is left out. By mistake it is still counted, so the links of the rails lead one node too far.

### The demo

The demo's level generator works in the same steps, in its own [`LEVELGEN.cpp`](../src/thps2-comp-demo/LEVELGEN.cpp). It has no pungee areas, gaps, starts or trick objects. Its trigger file has one restart with the name `ack`, 2,000 units above the middle of the park, and the rails in the demo's form. By mistake, nothing fills in the checksums of the models.

## Not known

- What the saved numbers without a piece were.
- Why the pieces use the kinds of ground 1, 4, 5, 6, 8 and 14 as placeholders for materials of the theme (`EditorSwapTerrain`).
