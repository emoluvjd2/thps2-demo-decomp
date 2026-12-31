# Pictures, fonts, sound and movies

This page covers the pictures of the menus and of the screen (`*.bmp`), the fonts (`*.fnt`), the sound banks (`*.vab` with `*.sfx`), the streamed music (`COMPILED.XA`) and the movies (`*.STR`). The textures of the 3D models are in the `.psx` files, see [Models and textures](models.md).

All numbers are little-endian. Sizes and offsets are in bytes.

| Files | Demo | Final game |
|---|---|---|
| `*.bmp` | 169, all 8-bit | 1,204: 908 with 8 bits, 295 with 4 bits, one with 24 bits that the game cannot use |
| `*.fnt` | 13 | 69 |
| `*.vab` | 3 | 17 |
| `*.sfx` | 3 | 17, two of them empty |
| `COMPILED.XA` | 42 MB | 248 MB |
| `*.STR` | 3 | 33, 19 of them in the folder `X` |

Many of the final game's pictures and fonts are copies of the same file in different `.pre` archives.

## Pictures (`.bmp`)

Uncompressed Windows bitmaps with a palette. The game's header struct is `BmpHeader` ([BMP8.h](../src/thps2-final/BMP8.h)). It splits every 32-bit field into two 16-bit halves, and the game only uses the low halves.

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 2 | `Type` | `BM`. Not checked. |
| 2 | 4 | `FileSize` | Not used. |
| 6 | 4 | `Reserved` | Not used. |
| 10 | 4 | `PixelOffset` | Not used. The game takes the pixels to follow the palette. |
| 14 | 4 | `InfoSize` | Not used. 40 in all files. |
| 18 | 4 | `Width` | Width in pixels |
| 22 | 4 | `Height` | Height in pixels. The rows go from bottom to top. |
| 26 | 2 | `Planes` | Not used. |
| 28 | 2 | `BitsPerPixel` | 4 or 8. The final game takes everything that is not 4 for 8. |
| 30 | 4 | `Compression` | Not used. 0 in all files. |
| 34 | 4 | `ImageSize` | Not used. |
| 38 | 8 | `PixelsPerMeterX`, `PixelsPerMeterY` | Not used. |
| 46 | 4 | `ColorsUsed` | Colors in the palette. 0 means 16 or 256. |
| 50 | 4 | `ColorsImportant` | Not used. |
| 54 | 4 each | | Palette: blue, green, red and an unused byte |
| | | | Pixels. Each row is padded to a multiple of 4 bytes. |

Most files have two more bytes at the end, which nothing reads. `accept.bmp` of the final game has 24 bits and no palette, so it does not fit these rules.

### Colors

Each palette entry becomes a 16-bit color of the video memory: 5 bits of red (lowest), green and blue, and a top bit. The hardware does not draw a pixel whose color is 0. The loaders apply these rules in order:

1. Blue and red from 248 up with green exactly 0 (magenta) become 0. The pixel is transparent.
2. A color that would become 0 by the loss of its low bits (near black) becomes 0x8000, which is drawn as black.
3. Any other color is `r >> 3 | (g >> 3) << 5 | (b >> 3) << 10`.

The index of the last magenta entry also fills the padding of the rows. Without one it is index 0.

The constructors of `Sprite2` then call [`MakeTransparentClut2`](../src/thps2-final/IMAGE.cpp), which reads the palette back and sets the top bit of every entry that is not 0. That bit lets the hardware blend the pixel, if the sprite is drawn that way. Pictures that replace a texture do not get this step.

### Pixels in video memory

The picture is turned over, so that the top row comes first.

- **8 bits.** One byte for each pixel. The rows keep their padding to a multiple of 4, so the picture becomes up to 3 pixels wider.
- **4 bits.** The high half of a byte is the left pixel in the file, but the low half is the left pixel in video memory. The loader swaps the halves. A row takes `Width / 2` bytes, rounded down, then up to a multiple of 4. So the width grows to a multiple of 8 pixels, and the last pixel of an odd width is lost. Only `s2arrow1.bmp`, `s2arrow2.bmp` and `s2logogi.bmp` have an odd width. If the width were 1 more than a multiple of 8, the loader would lose its place in the rows. No file has such a width.

### How the game reads it

**Final game.** The class `Sprite2` in [IMAGE.cpp](../src/thps2-final/IMAGE.cpp) holds a picture.

