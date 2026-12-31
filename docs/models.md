# Models and textures (`.psx`)

A `.psx` file holds a set of 3D models, the places where they stand, and the textures they use. Levels, skaters, cars, pickups, the sprites of the panel and the pieces of the park editor all use this one format. Animation data in these files is described in [animations.md](animations.md).

Numbers are little-endian. The two games use the same file layout. The differences in how they read it are listed at the end.

## Which files there are

| File name | Contents |
| --- | --- |
| `sk<level>.psx` | Level geometry with a collision grid. Most of these files name their textures but do not hold them. `skb1.psx` and `skb2.psx` hold them. |
| `sk<level>_2.psx`, `_h.psx` | Variants of the same level with fewer items and faces. |
| `sk<level>_o.psx`, `_o2.psx` | Objects of the level. Some hold their textures, others use those of the library. |
| `sk<level>_l.psx`, `_l2.psx` | Texture libraries: textures and palettes, no items and no models. |
| `sked<n>.psx`, `sked<n>_w<1-5>.psx`, `sked<n>_l.psx` | Park editor: pieces, outer walls for each park size, texture library. The demo has one file of walls for each editor file (`sked1_w.psx`) and no library. Its files hold their textures. |
| `hawk2.psx`, `hawk2_l.psx` and so on | A skater's costume. For skaters `_l` is the smaller model used when two players skate, not a library. The names are in [`Stats`](../src/thps2-final/STATS.cpp). |
| `c_*.psx` | Cars and other moving things. |
| `bits.psx` | Sprites only. |
| `items.psx`, `skmedals.psx`, `globe.psx` and so on | Single models for the game and the menus. |

The files of a level are named in the level's trigger script. The commands `SPOOLIN`, `SPOOLENV` and `SPOOLOUT` in [TRIG.cpp](../src/thps2-final/TRIG.cpp) load a file, load a file as part of the level, and remove a file.

