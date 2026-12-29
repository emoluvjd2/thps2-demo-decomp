# Open points

The built file is identical to the original. This page lists the places where
the source may still differ from what the developers wrote, or reads oddly.

"Other forms tried" is the number of other ways to write the statement that were
built. Most of them give other bytes. The few that give the same are no plainer,
or they don't agree with the symbols. Many of the odd statements are probably the
game's own: code that was switched off, or changed in a hurry.

A variable that nothing uses is not listed here. The demo's symbols record those
too, so the game had them.

## Statements that look odd

### Longer or stranger than needed

| Place | What is there | Other forms tried |
| ----- | ------------- | ----------------- |
| `CTrickTipMonitor::Update`, TRICKTIPS | The steps of `ShowTip` are written out again for the first tip, and its test of the time always passes | 5,000 |
| `Front_Update`, FRONT | The menu texts are reached through a pointer, `menuText`, which is set a second time to the same place | 500 |
| `Front_MemCardUpdate`, RFRONT | The loop counts files by comparing their kind with the result of another comparison | 97 |
| `M3d_Render`, `Wireframe_ProcessPolys`, M3D | `r`, `g` and `b` start at 0 though both branches set them; three variables hold the depths | 90 for the two |
| `Font::Font`, FONTTOOLS | A variable, `moreBytes`, holds the test of a loop | 55 |
| `StartGrind`, PHYSICS | `leastLean`, a choice between two values that nothing uses | 50 |
| `M3dColij_LineToThisItemCached`, M3DCOLIJ | `^ FU_NONCOLLIDABLE` in the test of the surface, where `& ~` reads better | 47 |
| `LevelGenerator::RemoveModelFromMap`, LEVELGEN | A variable of its own for the slot above, `upper_slot` | 42 |
| `Bit_Display`, BIT | Scales are worked out before they are needed, and the first texture word is written in both branches | 35 |
| `GetArea`, FACEREMOVAL | The doubled area is halved before its sign is removed | 21 |
| `Spool_StripAnimFile`, PLAYERSELECT | `numBytes += 4 - (numBytes & 3)`, then `/ 4 - 1` | 19 |
| `Create_RememberPalette`, `Create_UpdatePalette`, CREATE_COLOR | `i < Palette256ColorCount` is always true; the second function also has a `>=` test that never is | 18 |
| `SlicedImage2::draw`, IMAGE | The rows are tested twice, the columns never | 16 |
| `Create_InitSkaterFrontEnd`, CREATE | The old list is cleared three times, and the branch for a game never runs | 16 |
| `Tape_Create`, TAPES | `vec2` is cleared before the second turn, and the camera's matrix is loaded word by word | 16 |
| `EditorCamera::Update`, LEVELEDITOR | `Rot` is tested against a full turn, which it never reaches | 15 |
| `Front_Update`, FRONT | Two tests of the competition are joined with a single `&` | 15 |
| `CheckEndGame`, MAIN | The test for the grind's sound is repeated after its handle was cleared, and the second skater is tested twice | 14 |
| `Spool_StripAnimFile`, PLAYERSELECT | A mask keeps the upper half of a word that is shifted down by 16 bits right after | 14 |
| `Db_Init`, DB | The size of the two ordering tables counts the panel's entries a second time, so each is two bytes longer than needed | 14 |
| `CharacterEditor::draw`, CREATE | `OldJust` is saved and put back for nothing | 14 |
| `LoadDebugPrint`, FRONT | An empty macro that is used once | 14 |
| `VerticalMenu::VerticalMenu`, SHELLUTILS | Without a list, `list[i].y` is set to itself | 13 |
| `M3dZone_SetZone`, M3DZONE | The pointer to the packet goes on through a cast to 16-bit numbers | 13 |
| `RenderSuperItem`, M3D | `Lookup < 0` cannot be true after the mask | 12 |
| `GetEmbeddedArea`, FACEREMOVAL | The crossings are marked in a loop, also when there is a single one | 12 |
| `Spool_PSX`, SPOOL | `FILE_PSX_NOPROCESS` is stored in a branch of its own | 12 |
| `EditorOutModel::CreateModelData`, GENOBJS | A piece that is not turned is written back with its own values | 11 |
| `SkaterScreenElement::draw`, PLAYERSELECT | The created skater is tested for a second time | 11 |
| `VerticalMenu2::activate`, `ScrollingMenu2::activate`, MENU | The loop ends after its first step when the item cannot be chosen | 11 each |
| `CAMERA_SET_LEFT_RAY`, CAMERA | A macro that is used once | 10 |
| `StartGrind`, PHYSICS | Several cases have the same body, or play the same sound in both branches | 10 |
| `CCompetition::WinLoseDisplay`, COMPETITION | The prompt to go on is drawn at the end of each branch | 10 |
| `LevelGenerator::CreateRails`, LEVELGEN | A piece without rails is passed over before the loop, which would pass over it too | 10 |
| `MySkater::UpdatePalette`, CREATE | The biceps are tested twice, where the second test was meant for the forearm | 9 |
| `TrickMessageRefresh`, PANEL | `sprintf` with the text itself as the format, and with its own buffer as an argument | 9 |
| `CRail::CRail`, RAIL | `(Item *)-1` marks a span as blocked, and the next node is looked up again at the end of the loop | 8 |
| `M3dColij_LineToThisItemCached`, M3DCOLIJ | `pInfo->Model` is written twice | 8 |
| `M3dFace_NormalIndex`, M3DFACE.h | `>> 3` takes back what the loader did to the number of the normal | 8 |
| `SkaterScreenElement::AddSpoolItems`, PLAYERSELECT | The same steps stand there twice | 8 |
| `DisplayScore`, PANEL | The game is compared with `GAME_HORSE` twice more | 7 |
| `Pal_Init`, PAL | `Free256Slots[0]` is set to 0 twice | 7 |
| `RailString::MergeString`, GENOBJS | A test is repeated | 7 |
| `TextMenuItem::TextMenuItem`, MENU | `ID` is set again after the constructor of `MenuItem` has set it | 7 |
| `TwoSkaters`, PANEL | An inline function that is used once. The line numbers in the symbols show that it was one | 6 |
| `DisplayHolding`, PANEL | The multiplier can show a half, though it is always even | 6 |
| `CBit::operator new`, BIT | Both branches make the same call | 6 |
| `CBruce::UpdateScript`, PHYSICS | The first of two random numbers is thrown away | 6 |
| `Spool_Continue`, SPOOL | 30 KB of the small heap are reserved and freed around the loading of a created skater | 6 |
| `EditorInModel::SetData`, GENOBJS | Four corner numbers are copied as one word | 5 |
| `Bit_Display`, BIT | `mTexWin` is tested twice in a row | 5 |
| `CPowerUp::TakeEffect`, POWERUP | `sound` is never set, but played if it is | 5 |
| `HandleBraking`, PHYSICS | `BRAKE_NOT` is set though it already is | 5 |
| `DoPhysics`, PHYSICS | While the skater stands up, the limit of the kick speed falls by only 1/4096 of a unit in a frame | 5 |
| `System_Logic`, MAIN | A local `TempPad` hides the global one | 5 |
| `FileIO_Open`, FILEIO | The numbers 345, 372 and 527 are the lines of the calls in the game's own file | 5 |
| The four functions of DUST with `pRandomOffset` | It is an `int`, where the rest of the source has `Sint32` | 2 |
| All of PHYSICS | More than 3,300 of its 10,283 lines are blank. The game holds the line numbers of the original file, so each call that passes its line stands on its original line | 1 |