1. `LoadNBitBMP_` loads the file. `GetBitmapDepth` looks at `BitsPerPixel`, and `Load4BitBMP_2` or `Load8BitBMP_2` converts the pixels and sends the palette to a free place for 16 or 256 colors.
2. The picture is cut into slices, because a texture cannot be wider than one texture page. A slice is as many whole 16-bit words as fit in 255 pixels, unless the caller asks for less: 254 pixels with 8 bits, 252 with 4 bits. A picture can have at most 255 rows.
3. `SlicedImage2::pack` finds a place for each slice in the video memory, always inside one texture page. `repack` sends the pixels there.
4. The file is freed after the conversion. The converted pixels stay in main memory until the caller calls `removeFromMemory`, which most do right away.

Two functions write a picture over a texture that is already in video memory. `ReplaceTexture` ([MAIN.cpp](../src/thps2-final/MAIN.cpp)) finds the texture by its checksum, loads the file and calls `DownloadBMP` (8 bits) or `Download4BitBMP`, by the depth of the texture and not of the file. `ReplaceTextureData` in IMAGE.cpp does the same with an 8-bit picture that is already in memory. The clothes of a created skater and the boards get on the models this way. Neither compares the sizes or depths, so a picture must have those of the texture.

**Demo.** It only reads pictures with 8 bits. [IMAGE.cpp](../src/thps2-comp-demo/IMAGE.cpp) has the same `Sprite2` with `Load8BitBMP_` and `Load8BitBMP_2`, which do not look at the depth. [SHELLUTILS.cpp](../src/thps2-comp-demo/SHELLUTILS.cpp) has an older set (`Load8BitBMP`, `Load8BitBMP2`) for the older class `Sprite`. It refuses a file that does not have 8 bits. `ReplaceTexture` and `DownloadBMP` in [MAIN.cpp](../src/thps2-comp-demo/MAIN.cpp) put the clothes on a created skater. The rules for colors and rows are the same in all of them. `LoadBackgroundBMP` in SHELLUTILS.cpp turns a picture into 16-bit pixels at the top left of the video memory, but nothing calls it.

## Fonts (`.fnt`)

A font is a list of glyph sizes, a palette and the glyphs with 4 bits for each pixel. The structs are `FontFile` and `FontFileCharacter` ([FONTTOOLS.cpp](../src/thps2-final/FONTTOOLS.cpp)). The format is the same in both games.

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 4 | `NumChars` | Number of glyphs, 10 to 94 in the files |
| 4 | 16 x `NumChars` | | Glyph sizes, see below |
| | 32 | | Palette of 16 colors in the format of the video memory |
| | | | Pixels of all glyphs |

One `FontFileCharacter`:

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 4 | `ImageW` | Width of the image in units of 4 pixels (one 16-bit word) |
| 4 | 4 | `H` | Height of the image in rows |
| 8 | 4 | `Baseline` | Rows from the top of the image to the baseline. It can be more than `H`. |
| 12 | 4 | `W` | Width of the glyph in pixels |

The image of a glyph is `ImageW * 2` bytes for each row and `H` rows, from top to bottom. The low half of a byte is the left pixel. If the image has an odd number of 16-bit words, two bytes follow, so that every glyph starts at a multiple of 4 from the first one. The file ends with the last glyph.

The file does not say which character a glyph is. The order is fixed (`Font::getCharIndex`):

| Glyphs | Characters |
|---|---|
| 0 to 25 | `A` to `Z`. Lower case letters use the same glyphs. |
| 26 to 35 | `0` to `9` |
| 36 to 48 | `?` `!` `:` `.` `,` `-` `%` `+` `'` `#` `/` `$` `_`, each only if the font has that many glyphs. The demo has no `_`. |
| 49 to 58 | Final game only, in this order: `À` `Á`, `Ç`, `È` `É` `Ê`, `Ô`, `Ù` `Ú`, `Œ`, `Ä`, `Ö`, `Ü`, `ß`. Characters without a comma between them share a glyph, and so do capitals and small letters. |

With `CHARMAP_LOWERCASE` the glyphs from 49 on (48 in the demo) are `a` to `z`. In the final game 75 to 84 are then the ten accented glyphs above, and 85 to 93 the small ones in the same order without `ß`. The accented letters have their Windows character codes, for example 0xC0 for `À`.

With `CHARMAP_NUMERIC` the glyphs 0 to 9 are the digits and 10 is `:`. The code that loads a font chooses the map.

### How the game reads it

`FontManager::LoadFont` in [FONTTOOLS.cpp](../src/thps2-final/FONTTOOLS.cpp) loads the file and hands it to the constructor `Font::Font`. It sends the palette to video memory as it is, packs each glyph into a texture page and frees the file. It also adds one glyph that is not in the file: a pattern of the colors 1 and 2 in the size of the first glyph. It stands for every character the font does not have.

