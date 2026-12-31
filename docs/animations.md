# Animations and hierarchies (`.psx`, `.psh`)

Skaters, cars and other things made of parts are moved by animations in packets of a `.psx` file. Skater files and the skaters' animation files also have a text file of the same name that ends in `.psh`. It has the names of the parts. The models themselves and the layout of a `.psx` file are described in [models.md](models.md).

Numbers are little-endian. The format is the same in both games.

## Which files there are

| File | Contents |
| --- | --- |
| `sk2anim.psx` | All animations of the skaters in play. 218 in the final game, 147 in the demo. Compressed. |
| `anims_fe.psx` | Final game: 4 animations for the menus, of which the game keeps the first 3. Compressed. |
| `anims_cs.psx` | Demo: 1 animation for the menus. Compressed. |
| `hawk2.psx` and so on | Models of a skater. The file also has one short animation, which the game throws away. It has 1 or 2 frames, or 29 in the demo's files for Hawk. |
| `sk2def.psx`, `sk2def_l.psx` | The parts for skaters that the player builds. 110 models in the final game, 93 in the demo. |
| `c_*.psx` | Cars and other moving things with their own animation. `c_bull.psx` is compressed, the others are not. |

All these files have one item for each model. Model numbers are part numbers. The items can be in another order, so go by the `Model` of the item. A skater has 19 parts: 16 for the body, then usually the board, the front wheel and the back wheel. The order is not the same in all files, so the game matches the parts by name.

## Units

A position in an animation has 4 fraction bits: 16 is one world unit. The vertices of these models have the same scale. An angle of 4096 is a full turn. A matrix element of 4096 is 1. Positive Y points down.

## Hierarchy packet (`"HIER"`)

One 16-bit number for each part: the number of its parent. The packet is filled up with a 0 if the number of parts is odd.

A root is its own parent. Files with a compressed animation have exactly one root, and the code that unpacks them needs it to be so. Most skater files have two, the pelvis and the board.

Only compressed animations use the hierarchy.

## Animation packets

Type `0x2A` holds matrices and type `0x2C` holds compressed streams. A file has one of them at most. Both start the same way (`AnimFileHeader` and `AnimFileEntry` in [PSXFILE.h](../src/thps2-final/PSXFILE.h)).

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | `AnimFile_NumAnims` | Number of animations. |
| 4 | 8 each | entries | See below. |
| | | data | The animations, one after the other, without gaps. After the last stream up to 3 bytes fill the packet up to a multiple of 4. |

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 4 | `AnimEntry_DataOffset` | Start of the data, counted from the number of animations. |
| 4 | 4 | `AnimEntry_FrameInfo` | `0x2C`: the number of frames. `0x2A`: the number of frames in the low 16 bits, the key gap in the high 16 bits. |

Playback keeps the number of frames in one byte, so 255 is the most it can play. The longest animation on the discs has 123 frames.

### `0x2A`: matrices

For each stored frame there is one matrix for each part, in order (`SMatrix` in [SCENE.h](../src/thps2-final/SCENE.h)).

| Offset | Size | Name | Meaning |
| --- | --- | --- | --- |
| 0 | 18 | `m` | 3 by 3 signed 16-bit numbers, row by row. |
| 18 | 6 | `t` | X, Y and Z of the part. |

The matrices are for the whole object. They are not relative to the parent.

The key gap is the number of frames between two stored ones. With a gap of 0 every frame is stored, and this is so in all files on both discs. Otherwise the stored frames are number 0, gap + 1, 2 * (gap + 1) and so on.

### `0x2C`: compressed streams

For each part in order there are six streams, one after the other:

| Stream | Name | Meaning |
| --- | --- | --- |
| 1 to 3 | `vx`, `vy`, `vz` | Angles of the part. |
| 4 to 6 | `px`, `py`, `pz` | Position of the part's origin. For a root it is relative to the object, for others it is relative to the parent and turns with it. |

A stream holds one value for each frame. It starts at any byte. The first byte has the type in its low 4 bits, and the key interval minus 1 in its high 4 bits.

| Type | Data after the first byte |
| --- | --- |
| 0 | All keys as signed 16-bit numbers. |
| 1 to 13 | The first key as a signed 16-bit number. Then the difference from key to key as signed numbers of type + 1 bits. The highest bit comes first. The last byte is filled up with 0. |
| 14 | One signed 16-bit number for all frames. |
| 15 | Nothing. All values are 0. |

With `n` frames and the interval `i`, there is a key at frame 0 and then after every `i` frames, `(n - 1) / i` times. If frames are left over, one more key stands at the last frame.

The values between two keys go in equal steps. The step is the difference divided by the number of frames, cut to a whole number toward zero. The key itself is exact, so any rest is made up in the last step.

A stream for 6 frames with the first byte `0x31` has type 1 (differences of 2 bits) and interval 4. Its keys are at the frames 0, 4 and 5, so the first key is followed by 2 differences in one byte.

### From angles to a pose

The rotation of a part is `Ry * Rx * Rz`: it turns about Z first, then X, then Y. **The angles are for the whole object, not relative to the parent.** Only the position depends on the parent:

```
rotation    = matrix(vx, vy, vz)
translation = parent.rotation * (px, py, pz) + parent.translation
```

For a root the translation is `(px, py, pz)`.