### Results that nothing uses

| Place | What is there | Other forms tried |
| ----- | ------------- | ----------------- |
| `DoOnRailPhysics`, `DoOnGroundPhysics`, `DoInAirPhysics`, PHYSICS | `CVector Old = mPos` | 18 for the three |
| `DoInAirPhysics`, `DoWallRidePhysics`, PHYSICS | `Mips_FixMul(TurnAngle, 3 * ONE / 4)` | 15 for the two |
| `CCar::AI`, CAR | The links of the next node | 10 |
| `CCamera::ReactToCollision`, CAMERA | The dot product with the world's down axis | 10 |
| `CM_Normal`, `CM_NoBigAir`, CAMERA | `vRight`, and in the second one `dot_up` | 10 |
| `LaunchTheDamnGame`, FRONTEND2; `Career_Init`, CAREER; `Pack_DefragmentFully`, PACK | `HiresMode`, `first_game` and `ZapCalls` are set, and never read | 9 for the three |
| `AlignToFallLine`, `UprightSideways`, PHYSICS | A dot product | 8 |
| `playSFX`, SFX | `SFX_NO_REVERB`, which `SFX_PlayX` hands on, has no effect | 8 |
| `LevelGenerator::LoadModels`, `LevelGenerator::FakeTrig`, LEVELGEN | The number of pieces, and the number of strings | 6 and 7 |
| `Trig_ParseTRGFile`, TRIG | `CREATEDATSTART` is looked up for a `SEEDABLEBADDY` | 7 |
| `Game_Init`, MAIN | The time is taken twice | 6 |
| `CamPt_New`, CAMPT | The result of `Trig_GetPosition`. The number of points is not tested either | 6 |
| `PlayAway_Init`, MAIN | The names of the players' boards are made ready | 5 |
| `Pack_Pack`, PACK | The checksum is only handed on to the function itself | 4 |
| `LevelSelectScreen::LevelSelectScreen`, LEVELSELECT2 | `GetFont("mainf.fnt")` | 3 |