In a text, a space moves on by the width of the first glyph. A character moves on by `W` and the spacing of the font (4 unless it is changed). Some characters are commands: `[`, `{`, `<`, `|` and `~` choose a color, `]`, `}` and `>` go back to the old one, and `^` does nothing. In the demo a backtick and `&` also go back.

The demo has a second loader for the text in the game, [`Mess_LoadFont`](../src/thps2-comp-demo/MESS.cpp). It reads the same format. The caller gives the spacing, the offset of the shadow and one width for all glyphs, or -1 to keep the widths of the file. The game uses it only for `ingame1.fnt`.

## Sound banks (`.vab`)

A bank has short sounds in Sony's VAB format: a header, programs of up to 16 tones each, and the waveforms.

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 4 | `form` | The bytes `pBAV`. Not checked. |
| 4 | 4 | `ver` | 5 or 7. Not used. |
| 8 | 4 | `id` | Not used. |
| 12 | 4 | `fsize` | Size of the file |
| 18 | 2 | `ps` | Number of programs |
| 20 | 2 | `ts` | Number of tones. Not used. |
| 22 | 2 | `vs` | Number of waveforms. Not used, but see below. |
| 32 | 2,048 | | 128 program records of 16 bytes. Not used. |
| 2,080 | 512 x `ps` | | Tones, 16 for each program, 32 bytes each |
| | 512 | | Sizes of the waveforms, 256 numbers of 2 bytes in units of 8 bytes. The first is for waveform 0, which does not exist, and is 0. |
| | | | Waveforms 1 to `vs`, one after another, in the ADPCM format of the sound hardware |

The fields of a tone (`VagAtr`) that the game uses:

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 4 | 1 | `center` | Note at which the waveform plays at 44,100 Hz |
| 5 | 1 | `shift` | Fine tuning of that note |
| 16 | 2 | `adsr1` | Attack, decay and sustain, for the sound hardware |
| 18 | 2 | `adsr2` | Sustain and release |
| 22 | 2 | `vag` | Number of the waveform |

Tones of a program follow each other directly by program number. The sizes of waveforms 1 to `vs` add up to the end of the file in all 20 banks. The numbers behind them in the table can be left over from something else, and so can tones. Do not follow them: tone 6 of program 4 in the final game's `b1.vab` names waveform 39, but the bank has 30. Even sound 49 of `b1.sfx` uses that tone.

## Sound tables (`.sfx`)

Each bank has a table of the same name that gives its sounds numbers. It is a list of 16-byte records, ended by a word of 0xFFFFFFFF.

| Offset | Size | Meaning |
|---|---|---|
| 0 | 1 | 254 for a looping sound, 0 otherwise |
| 1 | 1 | Program in the bank |
| 2 | 1 | Tone, 0 to 15 |
| 3 | 1 | Note to play |
| 4 | 2 | Distance at which the sound fades out |
| 6 | 2 | Volume. 4,096 is the normal volume. |
| 8 | 4 | Number of the sound (`ESound` in [SFX.h](../src/thps2-final/SFX.h)). The game keeps the low 16 bits, and it can only ask for numbers up to 0x3FFF. |
| 12 | 4 | 0 in all files. Not used. |

The code asks for a sound by its number, never by program and tone. So the same number can be a different sound in each level.

### How the game reads it

Everything is in [SFX.cpp](../src/thps2-final/SFX.cpp).

1. Two banks are loaded at a time. `SFX_Init` loads the common one: `shell.vab` for the menus and `skate2.vab` for a level. `SFX_SpoolInLevelSFX` adds the bank of the level. In the final game [`Skater_GetVab`](../src/thps2-final/SKATERVAB.h) chooses `skate2p.vab` for two players and `skate2g.vab` for a woman skater in place of `skate2.vab`.
2. `SFX_OpenVABFile` loads the bank, takes a block of the 512 KB of sound memory, and sends the waveforms there, rounded up to a multiple of 64 bytes. Then it writes over the table of sizes: each entry becomes the address of its waveform in sound memory, divided by 8. `fsize` becomes the address of the block. The waveforms are dropped from main memory and only the header, the tones and the table stay.
3. `SFX_ParseSFXFile` replaces the last three letters of the bank's name with `SFX` and reads the table into a buffer of 2,048 bytes. Each record becomes three words: the flags with the program and one bit for the tone, the volume with the note, and the distance. There is room for 72 sounds of a bank in the final game and 64 in the demo. The reader does not check this.
4. To play a sound, the game looks for its number in the common bank first, then in the bank of the level. The volume is `volume * record volume / 4096`, times the volume from the options. `SFX_PlayPos` also uses the distance: the sound has its full volume up to one eighth of it, then gets quieter evenly and is silent at the whole distance.
5. `playSFX` starts one of the 24 voices of the sound hardware.