## File layout

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | `CFILE_VERSION` | `0x00020004` in every file. The loader does not check it. |
| 4 | 4 | `CFILE_PACKETSOFFSET` | File offset of the packets. |
| 8 | 4 | `CFILE_NUMITEMS` | Number of items. |
| 12 | 36 each | items | See [Items](#items). |
| | 4 | | Number of models. |
| | 4 each | | File offset of each model. |
| | | models | One after the other, with no gaps. The last one ends at the packets. |
| packets offset | | packets | See [Packets](#packets). They end with the word `0xFFFFFFFF`. |
| | 4 each | | Checksum of each model's name. |
| | 4 | | Number of texture checksums. |
| | 4 each | | Checksum of each texture that the file uses. |
| | 4 | | Number of 16-color palettes. |
| | 36 each | | Checksum, then 16 colors of 2 bytes. |
| | 4 | | Number of 256-color palettes. |
| | 516 each | | Checksum, then 256 colors of 2 bytes. |
| | 4 | | Number of texture images. |
| | 4 each | | File offset of each image. |
| | | images | See [Textures](#textures). |

Checksums stand in for names everywhere. The game never computes them from a name. The names of a skater's parts are in its [`.psh` file](animations.md#psh-files), and they show how the checksum of a model is made: it is the usual CRC-32 (polynomial `0xEDB88320`, start value `0xFFFFFFFF`) of the name in lower case, without the inversion at the end. `hawk_pelvis` gives `0x8ADB8442`. This is not the checksum that `CD.HED` uses. Only 7 of the 110 models in `sk2def.psx` do not fit.

## Items

An item places a model in the world (`Item` in [SCENE.h](../src/thps2-final/SCENE.h)).

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | `Flags` | 0, or `0x2000` (`ITEMFLAGS_IGNOREDPQ`: no fog). The other flags are set while the game runs. |
| 2 | 2 | `Inquiry` | 0 in every file. |
| 4 | 12 | `Position` | X, Y, Z as signed 32-bit numbers with 12 fraction bits. |
| 16 | 6 | `Angles` | X, Y, Z. 4096 is a full turn. 0 in every file. |
| 22 | 2 | `Model` | Index of the model. |
| 24 | 1 | `Frame` | First depth push, signed. See below. |
| 25 | 1 | `TintIndex` | Third depth push, signed. |
| 26 | 1 | `Anim` | Second depth push, signed. |
| 27 | 1 | `Region` | 0. The loader writes the number of the region here. |
| 28 | 4 | `NextItem` | 0. The loader writes a pointer to the next item here. |
| 32 | 4 | `RGB` | Color for an item with `ITEMFLAGS_RGB`. In the files it is the same leftover number for all items. |

Positive Y points down.

`Frame`, `Anim` and `TintIndex` have these names because moving objects use the bytes that way. For items of a level they are three depth pushes. The renderer multiplies them by 32 and adds the result to the depth of the faces that ask for a push. A positive push moves a face away from the camera, so it is drawn earlier and other faces cover it. This decides which of two surfaces in the same place is on top.

## Models

`SModel` in [MODELDATA.h](../src/thps2-final/MODELDATA.h). The flags are in [SMODEL.h](../src/thps2-final/SMODEL.h).

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | `Flags` | See below. |
| 2 | 2 | `NumVertices` | At most 256, because a face has one byte for each vertex number. |
| 4 | 2 | `NumNormals` | |
| 6 | 2 | `NumFaces` | |
| 8 | 4 | `Radius` | Radius of the model around its origin, in world units with 12 fraction bits. |
| 12 | 12 | `Box` | Six signed 16-bit numbers in whole world units: X max, X min, Y max, Y min, Z max, Z min. |
| 24 | 2 | `zMax` | Distance at which the next level of detail takes over, signed. |
| 26 | 2 | `NextLOD` | Index of the coarser model, or `0xFFFF`. |
| 28 | 8 each | vertices | |
| | 8 each | normals | |
| | varies | faces | |

Flags found in the files:

| Bit | Meaning |
| --- | --- |
| `0x02` | `MODELFLAGS_SHATTERABLE`. The item only shatters as a whole, when the damage is forced. |
| `0x08` | `MODELFLAGS_NEWBOX`. Set on every model of both games. Nothing tests it. |
| `0x80` | Not known. |

The loader adds these from the faces: `0x04` a face is lit, `0x10` no face can be collided with, `0x20` no face is drawn, `0x40` a face can be cut up, `0x100` the model has a sprite.

### Level of detail

`M3d_Render` starts at the item's model. While the item is farther away than `zMax` it goes on to `NextLOD`. The distance is the depth of the item's position along the camera's view. If there is no next model, the item is not drawn. `-1` stands for the default distance, 6000. No file uses it. Other negative values are a part of the fog distance: the limit is `-zMax * DpqMax / 1024`, after the camera's zoom is applied to `zMax`.

The loader counts the models whose `NextLOD` is `0xFFFF`. For a skater or a car this is the number of parts that are drawn, starting with model 0.

### Vertices

Four signed 16-bit numbers: X, Y, Z and flags. In levels and simple objects the coordinates are whole world units. In files with an animation packet they have 4 fraction bits, so 16 is one world unit. `Radius` and `Box` stay in world units there, and they include shared vertices.

| Flag | Name | Meaning |
| --- | --- | --- |
| 0 | | Normal vertex. |
| `0x01` | `VERTEXFLAGS_STITCH` | Normal vertex that other parts share. |
| `0x02` | `VERTEXFLAGS_GHOST` | The vertex is a shared one of an earlier part. X and Z are 0. **Y is its number**, counted over all `0x01` vertices of the file in order. |
| `0x10` | `VERTEXFLAGS_ALWAYSFACING` | Corner of a sprite. |

Shared vertices close the joints between the parts of a skater. The vertex keeps the place it got when its own part was drawn.

A sprite vertex moves so that the sprite always faces the camera. X and Y are the numbers of two normal vertices, times 8. They are the ends of the sprite's middle line. The corner lies beside the vertex that X names, at right angles to the line as it appears on the screen. Z is its distance from that vertex in world units. Looking along the line from vertex X to vertex Y, a positive Z is on the right. So two corners name the lower vertex first, and the other two the upper one. Sprite vertices come after all other vertices of a model. This only works for an item that is not turned or scaled.

### Normals

Four signed 16-bit numbers: X, Y, Z and 0. A length of 4096 is 1.

- If `NumNormals` is `NumFaces`, there is one normal for each face, in order. Level files and simple objects use this.
- If `NumNormals` is `NumVertices + NumFaces`, the normals of the vertices come first and those of the faces after them. Animated models use this, except for some cars and other things without lit corners.

### Faces

The first 16 bytes are the same for all faces (`SFace` in [M3DFACE.h](../src/thps2-final/M3DFACE.h)).

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | `Flags` | See below. |
| 2 | 2 | `bytes` | Size of the face in bytes, with this header. |
| 4 | 4 | `vertexIndices` | Four vertex numbers. For a triangle the fourth has no meaning in the file. |
| 8 | 4 | `color` | Red, green, blue and a byte that the loader sets to 0, or four numbers of colors in the color table (flag `0x0800`). |
| 12 | 2 | `normal` | Number of the face's normal. |
| 14 | 2 | `surfaceFlags` | See [Surface flags](#surface-flags). |

Then, if the flags ask for them, in this order:

| Size | When | Meaning |
| --- | --- | --- |
| 4 | `0x01` | Number of the texture in the file's list of texture checksums. |
| 8 | `0x01` | U and V of the four corners, one byte each: u0 v0 u1 v1 u2 v2 u3 v3. In texels from the top left of the texture. |
| 4 | `0x20` | 0. The loader writes the texture window here. |
| 8 | `0x04` and `0x08` | 0 in every file. No use was found in the code. |

A quad consists of the triangles 0 1 2 and 1 2 3. The front is the side from which corners 0, 1, 2 go clockwise on the screen.

Face flags:

| Bit | Meaning |
| --- | --- |
| `0x0001` | Has a texture. |
| `0x0002` | The texture data is in the form above. Set on every textured face and on no other. |
| `0x0004` | Lit by the lights, using the face's normal. |
| `0x0008` | With `0x0004`: lit at each corner, using the normals of the vertices. |
| `0x0010` | Triangle. |
| `0x0020` | The texture repeats over the face. |
| `0x0040` | Semi-transparent. |
| `0x0080`, `0x0100` | Together a number from 0 to 3, the blend mode of the graphics chip: 0 half of both, 1 add, 2 subtract, 3 add a quarter. |
| `0x0200` | Both sides are drawn. No file sets it. |
| `0x0400` | When the face is cut up, each piece gets its own depth. |
| `0x0800` | `color` holds four numbers of colors in the color table, one for each corner. |
| `0x1000` | The face may be cut up when it is large on the screen or close to the camera, up to 7 by 7 pieces. Other faces that come too close are left out. |
| `0x2000`, `0x4000` | Depth push. `0x2000` uses the item's `Frame`, `0x4000` uses `Anim`, both use `TintIndex`. In the demo both use `Frame`. |

**A face with `0x0080` and without `0x0040` is invisible.** It exists only for collisions and triggers. The loader turns `0x0080` around on faces without `0x0040`. After that a face with neither bit is the invisible one.

A color part of 128 leaves the texture as it is (`NeutralColor` is `0x808080`).

### Surface flags

| Bit | Name | Meaning |
| --- | --- | --- |
| `0x0001` | `FU_NONCOLLIDABLE` | Not solid. A line only finds it if it is also a trigger zone and the caller asks for those. |
| `0x0002` | `FU_TRIGGERZONE` | Going through it runs a trigger. |
| `0x0004` | `FU_NOCEILING` | In a park made in the editor, the search for something above the skater goes through it. Final game only. |
| `0x0008` | `FU_SHATTERABLE` | Glass that breaks. |
| `0x0010` | `FU_CAMCOLLIDE` | The camera collides with it. |
| `0x0020` | `FU_BADDYCOLLIDE` | Left out of collision checks, except those that ask for it. When the skater jumps from such a face, he can stick to faces with `0x0040`. |
| `0x0040` | `FU_BULLETSMISS` | Lines of sight go through it. For the skater it is air: he does not skate on it like on ground, but can follow it upward out of a ramp (`HitAirPoly` in [PHYSICS.cpp](../src/thps2-final/PHYSICS.cpp)). |
| `0x0080` | `FU_NONWALLRIDE` | No wall ride. |
| `0x0100` | `FU_NONSKATEABLE` | Cannot be skated on. |
| `0x1E00` | `FU_TERRAIN` | Kind of ground, 0 to 15, for sounds and dust: 0 concrete, 1 tiles, 2 wood, 3 dirt, 4 asphalt, 5 grass, 6 water, 7 fence, 8 brick, 9 metal posts, 12 metal, 13 rough ground, 14 gravel, 15 sidewalk. The names are a best guess and stand in [M3DFACE.h](../src/thps2-final/M3DFACE.h). 10 and 11 have none. |

Bits 13 to 15 are 0 in every file.

## Packets

Each packet is a type (4 bytes), the number of data bytes (4 bytes, always a multiple of 4) and the data. `PSXPacketType` in [PSXFILE.h](../src/thps2-final/PSXFILE.h) has the types. Others are skipped.

| Type | Data |
| --- | --- |
| 6 | Moving textures |
| 7 | Pulsing colors |
| 10 | Collision grid |
| `0x2A`, `0x2C` | Animations, see [animations.md](animations.md) |
| `0x45` | Sprite animations |
| `"HIER"` | Hierarchy, see [animations.md](animations.md) |
| `"RGBs"` | Color table |

### `"RGBs"`: color table

Red, green, blue and 0 for each color. At most 256 colors, because a face has one byte for each number.

### 7: pulsing colors

Records until the end of the packet (`SColourPulseInfo` in [M3D.cpp](../src/thps2-final/M3D.cpp)).

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | `VertexColourIndex` | Entry of the color table that changes. |
| 1 | 1 | `ListLen` | Number of keys. |
| 2 | 1 | `ListPos` | Current key, 0 at the start. |
| 3 | 1 | `t` | Vertical blanks since that key. The file gives the starting value. |
| 4 | 4 each | `RGBs` | Red, green, blue, and vertical blanks until the next key. |

The color goes in a straight line from key to key and starts again after the last one. The game only does this for the level files, the level's file of objects and `items.psx`.

### 6: moving textures

The game calls them wibbly textures (`STexWibItemInfo` in [WIBBLETABLES.h](../src/thps2-final/WIBBLETABLES.h)). It moves them in the same files whose colors pulse. The packets in `c_bull.psx` and `c_taxi.psx` have no effect. Each record moves the texture on all faces of one item. A record with `ItemOffset` 0 ends the list. It has the full 16 bytes in the files, all 0.

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | `ItemOffset` | File offset of the item. |
| 4 | 2 | `uVel` | Speed of U, signed. |
| 6 | 2 | `vVel` | Speed of V, signed. |
| 8 | 4 | `Frequency` | Speed of the wave, signed. |
| 12 | 2 | `NumFaces` | Number of faces of the model. |
| 14 | 1 | `ZeroUAmplitudes` | 0. Set by the loader if no corner has a U wave worth drawing. |
| 15 | 1 | `ZeroVAmplitudes` | The same for V. |
| 16 | 16 each | faces | For each of the four corners: u, v, wave of U, wave of V. |

The u and v are the same as in the face. In a wave byte the high 4 bits are the amplitude and the low 4 bits the phase.

With `n` as the number of vertical blanks so far, a coordinate in 1/256 texel is

```
u * 256 + ((n * uVel) >> 4) + table[amplitude][((n * Frequency >> 10) + phase * 4) & 63]
```

`table` is one turn of a sine in 64 steps, scaled by the amplitude, which is in texels. All these faces repeat their texture. The code shifts the four corners by the size of the texture until they all lie in the same range of 256 texels.

### 10: collision grid

| Offset | Size | Meaning |
| --- | --- | --- |
| 0 | 16 | X min, Z min, X max, Z max, signed with 12 fraction bits. |
| 16 | 2 | Number of cells in X. 20 in every file. |
| 18 | 2 | Number of cells in Z. 20 in every file. |
| 20 | varies | Cells, X first, then Z. |

The cells are square. Their side is the size of the grid in X divided by the number of cells in X. Each cell is two words that the game skips (0), the number of items, the index of each item that touches the cell, and a word 0.

### `0x45`: sprite animations

Only `bits.psx` has it. The data starts with the number of animations. Each animation is a name of 8 characters, the number of frames (4 bytes) and the frames (`SAnimFrame` in [SANIMFRAME.h](../src/thps2-final/SANIMFRAME.h)).

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 1 | `OffX` | Offset on the screen, signed. |
| 1 | 1 | `OffY` | The same for Y. |
| 2 | 1 | `Width` | |
| 3 | 1 | `Height` | |
| 4 | 4 | `pTexture` | Number of the texture. The loader puts a pointer here. |

[`Spool_FindAnim`](../src/thps2-final/SPOOL.cpp) finds an animation by name. Upper and lower case are the same.

## Textures

`PSXTexture` in [SPOOL.cpp](../src/thps2-final/SPOOL.cpp).

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | `Flags` | 1 for a texture that can repeat. |
| 4 | 4 | `NumColors` | 16 or 256. |
| 8 | 4 | `PaletteChecksum` | The palette, which is always in the same file. |
| 12 | 4 | `TextureIndex` | Number in the list of texture checksums. |
| 16 | 2 | `Width` | In pixels, at most 256. |
| 18 | 2 | `Height` | In pixels, at most 256. |
| 20 | | `Pixels` | |

- **256 colors:** one byte for each pixel. A row is filled up to an even number of bytes.
- **16 colors:** two pixels in a byte, the left one in the low 4 bits. A row is filled up to a multiple of 4 pixels.

A few images are followed by 2 unused bytes, so that the next one starts at a multiple of 4.

A repeating texture has sides that are powers of 2, because the graphics chip repeats it with a texture window.

A palette color has 5 bits each for red (lowest), green and blue. `0x7C1F`, a full magenta, is transparent. Bit 15 is the semi-transparency bit of the console. It is 0 in all but a few palettes, and the loader sets it itself.

## How the game reads it

1. [`Spool_PSX`](../src/thps2-final/SPOOL.cpp) returns the region that already holds the file, or puts the name in a queue of 20 files. A region is a loaded file. The final game has 20 of them and the demo 40.
2. `Spool_Continue` runs the queue: open the file, wait until it is in memory, call `ProcessNewPSX`. `Spool_Sync` does the same until the queue is empty.
3. `ProcessNewPSX` works on the file in place:
   - It turns the model offsets into pointers.
   - It replaces each texture checksum with a pointer to a `Texture` record. The records are shared between all files. If there is none for the checksum yet, it makes one that has no image.
   - It replaces the texture number in each face with that pointer.
   - It removes textures and palettes that no file uses any more.
   - It loads the palettes with [`Pal_LoadPalette`](../src/thps2-final/PAL.cpp). Transparent colors become 0. Bit 15 is set in every color of a palette without a transparent one. Otherwise it is set in black, which would not be drawn as 0, and in the colors after the first transparent one. The first transparent color then changes places with color 0.
   - `Spool_LoadTexturesToVRAM` copies each image to video memory, if its texture has none yet. It first changes the pixels to fit a moved transparent color.
   - It cuts the palettes and images off the end of the file in memory, unless the caller asked to keep them.
4. [`M3dInit_ParsePSX`](../src/thps2-final/M3DINIT.cpp) prepares the models:
   - It fills in `NextItem` and `Region` of the items, and copies the invisible and noncollidable flags to them.
   - It turns the number in a ghost vertex into an offset (X = Y * 8, Y = 0).
   - It multiplies normal numbers by 8 and repeats the third corner of a triangle.
   - It adds the place of the texture in video memory to U and V, and writes the palette and texture page between them. For a repeating face it writes the texture window instead of moving U and V.
   - It marks the file for a faster way of drawing. For this, the vertices of each model and the shared vertices of the file up to its end must not be more than 100 together.
5. `ProcessNewPSX` goes through the packets and keeps a pointer to each. [`M3dZone_SetZone`](../src/thps2-final/M3DZONE.cpp) replaces the item numbers in the grid with pointers. The grid can have at most 20 by 20 cells. There is room for one grid only, that of the first of the two level files that can be loaded.

A level file has texture checksums but no images. Its library must therefore be loaded first. The level then finds the records by their checksums.

While the game runs, [`M3d_Render`](../src/thps2-final/M3D.cpp) draws a list of items. It leaves out items whose sphere is outside the view, picks the level of detail, and hands the faces to [M3DASM.S](../src/thps2-final/M3DASM.S). `M3d_RenderSetup` updates the pulsing colors for each picture. The moving textures follow there or in `M3d_Render`, before their items are drawn. [`M3dZone_LineToItem`](../src/thps2-final/M3DZONE.cpp) finds what a line hits: it walks through the grid cells along the line and tests the faces of their items in [M3DCOLIJ.cpp](../src/thps2-final/M3DCOLIJ.cpp).

The park editor builds a region with the same layout in memory from the pieces of a park ([LEVELGEN.cpp](../src/thps2-final/LEVELGEN.cpp)).

## Demo and final game

- The final game adds a number to the texture and palette checksums of each player's skater (`Spool_ModifyChecksums`), so that two players can have the same skater with different textures. The demo does not.
- The demo has no third depth push. A face with both push flags uses `Frame`.
- The final game makes every magenta color of a palette transparent. The demo only does this for the first one.
- The final game uses the faster way of drawing only when no model is lit. The demo does not look at that.
- The demo can draw models with reflections. The final game no longer can. No file sets the model flag for it.
- The final game leaves out the waves of a record along U or V if all their amplitudes are below 2. In the demo the limit is 6.
- With the smooth cheat, the final game makes all colors of the skaters' palettes gray.
- With the big head cheat, the loader of the demo makes the vertices of the head larger.
- The final disc has a file `skbul_o2.psx` of 16 bytes. It has a header without items or models and no packets, checksums or end mark. No level script names it.

## Not known

- The meaning of model flag `0x80`. Ten models of the final game have it, in `skdown.psx`, `skdown_h.psx` and `skschl.psx`.
- What the 8 zero bytes at the end of faces that are lit at the corners were for.
- The two zero words at the start of each grid cell.
- How the checksums of textures and palettes are made.
- Most kinds of ground.
