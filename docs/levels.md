# Levels and trigger files

A level is one trigger file (`.trg`) and the model and texture files (`.psx`) that it asks for. The trigger file holds everything that is not geometry: where the skaters start, the rails, pickups, cars, moving objects, gaps, and small programs that connect them.

All numbers are little-endian. Sizes are in bytes. "Word" means 16 bits here. Positions are whole units; the code multiplies them by 4,096 (`FRACBITS` is 12). Smaller Y is higher. A full turn is 4,096.

## Files of a level

| File | Content |
|---|---|
| `skhan_t.trg` | Trigger file. Its name is in the table `Levels` ([`STATS.cpp`](../src/thps2-final/STATS.cpp)). |
| `skhan.psx` | Models and items of the level. |
| `skhan_l.psx` | Texture library of the level. |
| `skhan_o.psx` | Models of the objects that the trigger file creates. |

Only the trigger file is named in the program. The command lists in it load the others, so the names above are a habit and not a rule. Files for two players have a 2 in the name: `skhan_2.psx`, `skhan_l2.psx`, `skhan_o2.psx`.

## Trigger file

| Offset | Size | Meaning |
|---|---|---|
| 0 | 4 | `_TRG`. Not checked by the game. |
| 4 | 4 | Version, 2. Not checked. |
| 8 | 2 | Number of nodes (`NumNodes`). |
| 10 | 2 | 0. Not used. |
| 12 | 4 x nodes | Offset of each node from the start of the file (`OffsetList`). |
| | | The nodes, in the same order and without gaps. The last one is `TERMINATOR`. |

Other nodes refer to a node by its place in this table. 0xFFFF is no node (`NO_NODE`).

A node starts at an even offset, not always at a multiple of 4. **Align 4** in the tables below means: go on at the next multiple of 4, counted from the start of the file. The skipped bytes have no meaning.

**Links** means a word with the number of links, then one word with a node number for each link. **Position** means align 4, then X, Y and Z as signed 32-bit numbers. **Angles** means three signed words for X, Y and Z.

## Nodes

The first word of a node is its type (`TriggerNodeType` in [`TRIGNODE.h`](../src/thps2-final/TRIGNODE.h)). These fields follow it:

| Type | Name | Fields after the type |
|---|---|---|
| 1 | `BADDY` | object type (word), unknown word, links, flag bytes, position, angles, script |
| 2 | `CRATE` | links, align 4, model checksum (4) |
| 3 | `POINT` | links, position |
| 4 | `AUTOEXEC` | command list |
| 5 | `POWRUP` | pickup type (word), links, position, three words |
| 6 | `COMMANDPOINT` | links, align 4, model checksum (4), command list |
| 7 | `SEEDABLEBADDY` | as `BADDY` |
| 8 | `RESTART` | links, position, angles, name, command list |
| 9 | `BARREL` | as `CRATE` |
| 10, 11 | `RAILPOINT`, `RAILDEF` | links, position, rail flags (see [Rails](#rails)) |
| 12 | `TRICKOB` | links, align 4, model checksum (4) |
| 13 | `CAMPT` | links, position, kind (word), parameter (word) |
| 14 | `GOALOB` | as `TRICKOB` |
| 15 | `AUTOEXEC2` | command list |
| 255 | `TERMINATOR` | nothing |
| 500, 501 | `LIGHT`, `OFFLIGHT` | position, ten words |
| 1000 | `SCRIPTPOINT` | links, position, angles, script |
| 1001 | `CAMERAPATH` | links, position |

The files on the discs have no nodes of type 7, 9, 500 or 1001.

A model checksum is one of the checksums in the level's `.psx` file. A node with a checksum stands for the item with that model:

- `CRATE` and `BARREL` are models that a kill command hides or breaks.
- `TRICKOB` and `GOALOB` are models to do tricks on. In a game of Graffiti a trick claims them for the player who did it. A `GOALOB` also counts for a goal of the career. In the final game a claimed node pulses its links.

### BADDY: moving objects and cars

| Field | Size | Meaning |
|---|---|---|
| object type | 2 | See the table below. Unknown types create nothing. |
| unknown | 2 | 0x1000 or 0x1001 in the files. Not read. |
| links | 2 + 2n | |
| flags | 1 each | A list of bytes that ends with 0xFF. 1: create the object with the level (a `SEEDABLEBADDY` always waits for a pulse). 2: active from the start; without it, the object waits for an activate command. 4: do not suspend it because of its distance. Every list in the files is 1 or 0, then 2, then 4 or 5. The code does not read 0 and 5, so they stand for a missing 1 and a missing 4. |
| position, angles | 12 + 6 | |
| script | | Words, see [Scripts](#scripts). |

| Object type | Class | What it is |
|---|---|---|
| 203 | `CScriptOnlyBaddy` | Invisible. Only runs its script and is removed when that ends. |
| 402 | [`CPlatform`](../src/thps2-final/PLATFORM.cpp) | An object with a model from the current object file. The script chooses the model. |
| 213 to 218 | `c_taxi`, `c_police`, `c_bus` (demo: `c_van`), `c_cable`, `c_kart`, `c_mar` | Traffic |
| 219, 220 | `c_bull`, `c_gull` | The bull and the gull. Only in the final game. |

Objects 213 to 220 are the cars of [`CAR.cpp`](../src/thps2-final/CAR.cpp). Their own position is ignored. They have no script. Some have one or two unread words after the angles: 0, or 0 and 0x4100. A car starts 110 units above the node of its first link and drives from there. At each road node (`POINT`, `SCRIPTPOINT` or `BADDY`) it takes the first link. All roads in the files are loops.

### POWRUP: pickups

| Field | Size | Meaning |
|---|---|---|
| type | 2 | Low byte: kind of pickup ([`PICKUPS.h`](../src/thps2-final/PICKUPS.h)). The final game writes the number of a cash icon into the high byte when it counts the level's pickups. |
| links | 2 + 2n | Pulsed when a skater takes the pickup. |
| position | 12 | |
| start | 2 | 1: create it with the level. Otherwise it waits for a pulse. 0 in all files. |
| fall | 2 | 0: it drops to the ground. 1: it stays in the air. 1 in all files. |
| life | 2 | Frames until it disappears, 0xFFFF for never. 0xFFFF in all files. |

| Type | Final game | Demo |
|---|---|---|
| 4, 5, 6, 10, 15 | The letters K, S, A, E, T | the same |
| 16 | Tape | the same |
| 21, 22, 23 | Nothing: no model, so it does not show and cannot be taken | Bonus of 100, 200, 500 points |
| 24, 25, 26 | Cash: 250, 50, 100 | A bill of 20, 50, 100 for 100, 200, 500 points |
| 27 to 32 | Nothing | Wheels, head, shoes, torso, pants, board |
| 33 | Item of the level. The level's goal decides its model. | Nothing |

Letters, tape, cash and level items are left out in games other than a career. The demo leaves out only the letters and the tape.

### RESTART: starting places

The name ends with a zero byte and is padded to an even offset. The command list follows. Upper and lower case are equal in names.

| Name | Use |
|---|---|
| `RE_2P` | Second skater in a two-player game. Without it, both start at the same place, 100 units apart. |
| begins with `Ho_` or `HO_` | A place in a game of Horse, at most 20. In the demo every name that begins with `H` is one. |
| others | Chosen by the command lists. The menu for restarts lists all restarts of the file, or those that command 0x02 names, at most 19. |

### CAMPT: replay cameras

| Field | Size | Meaning |
|---|---|---|
| kind | 2 | 1: the camera stands here and turns and zooms. Other values: it follows the skater. |
| parameter | 2 | For a camera that follows. 0: close, 1: close and low, 2: normal, 4 to 6: the same three from the front. |

There is room for 70 of them, which is not checked. The nearest one within 9,000 units is used (`CamPt_SetClosestCamera` in [`CAMPT.cpp`](../src/thps2-final/CAMPT.cpp)). The demo files have none.

### LIGHT and OFFLIGHT

The ten words are: clipping distance, inner radius, width of the fringe, strength of the wobble, red, green and blue of the center, red, green and blue of the fringe. A `LIGHT` is made with the level, an `OFFLIGHT` when it gets a pulse.

## Rails

Each point of a rail is a node. The word after the position has the flags:

| Bits | Meaning |
|---|---|
| 0 to 3 | Sound of the rail. 0: concrete, 1: metal, 2: wood, 3: coping (not in the files). The trigger files of the park themes also have 13, 14 and 15, which the park editor replaces, see [Park maps](parks.md). |
| 4, 5 | 0: always there. Bit 4: with one player. Bit 5: with two players. |
| 6 | Turned off until a pulse arrives. Only in the final game. |
| 15 | Set in memory only: this span is blocked. |

A value of 0xFFFF means that there are no flags.

**The two versions differ here.** In the final game's files, the flags follow the position at once and end the node. In the demo's files, three words of angles come between the position and the flags, and a word 0xFFFF follows the flags. In the demo's files that word 0xFFFF also ends `POWRUP`, `TRICKOB` and `GOALOB` nodes. No code reads it.

The final disc still has eleven trigger files in the demo's form, which no level uses: `skb2_t`, `skburn_t`, `skdown_t`, `skjam_t`, `skmall_t`, `skros_t`, `skschl_t`, `sksf_t`, `skvans_t`, `skware_t` and `sked_t`. A reader can tell the forms apart by the bytes between the position of a rail node and the next node: 2 in the final form, 10 in the demo's form.

The next point of a rail is the last link that leads to another enabled rail node (`Rail_NextNode`). A rail can be a loop. Links to `TRICKOB` or `GOALOB` nodes connect the rail with the models that it lies on. Node 0 cannot be a next point, because 0 stands for none.

`Rail_CreateRails` in [`RAIL.cpp`](../src/thps2-final/RAIL.cpp) ignores the difference between types 10 and 11. It makes every node a `RAILPOINT`, goes back to the first point of each rail, makes one `CRail` with a bounding box for it, and changes the nodes that it used to `RAILDEF`. Its tables have room for 1,999 rail nodes. This is not checked.

## Pulses and signals

Nodes act on each other through their links. The command `SENDPULSE`, or an event such as taking a pickup, sends a pulse to every linked node (`Trig_SendPulseToNode` in [`TRIG.cpp`](../src/thps2-final/TRIG.cpp)):

| Node | A pulse | A kill command |
|---|---|---|
| `BADDY`, `SEEDABLEBADDY` | creates the object | `BADDY` only. Destroys the object; a platform that can bounce does so and pulses its links. |
| `POWRUP` | creates the pickup | none |
| `COMMANDPOINT` | runs its command list | none |
| `LIGHT`, `OFFLIGHT` | creates the light (`OFFLIGHT` only) | removes the light |
| `RAILPOINT`, `RAILDEF` | turns the rail on (final only) | turns the rail off; the demo deletes it |
| `TRICKOB`, `GOALOB` | in Graffiti only: claims the model for the skater. In the final game a pulse that does not come from another trick object counts only when the combo is landed. | none |
| `CRATE`, `BARREL` | none | `SENDKILL` hides the model, `SENDKILLLOUDLY` breaks it if its flags allow that |

A signal only reaches objects that exist. Their scripts can wait for it.

### Command points

A `COMMANDPOINT` runs when a skater crosses the model with its checksum. These models are invisible areas whose faces are marked as triggers. The game keeps the points in 256 lists by the low byte of the checksum. A list runs once and can run again after the skater has left the area.

A command point can only send pulses while its counter is not 0. The counter starts at 0, so its list needs the command `SETINITIALPULSES`. Each `CRATE` and `BARREL` is also registered as a command point, with the list `SENDPULSE`. Its counter is always 0, so this list does nothing.

## Command lists

A list is a row of words: a command, then its arguments. It ends with 0xFFFF. An unknown command is skipped as a single word. The code is `ExecuteCommandList` in [`TRIG.cpp`](../src/thps2-final/TRIG.cpp).

An argument is one word if nothing else is said. **Name** is text that ends with a zero byte, padded to an even offset. **Boxes** is a list of boxes, each align 4 and six 32-bit numbers (lowest X, Y, Z and highest X, Y, Z), that ends with a word 0x00FF.

Commands in **bold** occur in the files on the discs.

| Command | Arguments | Effect |
|---|---|---|
| **0x02** `SETCHEATRESTARTS` | names, then an empty word | Restarts for the menu |
| **0x03** `SENDPULSE` | | Pulses the links |
| **0x04** `SENDACTIVATE`, **0x05** `SENDSUSPEND` | | Wakes the linked objects, or stops them |
| **0x0A** `SENDSIGNAL` | | Signals the linked objects |
| **0x0B** `SENDKILL`, **0x0C** `SENDKILLLOUDLY` | | Kills the linked nodes |
| **0x0D** `SENDVISIBLE` | 0 or 1 | Hides or shows the linked pickups and models |
| **0x68** `SETFOGGINGPARAMS` | not used, start of the fog, range | Fog, from the end of the list on |
| 0x69 `PLAYSOUND`, 0x6A `STOPSOUND` | sound | |
| **0x7E** `SPOOLIN`, 0x7F `SPOOLOUT` | name | Loads or removes a `.psx` file |
| **0x80** `SPOOLENV` | name | Loads a `.psx` file as the geometry of the level |
| 0x81 `SPOOLLOCK` | | Waits for the files |
| 0x82 `SETCAMANGLE`, 0x87 `SETCAMDISTXZ`, 0x8F `SETCAMDISTY`, 0x90 to 0x92 `SETCAMOFFSETX`, `Y`, `Z`, **0xA7** `SETCAMZOOM` | 2 words | Camera |
| **0x83** `BACKGROUNDON`, **0x84** `BACKGROUNDOFF` | background | Shows or hides a background. They are numbered in the order of `BACKGROUNDCREATE`. |
| 0x85 `KILLEVERYTHINGINBOX` | boxes | |
| **0x86** `SETINITIALPULSES` | number, 0xFFFF for endless | Sets the pulse counter the first time only |
| 0x88 `ALLOWXA`, 0x89 `DISALLOWXA` | | No effect |
| **0x8C** `SETRESTART`, 0xB0 `SETRESTARTNOMESSAGE` | name | Chooses the restart. A game of Horse uses its own place instead. |
| **0x8D** `SETVISIBILITYINBOX` | mode, inside, boxes | Hides (0) or shows (1) items and lights for the current player. Final game also: hides (2) or shows (3) them for all. The second word is 0 for those outside of the box, else those inside. |
| **0x8E** `SETOBJFILE` | name | The `.psx` file that platforms take their models from |
| **0x93** `SETGAMELEVEL` | number | Sets `CurrentGameLevel` |
| 0x94 `IFPULSECOUNT` | n | Goes on only at pulse n, otherwise after the next `ENDIF` |
| **0x95** `ENDIF` | | |
| 0x96 `MIDICHANNELMUTE`, **0x9B** `MIDIFADEIN`, 0x9C `MIDIFADEOUT` | 1 word | Music |
| **0x97** `SETDUALBUFFERSIZE` | thousands of bytes | No effect |
| **0x98** `KILLBRUCE` | | Puts the skater back 25 units above the first linked node, turned to its angles. The node must have a position and angles. |
| 0x99 `SETCAMCOLIJSIDE`, 0x9A `SETCAMCOLIJBACK`, 0xA4 `SETCAMCOLIJANGLESIDE`, 0xA5 `SETCAMCOLIJANGLEBACK` | 1 word | Camera. 0x9A and 0xA5 have no effect. |
| **0x9D** `SETREVERBTYPE` | kind | |
| **0x9E** `ENDLEVEL` | | Ends the run |
| 0x9F `SPOOLMIDI` | name | Loads music |
| 0xA0 `SETCAMMODE`, 0xA1 `SETCAMCOMPLEXMODE`, 0xA8 `SETCAMPITCHDAMP`, 0xAC `SETCAMYDAMP` | 1 word | Camera |
| 0xA3 `IGNOREBRUCEINPUT`, 0xB1 `IGNOREBRUCEINPUTFREEZE` | time | Nothing reads the time |
| **0xA6** `SETOTPUSHBACK`, **0xA9** `SETOTPUSHBACK2` | distance | Drawing order of the level |
| 0xAA `SETSUSPENDDISTANCE` | distance | Objects further away are suspended |
| **0xAB** `BACKGROUNDCREATE` | align 4, checksum (4), 3 words that are not used | Makes a background from a model of the current object file |
| 0xAD `SETCAMFOCUSEQUALSTRIPOD` | | Camera |
| **0xB2** `SETRESTART2` | name | As `SETRESTART`, with two players only |
| **0xC8** `SETFADECOLOR`, **0xCA** `SETSKYCOLOR` | high word, low word | Color of the fog, color of the sky |
| **0xC9** `GAPPOLYHIT` | align 4, checksum (4), gap number | See [Gaps](#gaps) |
| **0xCB** `SETCAREERFLAG` | bit | Final game only. Sets a flag of the level in the career. |
| **0xCC** `IFCAREERFLAG`, 0xCD `IFCAREERGOAL` | bit | Final game only. Goes on only if it is set, otherwise after the next `ENDIF`. |

These have arguments but no effect: 0x77 and 0xA2 (a name), 0x8A (one word), 0x8B and 0xAE (two words). 0x66, 0x67, 0x79, 0x7A and 0xAF have neither.

In eight files of the final game, the `RE_2P` restart has a 0x02 list without the empty word. The commands after it are then read as names, up to the next empty word.

`IF` commands do not nest. To find the `ENDIF` they step over the commands with `SkipCommand`, which by mistake does not know the arguments of 0x96, 0x97, 0x9D, 0x9F, 0xA1 and 0xA2. It takes 0x73 for a command with a name, but `ExecuteCommandList` does not know 0x73.

## Gaps

A gap is a pair of command points with `GAPPOLYHIT`. When a skater crosses one:

1. The game looks for gaps that wait for the checksum of this command point and awards them. In the final game this also pulses the links of the node. A gap that ends with a grind or a manual is awarded when that happens.
2. If the checksum in the command is not 0, the gap with the given number now waits for that checksum. A gap that works both ways has the command with the other's checksum on both sides. An end that starts nothing has 0. Up to 20 gaps can wait (10 in the demo).

The name, the score and the rules are not in the file but in the table `GameGapTricks` in [`TRIG.cpp`](../src/thps2-final/TRIG.cpp). An entry (`SGapTrick`) of the final game has these flags:

| Flag | Meaning |
|---|---|
| 1, 2, 4, 16, 32 | The gap is lost by rolling on the ground, grinding, a wall ride, a manual, or being in the air |
| 8 | Awarded when the skater grinds at the end |
| 64 | Awarded when the skater does a manual at the end |
| 128 | A heading in the list of gaps |

The entry also says whether the gap counts for a goal. The demo's table has only the number, the score and the name. There, numbers from 10,000 are not lost by grinding, and those from 20,000 are awarded only for a grind.

## Scripts

A `BADDY` or `SCRIPTPOINT` node has a script after its angles. All `SCRIPTPOINT` scripts on the discs are just the end word. [`BADDY.cpp`](../src/thps2-final/BADDY.cpp) runs the scripts and [`PLATFORM.cpp`](../src/thps2-final/PLATFORM.cpp) adds commands for platforms. The names are in [`CBADDY.h`](../src/thps2-final/CBADDY.h), there with `C_` for commands and `V_` for variables in front.

- A word with bit 0x4000 is a command. 0x4100 ends the script. (One script in the unused `skdown_t` has no end.)
- A word with bit 0x2000 (and not 0x4000) names a variable. It sets the variable to the value that follows.
- Other words are skipped.

In the tables, **v** is a value: a word up to 0x1FFF is the number itself, and a word with bit 0x2000 is a variable to read, followed by its own argument if it has one. Where the table says **sv**, a word with bit 0x8000 is a negative number. In a **v** such a word is a mistake: it can be taken for a variable. Other arguments are plain words.

| Command | Arguments | Effect |
|---|---|---|
| 0x4101 `GOTO`, 0x4102 `GOTO_BREAK` | label | Jump. The second also waits for the next frame. |
| 0x4104 `LABEL` | 0 to 7 | |
| 0x4105 `READ_LABELS` | | Finds the labels of the script |
| 0x4106 `SET_SCRIPT_NODE` | v | Goes on with the script of another node |
| 0x4107 `BREAK` | | Waits for the next frame |
| 0x4110 `ADD`, 0x4111 `SUB` | variable, its index if it has one, v | |
| 0x4112 `IF_GT`, 0x4113 `IF_LT`, 0x4114 `IF_EQ` | v, v | Otherwise goes on after `ENDIF` |
| 0x4115 `IF_FLAG_SET`, 0x4116 `IF_FLAG_CLEAR` | mask | |
| 0x4120 `ENDIF` | | Only 0x4112 to 0x4116 can stand inside another `IF`. |
| 0x4121 `SET_CAREER_FLAG`, 0x4122 `IF_CAREER_FLAG`, 0x4123 `IF_CAREER_GOAL` | bit | Final game only. The first works only in a career. |
| 0x4200 `INIT_ITEM` | name | Model file |
| 0x4201 `CYCLE_ANIM` | animation, direction | |
| 0x4202 `RUN_ANIM` | animation | |
| 0x4203 `DISPLAY_ON`, 0x4204 `DISPLAY_OFF`, 0x4205 `DIE_QUIETLY`, 0x4226 `ZERO_VELOCITY` | | |
| 0x4227 `FOLLOW_COMPLEX_SURFACE` | interval | 0 turns it off |
| 0x4240 `DO_PATTERN` | | Stops the script |
| 0x4280 `WAIT` | v | Frames |
| 0x4281 `WAIT_FOR_SIGNAL` | | |
| 0x4290 `PLAY_SFX`, 0x4291 `PLAY_POSITIONAL_SFX`, 0x4507 `PLAY_LOOPING_SFX` | sound | |
| 0x4508 `PLAY_LOOPING_POSITIONAL_SFX` | sound, interval | |
| 0x4509 `STOP_LOOPING_SFX` | | |
| 0x4292 `SPARK`, 0x4700 `BUBBLES` | number | |
| 0x4296 `MIDI_FADE_IN`, 0x4297 `MIDI_FADE_OUT` | 1 word | |
| 0x4298 `SHAKE_CAMERA` | v | 0: small, 1: medium, others: big |
| 0x429C `FLASH_SCREEN` | 5 words | |
| 0x429E `SET_WATER_LEVEL` | | To the height of the object |
| 0x42A0 `MAKE_POWERUP` | v (type), flags, life, gravity | Makes a pickup here |
| 0x42B1 `SEND_SIGNAL_TO_LINKS`, 0x42B2 `SEND_PULSE_TO_LINKS` | v | To the links of that node |
| 0x42B3 `SEND_SIGNAL_TO_NODE`, 0x42B4 `SEND_PULSE_TO_NODE` | v | |
| 0x42C0 `GOALCOUNTER` | 1 word | In a career: one more of the level's targets is done |
| 0x4506 `SNAP_TO_BRUCE` | | Moves to the skater |

Commands for platforms:

| Command | Arguments | Effect |
|---|---|---|
| 0x4220 `MOVE_TO_ABSOLUTE`, 0x4222 `MOVE_TO_RELATIVE` | align 4, X, Y, Z (4 each) | |
| 0x4221 `MOVE_TO_NODE` | v | |
| 0x4300 `WAIT_UNTIL_STOOD_ON` | | Never ends |
| 0x4301 `SHATTER` | | |
| 0x4302 `BOUNDING_BOX_CHECK_ON` | 3 words | Size of a box that nothing uses |
| 0x4304 `SCALE`, 0x4306 to 0x4308 `SCALE_X`, `Y`, `Z` | percent, frames | Grows by that much over that time. Negative: shrinks. 0 frames: at once. |
| 0x4305 `WATER_CLIP` | 1 word | |
| 0x4309 `IS_BOUNCY` | 0 to 5 | 0: cannot be knocked over. Others: can be, with the sounds of 1: a wood horse, 2: cone, 3: trash can, 4: chair, 5: box. |

These take arguments and do nothing in the final game: 0x4293 (align 4, 4 bytes), 0x4299, 0x42A2 and 0x4303 (1 word), 0x42B0 (name), 0x429B and 0x42A1 (6 words), 0x4504 (10 words), 0x429A (v, kind) and 0x42A6 (kind). If the kind of the last two is 2, sv and two words follow. 0x4294, 0x4295, 0x429D, 0x429F, 0x42A3 and 0x4503 have neither arguments nor an effect.

The demo makes smoke with 0x429B and 0x4504 and removes it with 0x429F. It makes fire with 0x42A1 and rain with 0x4503, which has the argument v there.

Variables:

| Variable | Set with | Meaning |
|---|---|---|
| 0x2100 `HEALTH`, 0x2101 `COLLISION_RADIUS`, 0x2114 `PATTERN`, 0x2115 `SUBPATTERN` | 1 word | |
| 0x2120 `REGISTER` | index, sv | Free for the script |
| 0x2121 `ANIM_SPEED`, 0x2122 `GROUND_TO_ORIGIN` | 1 word | |
| 0x2123, 0x2124 | 1 word | Platform: gravity on or off, number of the model |
| 0x2125 `ATTRIBUTE` | index, value | Platform: 0 is the speed (32 at first), 1 whether it breaks, 2 how it moves (0 straight, 1 leaning, 2 turning) |
| 0x2127, 0x2128, 0x2134, 0x2137 | sv, sv, sv | Platform: turning speed, its change, velocity, angles |
| 0x212C `INPUT_SIGNAL`, 0x212D `INPUT_HIT` | 1 word | |
| 0x212E, 0x2131 | 1 word | How it follows slopes (not stored in the final game), whether water cuts it |
| 0x212F `MODEL_CHECKSUM`, 0x2135 `DEAD_CHECKSUM` | align 4, checksum (4) | Model of the object. The second has no effect in the final game. |
| 0x2140 to 0x2142 `MY_X_POS`, `Y`, `Z` | sv | Position of the object |
| 0x2129 `RANDOM` | read only, with 1 word | Random number below that |
| 0x212A `MY_NODE` | read only | |
| 0x212B `LINKED_NODE` | read only, with v | First link of that node |
| 0x2132 `BRUCE_XZ_DIST`, 0x2133 `BRUCE_LINEOFSIGHT`, 0x2150 to 0x2152 `BRUCE_X_POS`, `Y`, `Z` | read only | About the skater |
| 0x2136 `VIDEO_FRAME` | read only | |
| 0x2200 | read only | Platform: a counter of frames in the demo, always 0 in the final game |

Of the variables that can be set, only 0x2100, 0x2120, 0x212C, 0x212D and 0x2140 to 0x2142 can be read. The others read as 0.

## How the game reads it

1. `Front_LoadGame` in [`FRONT.cpp`](../src/thps2-final/FRONT.cpp) takes the trigger file's name from `Levels[GLevel]`. It loads the sounds, the skaters and the shared model files `items` and `bits`.
2. [`Trig_LoadTRG`](../src/thps2-final/TRIG.cpp) loads the whole file. It adds the address of the file to each offset, so `OffsetList` becomes a list of pointers. It gives back the memory after the `TERMINATOR`. The rest of the file stays as it is: the game reads the nodes in place for the whole level and changes a few of them.
3. `Trig_InitialParseTRGFile` collects the names for a game of Horse and runs the lists of all `AUTOEXEC` nodes. With two players it runs those of the `AUTOEXEC2` nodes instead, if there are any. These lists load the texture library, the object file and the models of cars, and choose the first restart. The game waits for each file.
4. `Trig_ParseTRGFile` goes over the nodes once. It counts the pickups for the career, creates the objects and pickups that start with the level, and registers command points, lights, trick objects and cameras.
5. `Rail_CreateRails` builds the rails.
6. The skaters are created. `Trig_ExecuteRestart` puts them at the chosen restart and runs its command list. This list loads the geometry of the level with `SPOOLENV` and sets the fog, the sky and the backgrounds.

A retry keeps the trigger file in memory and starts at step 4. Step 6 then loads the geometry again if it was removed.

[`Spool_PSX`](../src/thps2-final/SPOOL.cpp) loads the model files. If a level is a park from the park editor, the game builds the trigger file and the geometry in memory instead. See [Park maps](parks.md).

The demo works the same way, with the same functions. Its differences are the rail nodes, the words 0xFFFF, the gap table, the missing career commands and car types, and the rules named above.

## Not known

- The third word of a `BADDY` node.
- What script commands 0x4295 and 0x42A3 were for.