`sf.sfx` and `ware.sfx` are empty, so the sounds of the banks `sf.vab` and `ware.vab` have no numbers.

In a two-player game, the final game plays other sounds for the voice of a woman skater.

## Streamed sound (`COMPILED.XA`)

This file has the music and, in the final game, a background sound for each level. The CD drive decodes and plays it by itself. The game only tells it where to start and which channel to play.

The file is made of raw CD sectors of the XA kind. A file with only 2,048 bytes for each sector is not complete. With 2,336 bytes for each sector:

| Offset | Size | Meaning |
|---|---|---|
| 0 | 1 | File number, 1 |
| 1 | 1 | Channel, 0 to 7 |
| 2 | 1 | Kind of sector, 0x64: sound that is played in real time. The last sector of the demo's file has 0xE4. |
| 3 | 1 | Coding, 1: stereo, 37,800 Hz, 4 bits |
| 4 | 4 | The same four bytes again |
| 8 | 2,304 | Sound: 18 groups of 128 bytes |
| 2,312 | 24 | Not used |

Eight channels are interleaved: sector `n` belongs to channel `n % 8`. The songs are put together in groups of up to eight that start at the same place. The file has no directory. The start of each group and the length of each song are tables in [REDBOOK.cpp](../src/thps2-final/REDBOOK.cpp), in units of 8 sectors (one sector of each channel). The end of a channel after its song is silence.

| Group | Start | Lengths of channels 0 to 7 |
|---|---|---|
| 0 | 0 | 2245, 2112, 1800, 2041, 2055, 1692, 2251, 1802 |
| 1 | 2251 | 2251, 2250, 2251, five unused |
| 2 | 4502 | 3748, 4072, 3862, 4301, 2765, 3088, 3052, 4402 |
| 3 | 8904 | 3914, 3337, 3934, 2877, 3938, 4340, 2635, one unused |

- Groups 0 and 1 are the background sounds of the levels, in the order of the level numbers (`ELevel` in [GLEVEL.h](../src/thps2-final/GLEVEL.h)). The game plays them when the music is off. Level `n` uses group `n / 8` and channel `n % 8`.
- Groups 2 and 3 are the 15 songs.

The demo has one group at 0 with two songs, 2,251 and 2,250 units long.

### How the game reads it

1. `Redbook_XAInit` looks for `\COMPILED.XA;1` and keeps its first sector.
2. `Redbook_XAPlay` takes a group and a channel, sets the drive to double speed with XA sound and to the file number 1 and the channel, and seeks to the start of the group.
3. `Redbook_XASeek` waits until the drive is within 16 sectors of the start, then lets it read.
4. `Redbook_XAUpdate` compares the place of the drive with the end of the song, which is 131 sectors before the end in the table. There it starts the next song. The background sound of a level starts again.

## Movies (`.STR`)

A movie is a file of raw CD sectors in which the sectors of the picture and of the sound take turns. With 2,336 bytes for each sector, the first 8 bytes are the same as in `COMPILED.XA`.

| Third byte | Sector |
|---|---|
| 0x48 | Picture |
| 0x64 | Sound, played by the drive. 0xE4 in the last sector of a file of the demo. |
| 0x08 | Picture, in the previews of the levels. They have no sound. |
| 0x89 | The last picture sector of a preview. It belongs to the last frame. |
| 0x00 | Filler near the end of the file |

File and channel are both 1, in the previews both 0. The sound depends on the movie:

| Movies | Sound sectors | Coding |
|---|---|---|
| `ATVILOGO.STR`, movies of the skaters and falls | every 32nd | 4: mono, 18,900 Hz |
| `INTRO.STR`, `LOGO.STR` of the final game, `MS.STR`, `OD.STR`, `PC.STR`, `SM.STR` | every 8th | 1: stereo, 37,800 Hz |
| `LOGO.STR` of the demo | every 16th | 0: mono, 37,800 Hz |

A picture sector has 2,048 bytes behind the first 8: a header of 32 bytes (`StHEADER`) and 2,016 bytes of a frame.