### Code that never runs or never does anything

| Place | What is there | Other forms tried |
| ----- | ------------- | ----------------- |
| `C_EXPLODE`, BADDY | The kinds 0 and 1 do nothing | 13 |
| `CBruce::HandleWater`, `CBruce::AI`, MECH | The branch for the second player's water, and a test of a bit that nothing sets | 8 and 12 |
| `Card_Load`, CARD | The loop for more attempts: a failed open returns at once | 11 |
| `Quat_Slerp`, QUAT | The branch for two rotations that are nearly opposite | 10 |
| `LaunchGame`, `main`, MAIN | `Result` is always 0, and nothing after `FrontEnd2_Main` runs | 9 |
| `DoInAirPhysics`, PHYSICS | `mFrame < 10000` is true for every animation | 8 |
| `GetCharIndex`, MESS | The case for `&` | 8 |
| `CCamera::ReactToCollision`, CAMERA | The branch for `COLCHECK_VARI` | 7 |
| `CPlatform::BouncyAI`, PLATFORM | The block after the loop | 7 |
| `Cursor::Stamp`, LEVELEDITOR | The test of the slot | 7 |
| `SFX_SpoolInMIDI`, `SFX_SpoolOutMIDI`, `SFX_MIDIStop` and the other MIDI functions, SFX | They are empty | 7 |
| `WaterClip`, M3DASM | In four places a corner that is out of the water is marked again | 7 |
| `TrickOb_DarkenNode`, TRICKOB | The test for graffiti is always true | 6 |
| `MainMenuScreen::InitEndProcess`, MAINMENU | Loads files for three commands. The demo offers only the single session | 6 |
| `SubdivideF3`, `SubdivideF4`, `SubdivideG3`, `SubdivideG4`, M3DASM | They begin with a jump out | 6 |
| `MultiSelectScreen::MultiSelectScreen`, MULTISELECT | The item for tag is switched off twice | 5 |
| CAR, in two places; PHYSICS, leaving a grind | `SFX_PlayX(SFX_UNKNOWN, ...)`: the number is -1 and no sound is played | 5 each |
| `GetVertexColour`, M3DASM | Nothing calls it | 5 |
| `CPlatform::ExecuteCommand`, PLATFORM | `C_WAIT_UNTIL_STOOD_ON` waits for `mTrodUpon`, which nothing sets | 4 |
| `Utils_ClearExplosionStack`, UTILS | Clears a list that nothing adds to | 3 |

## Jumps

The symbols record most labels.

