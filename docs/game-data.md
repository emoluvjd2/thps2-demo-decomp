# Tricks, skater parts, texts, replays and memory card files

This page covers the smaller data files of the game: the tricks (`tricks.bin`), the clothes for created skaters (`cretex.bin`), three text files, the replays (`*.rec`) and the files on a memory card.

All numbers are little-endian. Sizes and offsets are in bytes.

| File | Demo | Final game |
|---|---|---|
| `tricks.bin` | 13,362 bytes | 33,168 bytes |
| `cretex.bin` | none | 20,452 bytes |
| `credits.txt`, `music.txt`, `cdparks.txt` | none | yes |
| `demoa.rec` to `demoj.rec` | none | 24,064 bytes each |
| Memory card | career. The code for replays does not work. | career, replay, park |

## Tricks (`tricks.bin`)

The button combinations of the tricks and a small script for each trick. Every offset in the file is a signed 16-bit number that counts from the start of the file.

### Header

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 2 | `GTricksKeys` | List of trick tables, one offset for each skater (20 in the final game, 16 in the demo). Several skaters can share a table. |
| 2 | 2 | `GGrindTricksList` | List of scripts for the grinds, one offset for each kind of grind (208 in both games) |
| 4 | 2 | `GBailsList` | List of scripts for the falls (22 in the final game, 10 in the demo) |
| 6 | 2 | `GTrickTable1` | Final game only: 1,024 empty bytes for the trick table of player 1 |
| 8 | 2 | `GTrickTable2` | Final game only: the same for player 2 |
| 10 | 2 | `GAllTricks` | Final game only: trick table with every trick a player can choose |
| 12 | 2 | `GMcSqueebTricks` | Final game only: trick table of McSqueeb, the secret costume of Tony Hawk |

No list says how long it is. The numbers here come from the files.

### Trick table

One entry after another. A number of buttons of 0 ends the table.

| Size | Meaning |
|---|---|
| 2 | Number of buttons |
| 2 for each button | Buttons. For one direction with one button, both orders count, and so does holding the direction. Two directions or two buttons must come in this order. |
| 2 | Offset of the script |
| 2 | Time and kind, see below |

Buttons (`ETrickButton`): 1 up, 2 down, 3 left, 4 right, 5 up-left, 6 up-right, 7 down-left, 8 down-right, 9 grab (circle), 10 kick (square), 11 jump (cross), 12 grind (triangle), 14 L2, 16 R2.

Time and kind in the final game:

| Bits | Name | Meaning |
|---|---|---|
| 0x03FF | | Time in which the buttons have to come, in sixtieths of a second |
| 0x0400 | `TrickIgnoresDiagonals` | Do not count diagonals |
| 0x0800 | `FLAG_GRIND` | Grind |
| 0x1000 | `FLAG_FIXED` | The player cannot give the combination another trick |
| 0x2000 | `FLAG_MANUAL` | Manual. It also works on the ground. |
| 0x4000 | `FLAG_LIP` | Lip trick |
| 0x8000 | `FLAG_SPECIAL` | Special trick. It needs a full special meter. |

In the demo only 0x8000 is a flag and the low 12 bits are the time. Its files use 20 for normal tricks and 30 for special ones.

### Scripts of the final game

A script is a row of commands ([TRICKSCRIPT.h](../src/thps2-final/TRICKSCRIPT.h)). Each command is one byte. Its operands follow at once, without padding: numbers of 16 bits (n), bytes (b), offsets of scripts (o), or text that ends with a zero (t). A frame number of 10,001 means the last frame of the animation, and a negative one counts back from there.