## `.psh` files

A `.psh` file is a C header with the name and number of each part of a model file. The game does not compile it. It loads the file from the disc and reads it as text.

```
#define HAWK2PART_HAWK_PELVIS			0
//   parent: Scene Root
```

The name is built from the file name, `PART_`, the name of the skater or of the set of clothes, `_`, and the name of the part. The lines are in the order of the model numbers. The number and the comment have no effect.

[`Spool_LoadPSH`](../src/thps2-final/SPOOL.cpp) does this:

1. It makes the whole text lower case.
2. It searches for the file name followed by `part_`.
3. The text up to the next `_` is the name of the set, `hawk` here.
4. The text after it, up to the next white space, is the name of the part, `pelvis` here.
5. It goes on with the next line. The first name found is part 0, the next one part 1 and so on.

The names of the parts stay in the loaded text, so the caller frees it when it no longer needs them.

[`CSuper::CalculateAnimOrder`](../src/thps2-final/OB.cpp) takes the names from the skater's file and those from the file of the animations: `sk2anim.psh` in play, `anims_fe.psh` in the menus where a skater is chosen. Both have the parts in the same order. For each model it finds the first animation part with the same name and stores the number in `mAnimOrder`. The skater's own order of the parts then no longer matters.

Skaters that the player builds use `sk2def.psh` and `sk2def_l.psh` ([CREATE.cpp](../src/thps2-final/CREATE.cpp)). There the name of the set tells different heads or clothes for the same part apart. `BuildAnimOrderTable` matches these parts with `anims_fe.psh`. It takes the last animation part whose name contains the name of the model's part.

## How the game reads it

1. `ProcessNewPSX` in [SPOOL.cpp](../src/thps2-final/SPOOL.cpp) loads the file and keeps pointers to the animation and hierarchy packets (`pAnimFile`, `pHierarchy`). It does not change the data.
2. `Spool_GetReducedAnim` loads an animation file and calls `Spool_StripModel`. This removes the models and textures and keeps only the animations on a list. The others stay in the table with offset 0 and 0 frames, so the numbers do not change. The list for play is `DefaultAnimations`, which also gets the moves of the chosen skaters. The list for the menus is `FrontEndAnimations`. The table can have at most 512 entries.
3. `Spool_GetReducedSkater` loads a skater and calls `Spool_StripAnim`. This removes all packets except the color table, with the skater's own animation and hierarchy. The skater then gets the pointers of `sk2anim` (`Front_PatchAnimRegion` in [FRONT.cpp](../src/thps2-final/FRONT.cpp)).
4. [`SetSkater`](../src/thps2-final/MAIN.cpp) reads the two `.psh` files and matches the parts.
5. `CSuper::RunAnim` and `CSuper::CycleAnim` in [OB.cpp](../src/thps2-final/OB.cpp) start an animation. `RunAnim` plays animation 46 if the number is not in the table. `CSuper::UpdateFrame` moves the current frame forward. Its clock has 16 fraction bits, but only whole frames are shown.
6. [`Decomp_GetAnimTransform`](../src/thps2-final/DECOMP.cpp) returns one matrix for each part for the current frame:
   - `0x2A` without a key gap: a pointer into the file.
   - `0x2A` with a key gap: `M3dUtils_InBetween` computes the matrices into `TweenBuffer`.
   - `0x2C`: see below.
7. `RenderSuperItem` in [M3D.cpp](../src/thps2-final/M3D.cpp) draws the parts in the order of the models. It joins the matrix of the part, chosen with `mAnimOrder`, to that of the object. A skater who rides the other way around is mirrored by turning around the sign of the X axis. Shared vertices of parts drawn before are used again, which closes the joints.

### Unpacking a compressed animation

On first use the object gets a buffer for one matrix per part, followed by 12 bytes (`SEulerPivot`) per part for each frame of the longest animation. It also gets a list of the parts in which parents come before their children.

When the animation changes, `DecompressStream` unpacks all frames of it at once. When only the frame changes, the game computes the matrices again from the unpacked angles and positions. There is no blending between two animations here.

### In-between frames

[`M3dUtils_InterpolateVectors`](../src/thps2-final/M3DUTILS.cpp) blends the rows of the two stored matrices around the current frame, with a weight of 12 fraction bits. It does not make the result a true rotation again.

After the last key there is nothing to blend with. A repeating animation goes on toward its first key. Others follow the line through the last two keys. `TweenBuffer` has room for 30 parts.

No file on the discs needs this code, because all have a key gap of 0.

## Demo and final game

The packets and their unpacking are the same. The differences are around them:

- The demo's `Spool_GetReducedSkater` loads the skater and the animations together. The final game has two functions.
- The demo's `Spool_StripAnim` also removes the skater's color table. The final game keeps it.
- In the demo the name of a part from a `.psh` file starts with the `_`, and `Spool_LoadPSH` does not keep the name of the set. For built skaters the demo has a separate reader, `Create_LoadPSH` in [CREATE.cpp](../src/thps2-comp-demo/CREATE.cpp), which does. It matches the parts with a fixed list of names (`BodyPart`) and not with a `.psh` file of the animations.
- The demo loads `anims_cs.psx` for the menus and gives it the name `anims_fe` in memory. It has an `anims_fe.psh` but no `anims_fe.psx`.