| Place | What the jump does | In the symbols |
| ----- | ------------------ | -------------- |
| `Pack_Zap`, PACK, `REDO` | The search starts again after each cut | Yes |
| `GameFMV_PlayMovie`, GAMEFMV, `InsufficientMemory` | Leaves the loops that reserve memory | Yes |
| `Redbook_XAPlay`, REDBOOK, `try_again` | Marks the song to be started later | Yes |
| `Bit_Display`, BIT, `SKIPPIXEL` | Goes on with the next pixel | Yes |
| `CGouraudRibbon::Display`, BIT, `SEEYA` | Leaves the loops when the ribbon ends | Yes |
| `Font_Display`, FONT, `SKIP` | Goes on with the next text | Yes |
| `LaunchGame`, MAIN, `LABEL_PLAYGAME` | Starts a new run without loading the level again | No: its only jump is an unconditional `goto`, and in our tests the compiler records no such label |
| `CPlatform::Bounce`, PLATFORM, `standard_bounce` | Two kinds of bounce share the rest | No, for the same reason |

## Best guesses

What stood here is not known. The comment at each place says so, and
`grep -rniE 'best( \*| //|$)|best guess' src` finds them.

### Traces that the compiler left

It removed the code, but a register, a text or some room on the stack shows that
something was there.

| Place | What is there | Other forms tried |
| ----- | ------------- | ----------------- |
| `Front_Update`, FRONT | The pointer `menuText` | 500 |
| `M3d_Render`, M3D | The parts of the color start at 0 | 90, with the depths of `Wireframe_ProcessPolys` |
| `Font::Font`, FONTTOOLS | That a variable holds the test of the loop, and its name | 55 |
| `StartGrind`, PHYSICS | `leastLean` and what it is worked out from | 50 |
| `Bit_Display`, BIT | The negated scale after `if (Flipped)` | 35 |
| `FontManager::LoadFont`, FONTTOOLS; `GetDataChunk`, VIDEO | The variables `loadedFont` and `pPowerUp` | 19 and 16 |
| `MySkater::NextFace`, CREATE | A variable for the slot of the face | 17 |
| `Front_LoadGame`, FRONT | `LoadDebugPrint`, a message for the programmers | 14 |
| `CBruce::Bail`, PHYSICS | One animation after the `return`. The game keeps room on the stack for it | 13 |
| `CBaddy::ExecuteCommand`, BADDY | That `C_ENDIF` and `C_STOP_LOOPING_SFX` are among the commands that do nothing | 13 |
| `CBruce::TrickObRail`, PHYSICS; `Blood::Update`, BLOOD | The code after the `return` | 11 and 12 |
| `Db_Vblank`, DB | `FrameVblanks`, a difference that nothing uses | 12 |
| `SFX_Init`, SFX | A loop over the sounds that does nothing | 12 |
| `Card_Load`, CARD | The number of attempts to open the file | 11 |
| `CAMERA_SET_LEFT_RAY`, CAMERA | That it was a macro, and its name | 10 |
| `ShowCameraState`, CAMERA | Its name. The function is empty, and the texts it was given are left | 10 |
| `HandleBailStates`, PHYSICS | Some 200 lines after the `return`: the steps from one bail animation to the next. The steps `EBailState`, CBRUCE.h, belong to them | 9 |
| `HandleJump`, PHYSICS | `fastplantName`, the name of a trick that is never awarded | 7 |
| `UberFrig`, PHYSICS | `collisionFormat`, a message that is never printed | 6 |

### Functions that the linker left out

Nothing calls them, so the demo doesn't have them. They are written from the
texts, the variables and the debug records that they left, or after other
versions of the game.

| Unit | Functions |
| ---- | --------- |
| BMR | `AllocateBMR` |
| CARD | `Card_CloseEvents`, its name |
| CREDITS | `CreditsVideo`, `CreateCreditsSkater`, `ReleaseCreditsSkater`, `CreditsSkater` and the steps they are told to do. Only the variables of these screens are left |
| FACEREMOVAL | `PrintPoint`, `PrintPoints` |
| HIRES | `HiRes_ClearScreen`; `HiRes_SetupPreview`, also its name |
| LEVELEDITOR | `CheckGeneratedPSX` |
| MAIN | `CheckSum_TestGuesses`, `ReportMem`, `TellMem` |
| MEDALS | The constructor of `CMedal` |
| MISCTOOLS | The methods of `Slider`, except the destructor |
| SFX | `SFX_SpoolOutLevelSFX`, `SFX_CloseVABFile`, `SFX_ShutDown`, `sfxFree`, `sfxMergeFreeSlots` |
| SHELLUTILS | `LoadBackgroundBMP`, and the constructor of `PadBuffer` |
| SPOOL | `Spool_SavePreview`, `Spool_RestorePreview`: their names, and the size `PreviewBytes`; `Spool_Busy`, also its name |
| TRIG | `Trig_FakeTRG` |