| Command | Operands | Meaning |
|---|---|---|
| 01 `ANIM` | n | Choose an animation |
| 02 `PLAY_FORWARDS`, 03 `REVERSE` | | Play it, turn it around |
| 09 `SKIP_FRAMES` | n | Move on by frames |
| 0D `WAIT_FRAME` | n | Wait for a frame |
| 13 `PAUSE_ANIM`, 14 `CONTINUE_ANIM`, 1C `LOOP` | | Stop, go on, repeat |
| 18 `PINGPONG` | n | Play back and forth up to a frame |
| 1D `ANIMSPEED` | n | Frames in a second |
| 22 `MIRROR` | | Mirror the skater |
| 07 `EXIT` | | End of the script |
| 15 `GOTO` | o | Go on at another place |
| 3D `GOSUB`, 3E `RETURN` | o, none | Call a part and come back. There is only one level. |
| 39 `RANDOMGOTO` | n, then n times o | Go to one of n places by chance |
| 12 `GOTO_HELD` | o | Go if the button is still held |
| 19 `SETOFF`, 2A `SETJUMP` | o | Script for the end of a grind, for a jump out of it |
| 16 `FRAMEDONE` | | Wait for the next frame of the game |
| 20 `DONE` | | Another trick can start, the script goes on |
| 0B `SET_NAME`, 0C `DISPLAY` | t, none | Name of the trick, show and score it |
| 0A `SET_SCORE` | n | Points |
| 10 `EXTEND_TO` | n | Wait for a frame while the button is held |
| 11 `HOLD_TWEAK`, 17 `TWEAK` | n; n n | Points for holding the trick |
| 0E `FREEZE`, 0F `VELOCITY` | n; n n n | Hold the skater still, set his speed |
| 21 `TURN`, 42 `MOVESIDEWAYS` | n | Turn about the vertical axis (4,096 is a full turn), move |
| 2B `ROTATE`, 2C `WAITROTATE` | n n n, none | Rotate about an axis (axis, count, speed), wait for it |
| 35 `FLIPAFTER`, 4D `ROTATEAFTER` | | Mirror or turn the skater after the trick |
| 3B `NOSPIN`, 3C `CANSPIN` | | Forbid or allow spins |
| 1A `WAITRAIL`, 1B `RAILFLIP`, 23 `GRINDTWEAK`, 29 `SPARKS`, 2D `RAILSLACK` | none, n, n, n, n | Wait for the end of the grind, settings of a grind |
| 24 `IFPARALLEL`, 25 `IFBACKWARDS`, 26 `IFRIGHTOFRAIL`, 27 `IFFRONTSIDE`, 28 `GRINDIFFLIPPED`, 34 `IFBADLEDGE`, 41 `IFLEDGE` | o | Go if the skater came to the rail in this way, or the rail is of this kind |
| 2F `IFINAIR`, 3A `IFSWITCH`, 43 `IFFLIPPED`, 4B `IFFORWARDS`, 4E `IFNOLLIE`, 53 `IFMANUALFROMGROUND` | o | Go if this is true for the skater |
| 47 `IFSPEEDGT`, 48 `IFFRAME` | n o | Go above a speed, from a frame on |
| 4C `IFPHYSICSSTATE` | b o | Go in a state (`EPhysicsState`) |
| 1E `BAIL`, 31 `BAILDONE`, 3F `SETRAILBAIL`, 40 `SETBAIL` | none, none, n, n | Fall, get up, choose a script of the list of falls |
| 2E `HEAVYFRICTION`, 44 `GRAVITY`, 54 `MANUALFRICTION` | n | Physics |
| 30 `BLOODSPLAT`, 46 `DUST`, 32 `BOARDON`, 33 `BOARDOFF` | | Effects, show or hide the board |
| 36 `PLAYSFX`, 37 `PLAYSFX2`, 38 `PLAYSFX3` | n; n n; n n n | Sound, volume, pitch. See [Sound tables](images-and-sound.md#sound-tables-sfx). |
| 4F `LIPSND` | n n n n | Sound for each of the four kinds of rail |
| 45 `VIBRATE` | n n n | Shake the pad: time, motor, strength |
| 49 `HANDPLANTCORRECTION`, 4A `HANDPLANTEND` | n, none | Start and end a handplant |
| 52 `MANUAL`, 55 `NOLLIEFLAG`, 59 `KEEPMANUAL` | b | Set a flag of the skater |
| 56 `ENDONGROUND`, 57 `CLEARBACKWARDS` | | Go back to riding, forget that he rode backwards |
| 50 `SETLISTNAME`, 51 `COST`, 58 `SETLISTFLAGS` | t, n, n | Name, price and kind for the list of tricks, see below. They do nothing in a run. |
| 1F `DEBUG`, 00 `NOP` | n, none | Set a value that nothing reads; see below |

The command numbers in this table are hexadecimal. In the code every name starts with `TRICK_`. The game treats 00 and any unknown byte like `DONE` and goes on with the next byte.

The bits of `SETLISTFLAGS` (`ETrickKind`) say who can have a trick and what it is:

| Bit | Meaning | Bit | Meaning |
|---|---|---|---|
| 0x0008 | Only one skater | 0x0200 | Flip trick |
| 0x0010 | McSqueeb | 0x0800 | Grind |
| 0x0020 | Officer Dick | 0x1000 | Fixed |
| 0x0040 | Carrera | 0x2000 | Manual |
| 0x0080 | Spider-Man | 0x4000 | Lip trick |
| 0x0100 | Grab | 0x8000 | Special trick |

### Scripts of the demo

The demo has the commands 00 to 48 with the same numbers, but everything is made of 16-bit words: the commands, the operands and the start of a text. A text is filled up to an even length. `TWEAK` has only one operand. `NOP` does nothing, and an unknown command stops the game in an endless loop.

### How the game reads it

1. `EnsureGTricksLoaded` in [PHYSICS.cpp](../src/thps2-final/PHYSICS.cpp) loads the whole file to `GTricks` and turns the header's offsets into pointers. The offsets in the tables and scripts stay as they are. `UnloadGTricks` frees it.
2. In the final game, [`TrickDatabase`](../src/thps2-final/TRICKDATABASE.cpp) reads `GAllTricks` for the list of tricks a player can buy. `process_generic_trick` goes through each script up to the first `EXIT` for its name, price and flags. A trick without `COST` has the price 123. `WriteTricksTable` then writes the tricks that each player has chosen into the two empty tables, in the format of a trick table. The demo uses the skater's own table directly.
3. `CBruce::MaybeTriggerTrick` compares the table with the last pressed buttons. An entry that fits and is allowed puts its script in a queue.
4. `CBruce::UpdateScript` ([TRICKSCRIPT.cpp](../src/thps2-final/TRICKSCRIPT.cpp), in the demo [PHYSICS.cpp](../src/thps2-comp-demo/PHYSICS.cpp)) runs the script until a command has to wait.
5. `Trick_Skip` moves on by one command without running it. By a mistake it skips too much after `LIPSND`: it runs on to the end of the next text.

## Parts of created skaters (`cretex.bin`)

Only the final game has this file. It is a row of texts that end with a zero, with single bytes in between. There are six lists, one after another. An empty text in place of the first field ends a list.

| List | Entries | Fields |
|---|---|---|
| Heads | 82 | model, texture of the head, texture of the cap (can be empty), name for the menu, byte: 1 if hidden |
| Torsos | 237 | model, byte: 1 if it is a version of an earlier torso with a logo, textures of the chest, the upper arm and the forearm (can be empty), a texture that is not used, name for the menu |
| Legs that show socks | 5 | model of the legs, byte: 1 if the socks can be seen |
| Legs | 20 | model, texture of the thigh, name for the menu |
| Socks | 5 | texture, name for the menu |
| Shoes | 22 | texture, name for the menu |

For example, the first head is `afro`, `fceafro1.bmp`, an empty text, `Afro guy` and 0. The model names are those of the parts in the model files. The textures are pictures with 8 bits, see [Pictures](images-and-sound.md#pictures-bmp). A few zero bytes follow the last list.

### How the game reads it

`CreateTextureSetDatabase::initialize_database` in [CREATETEXTURESETDATABASE.cpp](../src/thps2-final/CREATETEXTURESETDATABASE.cpp) turns every entry into an `SCreateTextureSet`, up to 384 in all. The file is freed afterwards.

- The eighth character of a head's texture is the skin tone, `1` to `3`. The heads are sorted by tone. Each time the tone changes a new base head starts, and the menu shows the heads after it as its versions.
- A torso with the logo byte is a version of the last torso without it.
- The texture of the hands, `handopn1.bmp`, is always the same and comes from the code. The unused field of the torsos has this name too.
- Three more hidden heads come from the code.
- A model name can be up to 15 characters long, a name for the menu 23.

The demo has these lists in its code, in [CREATE.cpp](../src/thps2-comp-demo/CREATE.cpp).

## Text files

Only the final game has them on its disc. The lines end with CR and LF.

### `credits.txt` and `music.txt`

The rolling credits. A `#` ends the text. The line in which it stands, or the line directly before it, is not shown. At most 49 characters fit in a line (the rest becomes the next line) and at most 1,000 lines in a file. A line can start with a command:

| Command | Example | Meaning |
|---|---|---|
| `@B` | `@B accredit.bmp` | A picture instead of text. The name starts at the fourth character. |
| `@M` | `@M2,0` | Start the song of this group and channel of [`COMPILED.XA`](images-and-sound.md#streamed-sound-compiledxa) when the line comes on the screen. The line takes no space. |
| `@F` | `@F1 Text` | Larger font. The text starts at the fifth character. The files do not use it. |

The command letters can be small too. `CreditsTextDisplay` in [CREDITS.cpp](../src/thps2-final/CREDITS.cpp) reads the files. `readLine` takes a line and `readCommand` its commands.

### `cdparks.txt`

The names of the 50 parks on the disc. A name is the text between a `$` and the end of the line. The first name belongs to `park0.prk`, the next to `park1.prk` and so on. The number in front of the `$` is not read. `ParkLoader::ReadNames` in [EDITORGLOBAL.cpp](../src/thps2-final/EDITORGLOBAL.cpp) reads it. The parks are described in [Park maps](parks.md).

## Replays (`.rec`)

The final game shows the ten replays `demoa.rec` to `demoj.rec` when nobody plays, one after another. A replay on a memory card has the same data.

A file has one block of 24,064 bytes for each player:

| Offset | Size | Meaning |
|---|---|---|
| 0 | 640 | Header, `SVideoHead` ([VIDEO.h](../src/thps2-final/VIDEO.h)) |
| 640 | 512 | Not read. In the files, 512 to 1,151 is a header written at the start of the recording, with 0 frames. |
| 1,152 | 22,912 | Stream of frames. Zero after the last frame. |

### Header

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 4 | `NumFrames` | Number of frames in the stream |
| 4 | 5 x 8 | `Highlights` | First frame (2), last frame (2) and score (4) of the best parts. The unused ones have a score of 0. |
| 44 | 2 | `NumSkaters` | 1 or 2 |
| 46 | 2 | `Skaters` | Skater of each player |
| 48 | 2 | `Costumes` | Costume of each player |
| 50 | 2 | `Level` | Level (`ELevel`) |
| 52 | 2 | `GGame` | Kind of game (`SinglePlayerMode` or `MultiplayerMode`) |
| 54 | 2 | `Checksum` | Always 0. Not checked. |
| 56 | 1 | `VideoFlags` | What the player already has from the level: 1 tape, 2 letters, 4 items. 7 outside the career. The level leaves these things out. |
| 57 | 1 | `VideoFlagMask` | `Medals` of the skater's career for this level, see below |
| 60 | 8 | `VideoMoneyMask` | Cash icons that were already collected, one bit each |
| 68 | 8 | `Boards` | Board of each player |
| 76 | 8 | `BoardOwners` | Skater whose set the board is from |
| 84 | 44 | `Unused` | |
| 128 | 2 x 256 | `CustomSkater` | A created skater for each player who uses one (`SCustomInfo`, 128 bytes, see below) |

### Stream

The stream is a row of bits in 32-bit words, the lowest bit first. Each frame has these parts:

| Bits | Meaning |
|---|---|
| level, 3 numbers | Position X, Y, Z: difference from the predicted position |
| level, 3 numbers | Angles X, Y, Z: difference from the last frame |
| 1, then 4 | If the first bit is 1: new state of the skater (`EPhysicsState`) |
| 1, then 8 | If the first bit is 1: new animation |
| 1, then 2 or 8 | Frame of the animation. 0: 2 bits, to be added. 1: 8 bits, the frame itself. |
| 1 | The skater is mirrored |
| 1, then level and a number | If the first bit is 1: the board flips. The number is the difference from the predicted flip angle. |
| 2 | Length of this frame in screen updates (60 in a second), less 2 |
| 1, then 1 and 9 | If the first bit is 1: a sound starts (1) or stops (0), and its number |
| 1 | If 1, the next two parts follow |
| 1, then 2 | If the first bit is 1: blood, and the part of the body |
| 1, then 9 | If the first bit is 1: number of a trick object that was hit |

A level is a number of ones, ended by a zero, or six ones without a zero. It says how many bits each of the numbers has. The numbers are signed.

| Level | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|---|
| Position | 3 | 4 | 5 | 7 | 8 | 16 | 20 |
| Angle | 2 | 4 | 5 | 6 | 7 | 9 | 12 |
| Flip of the board | 0 | 6 | 7 | 8 | 12 | | |

- Positions are in whole units of the level. In memory they have 12 more bits behind the point. The predicted position is `2 * last - the one before`. Both start at 0, so the first frame has the whole position.
- A full turn is 4,096. All angles start at 0.
- The predicted flip angle is the last angle plus the last difference. Both go back to 0 when the first bit is 0. With no number (level 0) the game leaves the angle and both values as they are, which is a mistake: the board should go on flipping.

### How the game reads it

The code is in [VIDEO.cpp](../src/thps2-final/VIDEO.cpp) and [MEMCARD.cpp](../src/thps2-final/MEMCARD.cpp).

1. `MMU_LoadVideoHeaderFromDisk` reads the header, so that the menu can choose the level, the skaters and the kind of game.
2. When the level is loaded, `Video_Loading` ([MAIN.cpp](../src/thps2-final/MAIN.cpp)) calls `MMU_LoadVideoFromDisk`. It copies the block of each player into the buffer in which replays are recorded, 24,576 bytes for each.
3. `Video_ScanAnimations` goes through the stream once and notes every animation, because the animations have to be in memory.
4. `Video_Playback` calls `GetDataChunk` once in each frame of the game. It sets the position, the state and the animation of the skater directly. The shadow, sparks and the camera are worked out anew.

`Video_Record` and `PutDataChunk` write the stream. The recording stops before the stream gets longer than the 22,912 bytes that a file keeps.

The demo has the same stream with 8 bits instead of 9 for sounds and trick objects. Its header has only 64 bytes: `Skater` and `Skater2` are numbers of 2 bytes at 46 and 48, `Level` is at 50, `GGame` at 52, `Checksum` at 54 and `VideoFlags` at 56. But it keeps only 128 bytes for a replay, less than its headers take, so it can neither save nor show one.

## Memory card files

Every file starts with the header that the console expects (`SCardHead`, [CARD.h](../src/thps2-final/CARD.h)). The data follows at 512.

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 2 | `Magic` | `SC` |
| 2 | 1 | `Type` | 0x10 plus the number of pictures: 0x12 in the final game, 0x11 in the demo |
| 3 | 1 | `BlockEntry` | Size of the file in blocks of 8,192 bytes |
| 4 | 64 | `Title` | Title in Shift-JIS, two bytes for each character |
| 68 | 28 | `reserve` | 0 |
| 96 | 32 | `Clut` | Palette of the pictures, 16 colors |
| 128 | 3 x 128 | `Icon` | Pictures of 16 x 16 pixels, 4 bits each. The final game has two and repeats the first as the third. |

### Files of the final game

| Kind | Letter | Title starts with | Blocks | Data at 512 |
|---|---|---|---|---|
| Career | `G` | `THPS2 CAREER- ` | 1 | `SCareer`, filled up to 6,784 bytes |
| Replay | `V` | `THPS2 REPLAY- ` | 3, or 6 for two players | 24,064 bytes for each player, as in a `.rec` file |
| Park | `P` | `THPS2 PARK- ` | 1 | The park, filled up to a multiple of 128 bytes. See [Park maps](parks.md). |

Options and created skaters are part of the career. They have no files of their own.

The name of a file is `BASLUS-01066`, four more characters, the letter for the kind, and a number of two digits. The four are the first letter of the name that the player typed in, two by chance, and the last letter of that name. The digits are `0` to `9` and `A` to `V` (base 32). A new file gets a number above that of the newest file, and starts again at 0 after 1,023. By a mistake the reading counts the digits `0` to `9` ten too high.

The title is the start from the table and the name the player typed in. The two together have at most 32 characters. Capital letters and digits get 0x82 as their first byte and their ASCII code plus 0x1F as the second, `-` is 0x81 0x5B and a space 0x81 0x40. Any other character is left out. The game reads the name back from the title. By a mistake it turns `-` into a space.

There is no checksum. The size and the `Version` of a career are the only protection.

### Career of the final game

`SCareer` ([CAREER.h](../src/thps2-final/CAREER.h)), 6,752 bytes. The offsets count from the start of the data.

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 4 | `Version` | 0x72800. With any other value the game starts a new career. |
| 4 | 20 x 228 | `CharacterProgress` | Progress of each skater |
| 4,564 | 11 x 8 x 8 | `HighScore` | Eight scores for each level: initials (3), skater (1), score (4) |
| 5,268 | 8 x 12 | `GapMask` | One bit for each gap found in a level |
| 5,364 | 24 | `unused` | |
| 5,388 | 5 x 2 | `LastSkater`, `LastCostume`, `LastDeck`, `LastWheel`, `LastTrucks` | Last choice of each player |
| 5,398 | 1 | `LastLevel` | |
| 5,400 | 2 | `TimeStamp` | |
| 5,404 | 416 | `Options` | See below |
| 5,820 | 4 x 128 | `CustomSkaterInfo` | Created skaters |
| 6,332 | 2 | `LastDeckSet` | Skater whose set of boards `LastDeck` is from |
| 6,336 | 4 | `Unlocked` | What is unlocked (`UNLOCKED_` bits) |
| 6,340 | 53 | `DefaultTricks` | Tricks on the buttons |
| 6,396 | 4 | `unused2` | |
| 6,400 | 4 x 88 | `SavedTricks` | Tricks of each created skater: 4 unused bytes, then 53 bytes. The rest is unused. |

Progress of a skater, `SCharacterProgress`:

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 1 | `NumTapes` | Goals reached |
| 1 | 1 | `NumBronze` | Not a number of medals. 0x01: the finished career has given its cheat. 0x40: the McSqueeb movie was earned. |
| 2 | 2 | `NumSilver`, `NumGold` | Silver is not used. Number of gold medals. |
| 4 | 4 | `CareerEarnings` | Money earned |
| 8 | 4 | `Cash` | Money left |
| 12 | 10 x 2 | `GoalMask` | For each level one bit for each goal. 0x400 gold, 0x800 silver, 0x1000 bronze. 0x8000: competition with all cash icons collected. |
| 32 | 10 | `Medals` | Not medals: flags that the script of a level keeps, 8 for each level |
| 44 | 4 | `PurchasedDecks` | One bit for each board |
| 48 | 10 | `Stats` | Skills |
| 60 | 10 x 8 | `MoneyMask` | One bit for each cash icon of a level |
| 140 | 32 | `PurchasedTricks` | One bit for each trick |
| 172 | 53 | `Tricks` | 43 tricks for the ordinary combinations, 5 special tricks and their 5 combinations, one byte each. 0xFF is none. |

Options, `SOptions`:

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 8 | `SFXVolume`, `MusicVolume` | |
| 8 | 8 | `Handicap` | Added to the skills of a player in a two-player game, -5 to 5 |
| 16 | 124 | `OtherOptions` | Not used |
| 140 | 17 x 4 | `Cheats` | Unlocked, skater who unlocked it, active, unused (`ECheat`) |
| 208 | 2 x 16 | `ControllerFunction` | Function of each shoulder button |
| 240 | 16 | `AutoKickEnabled`, `VibrationEnabled` | For each player |
| 256 | 32 | `unused` | |
| 288 | 4 | `LastHighScoreInitials` | |
| 292 | 16 | `TrickTipUsed`, `TrickTipMask` | Tips already shown |
| 308 | 80 | `MedalMessagesUsed` | Messages already shown |
| 388 | 8 | `TrickTipsEnabled`, `ScoreDisplayEnabled` | |
| 396 | 4 | `HorseLen` | Length of the word for the game Horse |
| 400 | 16 | `HorseWord` | The word |

A created skater, `SCustomInfo` ([SCUSTOMSKATER.h](../src/thps2-final/SCUSTOMSKATER.h)):

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 16 | `Name` | |
| 16 | 16 | `Hometown` | |
| 32 | 1 | `Age` | |
| 33 | 2 | `PointsLeft`, `HasPoints` | Points for skills that are left |
| 35 | 1 | `Weight` | In percent |
| 36 | 1 | `Style` | Sets the first skills |
| 37 | 1 | `Stance` | 0 regular, 1 goofy |
| 38 | 1 | `IsBuilt` | 1 once the skater exists |
| 39 | 4 | `Colors` | Cap, shirt, sleeves, pants |
| 44 | 40 | `AddedSkill` | Points added to each of the ten skills |
| 84 | 4 | `Build` | Ordinary, kid or big head |
| 88 | 4 | `SkateTeamNumber` | Not read |
| 92 | 8 | `unused` | |
| 100 | 7 x 4 | `Parts` | Entry chosen for each part of the body, from the lists of `cretex.bin` |

### How the game reads them

The code is in [MEMCARD.cpp](../src/thps2-final/MEMCARD.cpp).

- **List.** The game lists the files on the card and keeps those with its product code. It reads their headers for the names.
- **Career.** `Career_PreSave` copies the current choices into `GCareer`, and the file gets this struct as it is. When loading, the data goes to a buffer first and then to `GCareer`. `Career_PostLoad` checks the version and puts the options and cheats to use. At the start, the game loads the career with the highest number by itself ([AUTOLOAD.cpp](../src/thps2-final/AUTOLOAD.cpp)).
- **Replay.** `MMU_InitLoadVideoScreen` reads only the header (640 bytes at 512) to start the right level. `Video_LoadReplay` then calls `MMU_LoadVideoFromCard`, which reads the blocks at 512 and 24,576. The number of blocks for a player is always 3, however short the replay is.
- **Park.** The park editor hands over its own buffer.
- **Saving over a file.** The old file is deleted first, then written again under the same name. Only its number changes, if it was not the newest file.

### Files of the demo

[CARD.cpp](../src/thps2-comp-demo/CARD.cpp) saves a career in one block:

| Offset | Size | Meaning |
|---|---|---|
| 0 | 512 | `SCardHead`. The title starts with `THPS CAREER - ` (in Shift-JIS), and all three pictures are the same. |
| 512 | 128 | Replay header (`SVideoHead`). In a career only its `Checksum` (at 566) matters. |
| 640 | 2,432 | `SCareer` of the demo, 2,420 bytes, and 12 more bytes from memory |

The checksum is the sum of all bytes from 640 on, plus 1 for each byte, cut to 16 bits. A file with a wrong checksum is not loaded (`CalcChecksum`, `Card_Load`).

The name is `BASLUS-00860THPSG` with two characters, `A` to `Z` or `0` to `5`, that `SetSJISChecksum` works out from the title. So the same player's name always gives the same file.

`SCareer` of the demo ([CAREER.h](../src/thps2-comp-demo/CAREER.h)): `Version` (0x60299, not checked), `MaxTapes`, 14 skaters of 32 bytes at 8, 16 x 8 scores of 12 bytes at 456, the last choices at 1,992, `TimeStamp` at 2,002 and 416 bytes of options at 2,004. The options are laid out differently from those of the final game.

## Not known

- What the values of `Medals` in a career mean. The scripts of each level decide that.