| Offset | Size | Name | Meaning |
|---|---|---|---|
| 0 | 2 | `id` | 0x0160 |
| 2 | 2 | `type` | 0x8001 |
| 4 | 2 | `secCount` | Number of this sector in the frame, from 0 |
| 6 | 2 | `nSectors` | Sectors of the frame, 5 to 10 |
| 8 | 4 | `frameCount` | Number of the frame, from 1 |
| 12 | 4 | `frameSize` | Size of the frame in bytes |
| 16 | 2 | `width` | Width in pixels |
| 18 | 2 | `height` | Height in pixels |
| 20 | 12 | | Not used by the game |

Put the parts of a frame together to get its data. The file has no frame rate. The drive reads 150 sectors in a second, and with the length of the files that makes 15 frames in a second, 30 for the previews and 20 for the demo's `LOGO.STR`.

### Frames

| Offset | Size | Meaning |
|---|---|---|
| 0 | 2 | Size of the decoded data in 32-bit words |
| 2 | 2 | 0x3800. Goes to the decoder with the size. |
| 4 | 2 | Quantizer scale in the low 6 bits |
| 6 | 2 | Version, 2 or 3. All movies on both discs have version 2. |
| 8 | | Bits, in 16-bit words. The highest bit of a word comes first. |

The picture is made of macroblocks of 16 x 16 pixels. They go down a column first, then on to the next column to the right. Each one has six blocks of 8 x 8 values: Cr, Cb and four of Y. The code turns the bits into 16-bit words for the picture decoder of the console (the MDEC).

- A block starts with a value of 10 bits (its average, signed). With the quantizer scale above it, it is the first word.
- Then follow codes, each a number of zeros and a level. The word is `zeros << 10 | level`, with 10 bits for the level.
- The code `10` ends the block. The word is 0xFE00.
- In version 2, 0x1FF in place of the first value ends the frame. The rest of the decoded data is filled with 0xFE00.

The codes, where `s` is the sign of the level (1 is negative):

| Code | Zeros, level |
|---|---|
| `11s` | 0, 1 |
| `011s` | 1, 1 |
| `0100s` | 0, 2 |
| `0101s` | 2, 1 |
| `00101s`, `00110s`, `00111s` | 0, 3 / 4, 1 / 3, 1 |
| `00100` + 3 bits + `s` | table |
| 3, 4 or 6 to 11 zeros, `1`, some bits, `s` | table |
| `000001` + 6 bits + 10 bits | The zeros and the signed level as they are |

The table is `VlcRunLevelTable` in [VLC_BIT.S](../src/thps2-final/VLC_BIT.S). It lists zeros and level in the order of the bits behind each prefix. These are 2 bits for the prefixes `0001` and `00001`, 3 bits for `0000001`, and 4 bits for the longer ones.

In version 3 the first value of a block is a difference from the last block of its kind (Cr, Cb or Y), divided by 4. The three last values start at 0 in each frame. A code gives the number of its bits, then the bits follow. If the highest of them is 0, the difference is negative: subtract `2^bits - 1`.

| Bits | Cr, Cb | Y |
|---|---|---|
| 0 | `00` | `100` |
| 1 | `01` | `00` |
| 2 | `10` | `01` |
| 3 | `110` | `101` |
| 4 | `1110` | `110` |
| each more | one more `1` in front | one more `1` in front |

Ten ones in place of a macroblock end the frame.

### How the game reads it

The code is in [GAMEFMV.cpp](../src/thps2-final/GAMEFMV.cpp).

1. The table `movieDetails` lists every movie with its size, last frame, color depth and buffer size. The game takes the size of the picture from there and not from the file. `GameFMV_Init` of the final game looks up the first sector of each file once.
2. `strInit` sets up a ring buffer of 48 sectors and starts to read at double speed. The library puts the frames together from their sectors.
3. `strNext` takes the next complete frame. From the last frame in the table on, the movie ends or starts again. This number is a few frames before the end of the file.
4. `strNextVlc` calls `DecDCTvlc3` to turn the bits into words for the MDEC. The table of codes is kept in the scratchpad.
5. The MDEC decodes columns 16 pixels wide. `strCallback` sends each one to video memory when it is done.

| Movies | Size | Colors |
|---|---|---|
| Logos, intro, skaters | 320 x 240 | 24-bit |
| `LOGO.STR` | 320 x 192, in the demo 320 x 144 | 24-bit |
| Previews of the levels | 176 x 48 | 16-bit |

The previews play in a box of the level menu and start again after 450 frames. The demo's table also names movies that are not on its disc. The final game's table names `STATIC.STR`, which is not on its disc either.

## Not known

- What `accept.bmp`, the only picture with 24 bits, was for.
- What the banks `sf.vab` and `ware.vab` were for.