### What a number or a variable is for

| Place | What is guessed |
| ----- | --------------- |
| `DirtTerrain`, `GrassTerrain`, `WaterTerrain`, M3DFACE.h | The names, from what flies up under the skater and from the sound of rolling |
| `BounceWoodHorse` to `BounceBox`, CPLATFORM.h | The names, from the sounds of the things that a skater can knock over |
| `Front_Display`, FRONT | The switch `BigScoreCompetition`, the score to reach and the positions of its texts |
| `GaugeFrame` and the three variables after it, FRONT | That they belong to the gauge of the loading screen |

## Functions that can end without a value

The compiler finds 19 with `-Wreturn-type`.

| Kind | Functions |
| ---- | --------- |
| They promise a number and never return one. No caller uses it | `Db_Vblank` (DB); `Graffiti_Stats`, `Front_DisplayScreen` (FRONT); `Init_ResetMemory` (INIT); `Wireframe_ProcessPolys` (M3D); `FPS_Init`, `FPS_Display`, `MainLoop_End`, `Display_Viewport` (MAIN); `MenuWrapper::TestComplete` (MENU.h) |
| They return nothing in a case that is missing or doesn't occur | `MySkater::GetChecksumToReplace`, `MySkater::Create_GetGroupName` (CREATE); `Decomp_GetAnimTransform` (DECOMP); `EditorPieces_TranslatePieceOut` (EDITORPIECES); `Pack_MergeAdjacent` (PACK); `SFX_GetVoicePitch` (SFX); `Spool_GetModel` (SPOOL); `CTrickTipMonitor::TipBank` (TRICKTIPS); `Trig_GetLinksPointer` (TRIG) |

One other form was tried for `Decomp_GetAnimTransform` and for
`EditorPieces_TranslatePieceOut`, none for the rest.

## Mistakes of the original

They belong to the game and stay. The comment at each place says more.

| Place | What goes wrong |
| ----- | --------------- |
| **Skaters and tricks** | |
| `StartHandPlant`, PHYSICS | The skater is moved by 30/4096 of a unit, where 30 units were meant |
| `HandleSpin`, PHYSICS | The shoulder buttons of the first pad turn both skaters |
| `UberFrig`, PHYSICS | The new X is used where the old one is meant |
| `CBruce::UpdateScript`, PHYSICS | `TRICK_RAILSLACK` takes three words instead of one, and an unknown command never ends |
| `CBruce::CBruce`, `CBruce::BloodSplat`, MECH | The first reads the bonus of a board that isn't there yet; the second can leave without putting two settings back |
| `CTrickTipMonitor::Init`, TRICKTIPS | The counts of big jumps are not cleared |
| `CPowerUp::TakeEffect`, POWERUP | "Roll Another" can show half turns, and a pick-up in a bail still sets off its links |
| **Players, score and career** | |
| `CreateSkatersAndCameras`, MAIN | In HORSE the second player never gets his own skater, and a null pointer is written through |
| `CheckEndGame`, MAIN | The sound of the wallride is stopped, where that of the grind is meant |
| `Career_Init`, `Career_GiveMedal`, CAREER | Sixteen score tables but ten levels; the competitions are left out of the count of medals |
| `CCompetition::WinLoseDisplay`, COMPETITION | The second and third place can be wrong when heats were not played |
| `CCompetition::JudgeDisplay`, COMPETITION | The longest texts are one or two characters too long for their buffer |
| `DisplayScore`, PANEL | "Yowza!" has no place for the score |
| `Crowd_Cheer`, `Crowd_Ahh`, CROWD | Above 131,071 points the volume overflows. No trick can get applause alone |
| **Levels, platforms and scripts** | |
| `CPlatform::ExecuteCommand`, `CPlatform::AI`, `Platform_HandleBounce`, PLATFORM | A gradual `C_SCALE` goes one step too far; the roll stays zero; the first skater grunts for the second |
| `CBaddy::ExecuteCommand`, BADDY | The message for a movie shows where its checksum is, not the checksum |
| `SendSuspend`, `SendUnSuspend`, TRIG | The search goes on in the wrong list after the first body |
| `SkipCommand`, `ExecuteCommandList`, TRIG | The data of six commands, and the time of two others, are taken for commands |
| `Exp_HitEnvItem`, EXP | The life of an item is always zero, so only one kind of damage shatters it |
| `CamPt_SetClosestCamera`, CAMPT | Only the first point gets the zoom for a large distance, and the list is read in front of its start |
| `CBackground::CBackground`, BACKGRND | The turning speed is thrown away |
| **Drawing** | |
| `M3dAsm_GetReflectionMapping`, M3DASM | The Y value of one normal is lost |
| `M3dAsm_LineColijPreprocessItems`, `M3dAsm_ClipLine`, M3DASM | The box of a turned item is scaled too late and its ends are turned in the wrong order; some long lines are not drawn |
| `Wireframe_ProcessPolys`, M3D | Every corner has the depth of the first, and both flags read the first of two biases |
| `Bit_Display`, BIT | A glow at depth zero is divided by zero |
| `Shatter_Face`, SHATTER | The glass of a quad gets its blue part for the green one too |
| `Dust::Update`, DUST | The height of a cloud of dust is never set |
| `M3dUtils_LineLineClosestPoints`, M3DUTILS | The result is wrong for long lines that are nearly parallel |
| `CVector::Normalize`, VECTOR; `Quat_Slerp`, QUAT; `Create_RGB2HSV`, CREATE_COLOR | Z comes from Y; two wrong formulas in a branch that never runs; a gray is divided by zero |
| **Menus, editors and texts** | |
| `FrontEnd2_Main`, FRONTEND2 | The menus stop for a contest |
| `Front_Display`, FRONT; `Front_MemCardDisplay`, RFRONT | The buffer for the tapes is too short; the size of the letters is put back too soon |
| `VerticalMenu::VerticalMenu`, SHELLUTILS; `SlicedImage2::draw`, IMAGE | A null list is read; the columns are not tested |
| `Mess_UnloadFont`, MESS; `FrontPreLoader::BeginLoad`, FRONTPRE | The entry in front of a list, and those after its end, are read |
| `MySkater::UpdatePalette`, `CharacterEditor::update`, CREATE | The forearm loses its own color with the chest's next one; `NoPalette` looks in front of the list |
| `SelectManager::Draw`, `Cursor::Remove`, LEVELEDITOR | A gray box is never drawn; a piece is read that may not be set |
| `EditorOutModel::NewFace`, `EditorInModel::NewModelFace`, `RailInfo::MergeAdd`, GENOBJS | The search and the last face go behind the end of the pool; an emptied string still counts its points |
| `EditorPieces_TranslatePieceOut`, EDITORPIECES | Returns nothing for an unknown piece |
| `LevelGenerator::RemoveModelFromMap`, `CreatePSX`, `LoadRails`, LEVELGEN | The map is read outside its edge; checksums are not filled in; one that is missing is not noticed |
| `GetIntersection`, `GetEmbeddedArea`, FACEREMOVAL | A missing point is read; only the second of two crossings is linked in |
| **Sound and replays** | |
| `SFX_PlayX`, SFX; `Video_SFXPlay`, VIDEO | A replay gets a sound's place in the table instead of its number, and plays wrong sounds |
| `SFX_ModifyPos`, `SFX_ModifyVol`, SFX | The limit of the pitch is one time too high; the volumes of the voices multiply |
| `GetDataChunk`, `Matrix2Euler`, `Video_SetHeader`, VIDEO | In a flip without a correction the angle stays the old one; a turn about the wrong axis and an early read do no harm |
| **Files and memory** | |
| `Card_Write`, `Card_Load`, `CARD_REPLAY_DATA_SIZE`, CARD | A failure leaves the file open; the size of a replay's data is -512 |
| `FileIO_Open`, FILEIO; `PREManager::getFile`, PRE | The search for a missing file runs on past the end; each archive replaces the result of the one before |
| `NextTexture`, `Spool_ClearPSX`, `Spool_PSX`, SPOOL | The table of textures is read past its end; an unknown name reads in front of the regions; a long name goes behind its field |
| `Spool_StripAnimFile`, PLAYERSELECT | The last bytes of a texture whose pixels do not fill whole words of four bytes would be lost |
| `Pack_Pack`, `Pack_DefragmentFully`, PACK | A page of 16 bits is taken for half as wide; the wrong alignment is tested; a freed rectangle is read |
| `GetFree16Slot`, `GetFree256Slot`, PAL | Without a free slot the game writes behind the last one |
| `Mem_ShrinkX`, MEM | A block of four bytes links a free block to itself |
| `Pad_Clear`, `Pad_Update`, PAD | The first pad's sticks are always the ones centered; only the second pad counts how long Start and Select are held |

## Meaning not known

| What | Open question |
| ---- | ------------- |
| `SkipCommand`, TRIG | The trigger commands `0x66`, `0x67`, `0x73`, `0x77`, `0x79`, `0x7A`, `0x8A`, `0x8B`, `0xA2`, `0xAE` and `0xAF`, which have no effect |
| `CBaddy::ExecuteCommand`, BADDY | The script commands `0x4295` and `0x42A3`, and the explosions of the kinds 0, 1 and 2 |
| `CPlatform::CPlatform`, PLATFORM | The flag `0x10` of an item |
| `GLevel` as a number: `M3d_Render` (0), M3D; PLATFORM (0, twice); PHYSICS (7); SHATTER (1 and 4) | Which level is meant |
| `mRailType` in PHYSICS; terrain types 2, 8 and 13 in DUST | What the kinds of rail and ground are |
| `GameFMV_PlayMovie`, GAMEFMV | Why movie 3 always has the volume that the others have at half of the setting. No caller can ask for it |
| `SKATER_SPEED_LIMIT`, PHYSICS.h | Where the factor 45/28 comes from |
| The formulas for balance in PHYSICS; volumes, vibration, positions on the screen, presets of the camera | They are tuning numbers and stay numbers |
| `GetDataChunk`, `Video_Playback`, VIDEO | What the animations 44 and 58 show |
| `CSmokeJet::Move`, SMOKE | The kind of hit 31 |
| `SFX_ParseSFXFile`, SFX | The last word of each sound's record |
| `foo`, the parameter of two functions in M3DASM; `OtherOptions` and `unused0` of `SOptions`; `mpLinks` and `mpHierarchy` of `CSuper` | What they were for |

## Differences from the symbols

`python3 tools/compare_locals.py --blocks` prints them. Six functions have a
variable that the symbols don't record: `Bit_Display` (`projectedScaleX`,
`projectedScaleY`), `Font::Font` (`moreBytes`), `FontManager::LoadFont`
(`loadedFont`), `Front_Update` (`menuText`), `RemoveModelFromMap`
(`upper_slot`) and `GetDataChunk` (`pPowerUp`).

Another 29 functions have the right variables in blocks that are nested
differently. Some of these blocks held a declaration of a function or a variable
from another unit. This source keeps such declarations in headers.

## The build

- `tools/slink_link.py` tells SLINK to keep all of M3DASM. The symbols record its
  label `Linktwin` as exported, but nothing outside the unit uses it, so the
  linker would leave it out.
- The compiler is a community build of EGCS 1.1.1, because Sony's own is not at
  hand. A wrapper moves the data of each unit in front of its functions, as
  Sony's compilers do.
- The order of the objects in the link, in `tools/link_order.txt`, comes from the
  addresses of the functions in the symbols. MIPS, VLC_BIT, M3DASM, M3DMATHS and
  ADDRESS have no such records, and BMR, STATS and LOCALTXT hold only data in the
  demo. The places of these eight were worked out from the original file.
- `gte_extensions.h` has 21 macros with inline assembly, in the style of Sony's
  `INLINE_C.H`. They move numbers to and from the 3D coprocessor in ways that
  Sony's macros do not offer. How the original wrote these places is not known.
