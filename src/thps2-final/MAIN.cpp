// MAIN.cpp -- Game setup and main loop: skater and camera creation, per-frame
// logic and display, viewport and rectangle drawing, texture replacement, FPS display

#include "TYPES.h"
#include "MAIN.h"
#include "BMP8.h"

#include "CAMERALIST.h"
#include "CAMPT.h"
#include "DEMOTIMER.h"
#include "ENVIROLIST.h"
#include "GLEVEL.h"
#include "VIDEOINFO.h"
#include "POLYBUFFERSIZE.h"
#include "PAL256.h"
#include "PDOUBLEBUFFER.h"
#include "APOCALYPSEVIEWPORT.h"
#include "BADDY.h"
#include "BIT.h"
#include "VIDEO.h"
#include "PHYSICS.h"
#include "RFRONT.h"
#include "CITEM.h"
#include "SHELL.h"
#include "SHELLUTILS.h"
#include "CARD.h"
#include "CAREER.h"
#include "FLASH.h"
#include "GAMEFMV.h"
#include "MOVIETRACKS.h"
#include "INIT.h"
#include "PACK.h"
#include "POWERUP.h"
#include "CPOWERUP.h"
#include "REDBOOK.h"
#include "SHATTER.h"
#include "STATS.h"
#include "TRICKOB.h"
#include "TRICKTIPS.h"
#include "OB.h"
#include "CBODY.h"
#include "M3D.h"
#include "UTILS.h"
#include "STARTSCREEN.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "CSUPER.h"
#include <LIBGPU.H>
#include "CCAMERA.h"
#include "PAD.h"
#include <LIBPAD.H>
#include <LIMITS.H>
#include "SCAMERA.h"
#include "DB.h"
#include "GPUCODES.h"
#include "FADEPAGE.h"
#include "PAL.h"
#include "TEXTURE.h"
#include "FILEIO.h"
#include "MEM.h"
#include "SPOOL.h"
#include "PSXREGION.h"
#include "DEFAULTANIMATIONS.h"
#include "CBRUCE.h"
#include "FRONTFLOWSTATE.h"
#include "MESS.h"
#include "PANEL.h"
#include "PLAYERSELECT_DATA.h"
#include "FRONTEND2.h"
#include "FRONT.h"
#include "CROWD.h"
#include "RAIL.h"
#include "TRIG.h"
#include "SCRATCHPAD.h"
#include "CAMERATUNING.h"
#include "FRONTSTATUS.h"
#include "CAMERASELECTION.h"
#include "BODYLISTS.h"
#include "MECHLIST.h"
#include "M3DCOLIJ.h"
#include "CREATE.h"
#include "CUSTOMSKATER.h"
#include "SVIDEOINFO.h"
#include "LOCALTXT.h"
#include "DEMONAME.h"
#include "SFX.h"
#include "ICON3D.h"
#include "TAG.h"
#include "PLAYERS.h"
#include "COMPETITION.h"
#include "SKATERVAB.h"
#include "CCOMPETITION.h"
#include "MEMCARD.h"
#include "M3DMATHS.h"
#include "M3DUTILS.h"
#include "CVECTOROPS.h"
#include "EDITORGLOBAL.h"
#include "TRICKDATABASE.h"
#include "FONTTOOLS.h"
#include "FRONTEND2STATE.h"
#include "RELOC.h"
#include "LOADINGSCREEN.h"
#include "ENVREGIONS.h"
#include "M3DCOLOURSTATE.h"
#include "SKATERANIMS.h"
#include "DBAPI.h"
#include <LIBCD.H>
#include <LIBETC.H>
#include <STDIO.H>
#include <STRINGS.H>
#include <LIBAPI.H>

/** The progress, options and high scores that are saved on the memory card. */
SCareer GCareer;

/** Skater of each player of a competition. */
Sint32 MultiPlayerList[8];

/** Holds a pad while the two are exchanged for the second HORSE player. */
SControl TempPad;

/** Show and change the lights of the level. Nothing sets it. */
Sint32 Cheat_Light = 0;

/** Slot of the main menu's wheel that was chosen last. The wheel starts on slot 3 of RotMap in MAINMENU.cpp, the career mode. */
Uint8 MainMenu_LastSelection = 3;

/** Leave out what cannot be drawn at 30 frames a second. */
Sint32 Cheat_30 = 0;

/** Two words beside the state of the front end that nothing reads. */
Sint32 SpareFrontEndState[2] = {};

/** The creation screen changes a skater that exists already. */
Sint32 GEditExistingSkater = 0;

/** The clothes of the skater being built, one texture set for each kind. */
CreateTextureSetDatabase *GCreateTextureSetDatabase = 0;

/** The menus are running, not a level. */
Sint32 InFrontEnd = 0;

// clang-format off
/**
 * Icons of the skater selection: who made the skater, the style of skating
 * and the foot in front. Each has a picture, its place, and what is added to the
 * place in the large window.
 */
ICON_INFO mIconInfo[7] =
{
    {"s2icon1.bmp", -63, 14, 154, 62},  // Built by the player
    {"s2icon2.bmp", -60, 14, 154, 62},  // Pro
    {"s2icon3.bmp", -52, 79, 154, 62},  // Street
    {"s2icon4.bmp", -53, 76, 154, 62},  // Vert
    {"s2icon7.bmp", -62, 76, 154, 62},  // All-around
    {"s2icon5.bmp", -52, 100, 154, 62}, // Regular
    {"s2icon6.bmp", -54, 100, 154, 62}  // Goofy
};
// clang-format on

/**
 * Animations that a skater keeps in the front end: two lists, each ended by EndOfAnimations.
 * They are numbers in the file of the menus' animations, anims_fe.psx, not those of
 * SKATERANIMS.h: the first three of its four. What 9999 is for is not known.
 */
Sint16 FrontEndAnimations[6] = {0, 1, 2, EndOfAnimations, EndOfAnimations, 9999};

/** What the player selection last had on the screen, to go back to. */
Sint32 PlayerSelect_State = 0;

/** Player whose turn it is in the menus. */
Sint32 GActivePlayer = 0;

/** Mirror the picture, and left and right on the pads. */
Sint32 Cheat_FlipScreen = 0;

/** Give the skaters the size and the skills of children, who hardly ever bail. */
Sint32 Cheat_Kids = 0;

/** Loaded trick data shared with the skater logic. */
Uint8 *GTricks = 0;

/** Game mode, level and number of players of the current game. */
Sint32 GGame = GAME_CAREER;
Sint32 GLevel = 0;
Sint32 GNumberOfPlayers = 1;

/** The levels run by themselves, each for a short time. Nothing sets it. */
Sint32 GAutoTest = 0;

/** Skaters, level and mode of the automatic test, twice. Nothing uses them. */
Sint32 GAutoPlayer1 = 0;
Sint32 GAutoPlayer2 = 0;
Sint32 GAutoLevel = 0;
Sint32 GAutoGame = 0;
Sint32 GAutoPlayer1a = 0;
Sint32 GAutoPlayer2a = 0;
Sint32 GAutoLevela = 0;
Sint32 GAutoGamea = 0;

/** The word that HORSE is played for has been chosen. */
Sint32 GHorseWordChosen = 0;

/** Draw the level as a map; nothing sets the mode. */
Sint32 Mick_MapMode = 0;
Sint32 Mick_MapDoit = 0;

/**
 * Shows which mode, level and skaters the automatic test runs next, with the
 * debug font on a cleared screen.
 */
void DumpAutoTest(void)
{
    // Names of the game modes.
    static char *GameNames[] = {"NONE", "CAREER", "PRACTICE", "SINGLE", "SKATE", "TRICK", "HOOPS", "HORSE", "GRAFFITI", "TAG", "CONTEST"};
    DISPENV DispEnv;
    DRAWENV DrawEnv;
    char Temp[200];
    Sint32 n;

    SetDispMask(1);
    SetGraphDebug(0);
    FntLoad(0, 0);
    n = FntOpen(16, 120, 80, 64, 1, 1024);
    DrawSync(0);
    SetDefDrawEnv(&DrawEnv, 0, 0, SCREENWIDTH, SCREENHEIGHT);
    PutDrawEnv(&DrawEnv);
    if (GNumberOfPlayers == 1)
    {
        sprintf(Temp, "%s\n%s\n%s\n", GameNames[FrontEnd2_GameMode], Levels[FrontEnd2_SelectedLevel].pLevelName, Stats[FrontEnd2_SkaterManager.GetSkaterID(0)].Costumes[0].PSXName);
    }
    else
    {
        sprintf(Temp,
                "%s\n%s\n%s\n%s",
                GameNames[FrontEnd2_GameMode],
                Levels[FrontEnd2_SelectedLevel].pLevelName,
                Stats[FrontEnd2_SkaterManager.GetSkaterID(0)].Costumes[0].PSXName,
                Stats[FrontEnd2_SkaterManager.GetSkaterID(1)].Costumes[0].PSXName);
    }
    FntPrint(Temp);
    FntFlush(n);
}

/** Buttons that are held for a number of frames. The meaning and the names are a best guess. */
struct SAutoInput
{
    Sint16 Frames;
    Uint16 Buttons;
};

/**
 * Nothing uses this table. By its form it holds input for the automatic test. Which button each bit
 * stands for is not known.
 */
static SAutoInput AutoTestInput[] = {{5, 0}, {5, 0x10A}, {5, 0}, {5, 0x100}, {5, 0}, {5, 0x102}, {10, 0}, {-1, 0}};

/** Name of the restart point the automatic test is at, shown over the game. Nothing sets it. */
static char *pAutoTestRestartName = 0;

/** Why the level is to end, or ENDCODE_NONE while it goes on. */
EEndCode EndCode = ENDCODE_NONE;

/** Frames of the level so far. */
Sint32 TTime = 0;

/** Set to zero when a level starts. Nothing reads it. */
Sint32 EveryOther = 0;

/** Nothing uses it. */
Sint32 Restart = 0;

/** Height of the water, in fixed point; INT_MAX where there is none. */
Sint32 CurrentWaterLevel = INT_MAX;
Sint32 CurrentWaterLevel2 = INT_MAX;

/** Nothing uses it. */
Sint32 CurrentDualShockLevel = 2;

/** The level stands still while something is shown over it. */
Sint32 GameFrozen = 0;

/**
 * Cheats and debugging switches. Nothing reads the big head and slow motion ones, and nothing changes
 * those of the panel, the game information, the frame rate and the screenshots.
 */
Sint32 Cheat_PanelOn = 1;
Sint32 Cheat_LevelSelect = 0;
Sint32 Cheat_AutoTest = 0;
Sint32 Cheat_RestartSkip = 0;
Sint32 Cheat_GameInfo = 0;
Sint32 Cheat_FPS = 0;
Sint32 Cheat_Blood = 1;
Sint32 Cheat_BigHead = 0;
Sint32 Cheat_SlowMo = 0;
Sint32 Cheat_ScreenShots = 0;
Sint32 Cheat_SkateTeam = 0;

/** Bytes of primitives in the last frame. Nothing reads it. */
Sint32 PolyBufferBytesUsed = 0;

/** The music and the movies are stopped while a replay stands still. */
Sint32 MusicStopped = 0;

/** A vector of zeros. */
VECTOR Zero = {0, 0, 0, 0};

/** Bytes of the big heap that objects take. */
Sint32 TotalCClassUsage = 0;

/** How much the screen is darkened while the game is paused, up to 40. */
Sint32 Mick_Darkness = 0;

/** Full-screen viewport used by the single-screen mode (VIEWPORT_FULL). */
SViewport ApocalypseViewport = {SCREENWIDTH, SCREENHEIGHT, 0, 0, DefaultHither, DefaultYon, 0, 0, 0, 0};

/** Left half of the two-player horizontal layout. */
SViewport LeftViewport = {254, SCREENHEIGHT, 0, 0, DefaultHither, DefaultYon, 0, 0, 0, 0};

/** Right half of the two-player horizontal layout. */
SViewport RightViewport = {SCREENWIDTH, SCREENHEIGHT, 258, 0, DefaultHither, DefaultYon, 0, 0, 0, 0};

/** Top half of the two-player vertical layout. */
SViewport TopViewport = {SCREENWIDTH, 118, 0, 0, DefaultHither, DefaultYon, 0, 0, 0, 0};

/** Bottom half of the two-player vertical layout. */
SViewport BottomViewport = {SCREENWIDTH, SCREENHEIGHT, 0, 122, DefaultHither, DefaultYon, 0, 0, 0, 0};

/** Top-left quadrant of the four-way layout. */
SViewport TopLeftViewport = {256, 120, 0, 0, DefaultHither, DefaultYon, 0, 0, 0, 0};

/** Bottom-right quadrant of the four-way layout. */
SViewport BottomRightViewport = {SCREENWIDTH, SCREENHEIGHT, 256, 120, DefaultHither, DefaultYon, 0, 0, 0, 0};

/** Enlarged top-left viewport used by asymmetric layouts. */
SViewport TopLeftBigViewport = {304, 152, 0, 0, DefaultHither, DefaultYon, FullViewTanHalf, 0, 0, 0};

/** Small bottom-right viewport paired with TopLeftBigViewport. */
SViewport BottomRightBigViewport = {SCREENWIDTH, SCREENHEIGHT, 208, 88, DefaultHither, DefaultYon, 0, 0, 0, 0};

/** Active arrangement of the viewports. */
Sint32 ViewportMode = VIEWPORT_FULL;

/** Switch and position of a patch on the screen. Nothing uses them. */
Sint32 PatchOn = 0;
Sint32 PatchX = 16;
Sint32 PatchY = 150;

/** Stack pointer to go back to after a call that runs on the scratchpad stack. */
void *OldSP;

/** Level number that the level's script sets. */
Sint32 CurrentGameLevel;

/** Damage that the water does. Nothing reads it. */
Sint32 CurrentWaterDamage;

/** Nothing uses it. */
Sint32 CurrentDifficultyLevel;

/** Clock of the level: sixtieths of a second of game time since it started. */
Sint32 XFrames;

/** Length of this frame, 256 for one of the original speed, and its square. */
Sint32 TimeScale;
Sint32 TimeScaleSquared;

/** Where building primitives must stop. */
Uint8 *PolyBufferEnd;

/** RUN_ENDING while the run is over and the skaters are coming to a halt, otherwise RUN_GOING. */
Sint32 GState;

/** Frames left of the wait at the end of a run, and how fast the camera turns in it. */
Sint32 GSpin;
Sint32 GSpinSpeed;

/**
 * The wait at the end of a run: the frames it takes, those left from which X ends it
 * in HORSE, those left from which the camera turns in the other games, and how fast
 * the camera turns.
 */
enum { RUN_END_TIME = 80, SKIP_TIME = 60, SPIN_TIME = 40, SPIN_SPEED = 64 };

/** Vertical blank at which the frame started. */
Sint32 GStartTime;

/** Texture region of each skater's model. */
Sint32 GSkaterRegion[2];

/**
 * State of a game of HORSE: whose turn it is, whether a score is being set or
 * beaten, the score to beat, whether the turn's menu was shown, the restart
 * point, the letters of each player, the cursor and the wait of the name
 * entry, and whether the second pad is ignored.
 */
Sint32 GHorsePlayer;
Sint32 GHorseMode;
Sint32 GHorseScore;
Sint32 GHorseDoneStart;
Sint32 GHorseRestart;
Sint32 GHorseLetters[2];
Sint32 GHorseCursorPos;
Sint32 GHorseWaitTime;
Sint32 GHorseClearInput2;

/** What is already done in the level: letters and tape, the level's own flags, cash icons. */
char GVideoFlags;
char GVideoFlagMask;
Sint32 GVideoMoneyMask[2];

/** Tables in the trick file, and the tricks that each player's skater can do. */
Sint16 *GTricksKeys;
Sint16 *GGrindTricksList;
Sint16 *GBailsList;
Sint16 *GTrickTable1;
Sint16 *GTrickTable2;
Sint16 *GAllTricks;
Sint16 *GMcSqueebTricks;

/** Ignore the first or second pad. */
Sint32 GClear1;
Sint32 GClear2;

/** The skater of each player: the one that was built, and the one in the level. */
CustomSkater *GCustomSkater[MaxSkatersInLevel];
CBruce *GSkater[MaxSkatersInLevel];

/** The arrow of a game of tag. */
CIcon3d *pIcon3d;

/** Three pairs beside the state of a two-player game. Nothing uses them. */
Sint32 G2PSpare1[2];
Sint32 G2PSpare2[2];
Sint32 G2PSpare3[2];

/** The time of a two-player game has been asked for, and the time chosen. */
Sint32 G2PDoneStart;
Sint32 G2PTime;

/** Counts of the models and the primitives drawn. Nothing uses them. */
Sint32 GRenderedInvisible;
Sint32 GRenderedCulled;
Sint32 GRenderedFast;
Sint32 GRenderedNonRotated;
Sint32 GRenderedRotated;
Sint32 NumPolyF3;
Sint32 NumPolyFT3;
Sint32 NumPolyG3;
Sint32 NumPolyGT3;
Sint32 NumPolyF4;
Sint32 NumPolyFT4;
Sint32 NumPolyG4;
Sint32 NumPolyGT4;
Sint32 NumSetTile;
Sint32 NumTile1;
Sint32 NumOther;

/** The camera is close to the skater. */
Sint32 CloseCam;

/** Nothing uses it. */
Sint32 PrimitiveCount;

/** XFrames in 24.8 fixed point. */
Sint32 XFramesShifted;

/** Vertical blanks that each of the last frames took, and when the last one ended. */
Sint32 FPS[FPSFRAMES];
Sint32 LastXblanks;

/** Longest frame, in vertical blanks, that larger steps make up for; with longer ones the game slows down. */
enum { MaxFrameBlanks = 5 };

/** Nothing uses these three. */
Sint32 Profile_Bop;
Sprite *pSpecialSprite;
Sint32 DemoSize;

/** Mark in scratchpad RAM of the program that starts the game again. */
enum { ReturnedFromOtherProgram = 0xDEADBEEF };

/** Stack given to a program that replaces the game: the end of memory. */
enum { LoadedStackTop = 0x801fe000, LoadedStackSize = 0x1ff0 };

/** The display stack starts 16 words below the end of scratchpad RAM. */
static const unsigned long DisplayStackAddress = (unsigned long)getScratchAddr(ScratchpadDisplayStack);

/**
 * Restarts the wait before the attract demo.  It does nothing, but is called
 * when the pads are initialized or a button is pressed, and when the title
 * screen or a game starts.
 */
void ResetMainDemoTimer(void)
{
}

/**
 * Allocates a zeroed object from the high end of the big heap. Charges
 * the rounded request and one allocator word to TotalCClassUsage.
 *
 * @param size  Buffer size in bytes.
 * @return The zeroed storage.
 */
void *CClass::operator new(Uint32 size) throw()
{
    void *pnew = Mem_New(size, SMALLHEAP, 1);
    size = (size + 3) & ~3;
    Uint32 *p = (Uint32 *)pnew;
    for (Sint32 i = 0; i < size / sizeof(*p); i++)
    {
        *p++ = 0;
    }
    TotalCClassUsage += size + MemAllocationOverhead;
    return pnew;
}

/**
 * Frees the allocation and subtracts the drop in Used[BIGHEAP] from
 * TotalCClassUsage.
 *
 * @param p  CClass allocation to release.
 */
void CClass::operator delete(void *p)
{
    Sint32 Before = Used[BIGHEAP];
    Mem_Delete(p);
    Before -= Used[BIGHEAP];
    TotalCClassUsage -= Before;
}

/**
 * Recomputes the active polygon buffer end from the current double buffer.
 * PolyBufferEnd is set 256 bytes short of the end of the buffer's primitive
 * area, so primitive builders can check for room before writing.
 */
void CalcPolyBufferEnd(void)
{
    const Sint32 PolyBufferReserve = 256;
    PolyBufferEnd = (Uint8 *)((Uint32)(pDoubleBuffer->Polys + POLYBUFFERSIZE - PolyBufferReserve) & DbCachedAddressMask);
}

/**
 * Services the development host at the end of each frame.  It does nothing.
 */
void PollHost(void)
{
}

/**
 * Ends the current game.  Fades out the XA music.  In a graffiti game with
 * unequal tag counts, and in a game of tag that was being played, updates each
 * player's wins, losses and streak; graffiti also keeps the best tag counts.
 * If the run is still going, the game-over spin starts and the second
 * skater's lean is cleared.
 */
void Game_Over(void)
{
    Redbook_XABeginFade();

    if (GGame == GAME_GRAFFITI)
    {
        if (GSkater[1]->mTags != GSkater[0]->mTags)
        {
            // The winner starts a new streak or extends the current one.
            // The loser's negative streak tracks the same run of games.
            if (GSkater[0]->mTags < GSkater[1]->mTags)
            {
                ++GWins2;
                ++GLosses1;
                if (GStreak2 < 0)
                    GStreak2 = 1;
                else
                    ++GStreak2;
                GStreak1 = -GStreak2;
            }
            else
            {
                ++GWins1;
                ++GLosses2;
                if (GStreak1 < 0)
                    GStreak1 = 1;
                else
                    ++GStreak1;
                GStreak2 = -GStreak1;
            }

            if (GHighTags1 < GSkater[0]->mTags) GHighTags1 = GSkater[0]->mTags;
            if (GHighTags2 < GSkater[1]->mTags) GHighTags2 = GSkater[1]->mTags;
        }
    }

    if (GGame == GAME_TAG && TagMode == TAG_PLAYING)
    {
        // The skater with more time left has won.
        if (GSkater[1]->mPlayTime > GSkater[0]->mPlayTime)
        {
            ++GWins2;
            ++GLosses1;
            if (GStreak2 < 0)
                GStreak2 = 1;
            else
                ++GStreak2;
            GStreak1 = -GStreak2;
        }
        else
        {
            ++GWins1;
            ++GLosses2;
            if (GStreak1 < 0)
                GStreak1 = 1;
            else
                ++GStreak1;
            GStreak2 = -GStreak1;
        }
    }

    if (GState == RUN_GOING)
    {
        GState = RUN_ENDING;
        GSpin = RUN_END_TIME;
        GSpinSpeed = SPIN_SPEED;

        if (GSkater[1] != 0)
        {
            GSkater[1]->mLeanAngle = 0;
        }
    }
}

/** How dark the screen gets while the game is paused. */
enum { PauseDarkness = 40 };

/**
 * Darkens the whole screen while the game is paused.
 * Builds a semi-transparent POLY_F4 (flat shaded quad) covering the entire
 * screen (0,0)-(512,240) with RGB = Mick_Darkness (increasing each call by 4,
 * max PauseDarkness), and a DR_TPAGE selecting subtractive blending.  Both are linked
 * into the second panel ordering-table entry, the DR_TPAGE ahead of the quad.
 * Nothing is drawn when the polygon buffer is full.
 */
void Mick_Darken(void)
{
    Uint32 *OTPos = pDoubleBuffer->PanelOT + 1;

    if (Mick_Darkness < PauseDarkness) Mick_Darkness += 4;

    POLY_F4 *aPoly = (POLY_F4 *)pPoly;
    DR_TPAGE *ptpage = (DR_TPAGE *)(aPoly + 1);
    Uint8 *newppoly = (Uint8 *)(ptpage + 1);
    if (newppoly <= PolyBufferEnd)
    {
        pPoly = (Uint32 *)newppoly;

        setPolyF4(aPoly);
        setSemiTrans(aPoly, 1);
        setRGB0(aPoly, Mick_Darkness, Mick_Darkness, Mick_Darkness);

        aPoly->x0 = 0;
        aPoly->x1 = SCREENWIDTH;
        aPoly->y0 = 0;
        aPoly->y1 = 0;
        aPoly->x2 = 0;
        aPoly->x3 = SCREENWIDTH;
        aPoly->y2 = SCREENHEIGHT;
        aPoly->y3 = SCREENHEIGHT;
        addPrim(OTPos, aPoly);

        ptpage->tag = FadePageTag;
        ptpage->code[0] = FadeSubtractiveMode;
        addPrim(OTPos, ptpage);
    }
}

/**
 * Uploads an 8-bit BMP image held in memory to VRAM.  The palette is
 * converted to 15-bit colors and loaded as a 256-entry color table: an entry
 * with red and blue above 247 and no green becomes the transparent color 0,
 * and an entry whose channels are all below 8 (black after the conversion)
 * becomes PaletteOpaqueBlack so it stays opaque.  The bottom-up pixel rows
 * are then copied top-down into a temporary buffer, each row padded to a
 * multiple of four with the transparent index, and loaded as the image.
 *
 * @param pData  BMP file image, starting at its file header.
 * @param x  VRAM X coordinate for the pixel data.
 * @param y  VRAM Y coordinate for the pixel data.
 * @param ClutX  VRAM X coordinate for the uploaded color table.
 * @param ClutY  VRAM Y coordinate for the uploaded color table.
 */
void DownloadBMP(char *pData, Sint32 x, Sint32 y, Sint32 ClutX, Sint32 ClutY)
{
    const BmpHeader *header = (const BmpHeader *)pData;
    Sint32 w = header->Width[0];
    Sint32 h = header->Height[0];

    Sint32 colors = header->ColorsUsed[0];
    if (colors == 0) colors = Bmp8PaletteSize;

    Sint32 transparent_color = 0;
    Uint16 colorTab[Bmp8PaletteSize];
    char *pColor = pData + sizeof(BmpHeader);
    for (Sint32 i = 0; i < colors; i++)
    {
        Uint16 r, g, b;
        b = pColor[0];
        g = pColor[1];
        r = pColor[2];
        if (b >= Bmp8MagentaLevel && g == 0 && r >= Bmp8MagentaLevel)
        {
            transparent_color = i;
            colorTab[i] = 0;
        }
        else
        {
            b >>= 3;
            g >>= 3;
            r >>= 3;
            if (b == 0 && g == 0 && r == 0)
                colorTab[i] = PaletteOpaqueBlack;
            else
                colorTab[i] = (b << 10) + (g << 5) + r;
        }
        pColor += Bmp8PaletteEntryBytes;
    }

    RECT r;
    r.x = ClutX;
    r.y = ClutY;
    r.w = Bmp8PaletteSize;
    r.h = 1;
    LoadImage(&r, (unsigned long *)colorTab);
    DrawSync(0);

    Sint32 pad = w % 4;
    if (pad > 0) pad = 4 - pad;
    w += pad;

    char *data = (char *)Mem_New((w + 3) * h, BIGHEAP, 1);
    char *in = pData + sizeof(BmpHeader) + colors * Bmp8PaletteEntryBytes;
    char *out = data + (h - 1) * w;
    for (Sint32 j = 0; j < h; j++)
    {
        for (Sint32 i = 0; i < w - pad; i++)
            *out++ = *in++;

        for (Sint32 i = 0; i < pad; i++)
        {
            *out++ = transparent_color;
            in++;
        }
        out -= w * 2;
    }

    r.x = x;
    r.y = y;
    r.w = w / 2;
    r.h = h;
    LoadImage(&r, (unsigned long *)data);
    DrawSync(0);
    Mem_Delete(data);
}

/**
 * Upload a 4-bit BMP picture and its palette to video memory.  Magenta
 * becomes the transparent entry, and black is made opaque.  The rows are
 * stored from the bottom up with the two pixels of each byte exchanged, so
 * both are turned round; rows are padded to four bytes with the transparent
 * entry.
 *
 * @param pData  BMP file, starting with its file header.
 * @param x  Left edge in video memory.
 * @param y  Top edge in video memory.
 * @param ClutX  Position of the palette in video memory.
 * @param ClutY  Row of the palette in video memory.
 */
void Download4BitBMP(char *pData, Sint32 x, Sint32 y, Sint32 ClutX, Sint32 ClutY)
{
    Uint16 colorTab[Palette16ColorCount];
    RECT r;
    const BmpHeader *pHeader = (const BmpHeader *)pData;
    Sint32 PixelWidth = pHeader->Width[0];
    Sint32 Height = pHeader->Height[0];
    Sint32 Width = PixelWidth >> 1;
    Sint32 colors = pHeader->ColorsUsed[0];
    if (colors == 0) colors = Palette16ColorCount;

    char *pColor = pData + sizeof(BmpHeader);
    Sint32 transparent_color = 0;
    for (Sint32 i = 0; i < colors; i++)
    {
        Uint32 Blue = pColor[0];
        Uint32 Green = pColor[1];
        Uint32 Red = pColor[2];
        if (Blue >= Bmp8MagentaLevel && Green == 0 && Red >= Bmp8MagentaLevel)
        {
            transparent_color = i;
            colorTab[i] = 0;
        }
        else
        {
            Blue >>= 3;
            Green >>= 3;
            Red >>= 3;
            if (Blue == 0 && Green == 0 && Red == 0)
                colorTab[i] = PaletteOpaqueBlack;
            else
                colorTab[i] = Red + ((Blue << 10) + (Green << 5));
        }
        pColor += Bmp8PaletteEntryBytes;
    }
    r.x = ClutX;
    r.y = ClutY;
    r.w = Palette16ColorCount;
    r.h = 1;
    LoadImage(&r, (unsigned long *)colorTab);
    DrawSync(0);

    Sint32 pad = 4 - Width % 4;
    if (pad == 4) pad = 0;
    Width += pad;
    char *data = (char *)Mem_New((Width + 3) * Height, BIGHEAP, 1);
    char *in = pData + sizeof(BmpHeader) + colors * Bmp8PaletteEntryBytes;
    char *out = data + (Height - 1) * Width;
    for (Sint32 row = 0; row < Height; row++)
    {
        for (Sint32 i = 0; i < Width - pad; i++)
        {
            Uint8 Pixels = *in++;
            *out++ = (Pixels >> 4) + (Pixels << 4);
        }
        for (Sint32 j = 0; j < pad; j++)
        {
            *out++ = transparent_color;
            in++;
        }
        out -= Width * 2;
    }
    r.x = x;
    r.y = y;
    r.w = Width / 2;
    r.h = Height;
    LoadImage(&r, (unsigned long *)data);
    DrawSync(0);
    Mem_Delete(data);
}

/**
 * Replace a texture in VRAM with a picture from a BMP file.  The picture takes
 * the place and the palette of the texture, so it must have the same size and
 * number of colors.
 *
 * @param Checksum  Checksum of the loaded texture to replace.
 * @param pFile  Name of the BMP file to load.
 */
void ReplaceTexture(Uint32 Checksum, char *pFile)
{
    Texture *pTexture = Spool_FindTextureEntry(Checksum);
    if (pTexture == 0) return;

    Sint32 X = pTexture->x;
    Sint32 Y = pTexture->y;
    char *buf = (char *)Mem_New(FileIO_Open(pFile), BIGHEAP, 1);
    FileIO_Load(buf);
    FileIO_Sync();
    if (pTexture->pPalette->flags & PALETTE_256_ENTRY)
        DownloadBMP(buf, X, Y, Pal256X, Pal256Y + pTexture->pPalette->slot);
    else
        Download4BitBMP(buf, X, Y, Pal16X, Pal16Y + pTexture->pPalette->slot);
    Mem_Delete(buf);
}

/**
 * Mirror the primitives linked into the ordering table of the frame.  The
 * chain is walked from the table's last entry to the end marker, skipping
 * empty link entries; triangles, quads, lines and single pixels are reflected
 * across the screen width, and other primitives are left alone.
 * Display_Viewport calls this when the flip-screen cheat is on.
 */
void FlipPrimitives(void)
{
    // DrawMode is what the mask leaves of the draw mode's command.
    enum { EndOfChain = 0xffffff, PrimitiveMask = 0x7c, DrawMode = 0x60 };

    P_TAG *pPrim = (P_TAG *)pDoubleBuffer->PanelOT[Db_OTSize() - 1];

    // DMA links hold 24-bit addresses. All ones ends the chain.
    while (pPrim != (P_TAG *)EndOfChain)
    {
        if (pPrim->len == 0)
        {
            pPrim = (P_TAG *)pPrim->addr;
        }
        else
        {
            P_TAG *pLink = pPrim;
            if ((pPrim->code & PrimitiveMask) == DrawMode && pPrim->len >= 3) pPrim = (P_TAG *)((DR_TPAGE *)pPrim + 1);

            // Ignore modulation and semi-transparency when decoding the packet.
            switch (pPrim->code & PrimitiveMask)
            {
            case Tile1Code:
            {
                TILE_1 *pTile = (TILE_1 *)pPrim;
                pTile->x0 = SCREENWIDTH - pTile->x0;
                break;
            }
            case LineG2Code:
            {
                LINE_G2 *pLine = (LINE_G2 *)pPrim;
                pLine->x0 = SCREENWIDTH - pLine->x0;
                pLine->x1 = SCREENWIDTH - pLine->x1;
                break;
            }
            case LineF2Code:
            {
                LINE_F2 *pLine = (LINE_F2 *)pPrim;
                pLine->x0 = SCREENWIDTH - pLine->x0;
                pLine->x1 = SCREENWIDTH - pLine->x1;
                break;
            }
            case PolyF3Code:
            {
                POLY_F3 *pF3 = (POLY_F3 *)pPrim;
                pF3->x0 = SCREENWIDTH - pF3->x0;
                pF3->x1 = SCREENWIDTH - pF3->x1;
                pF3->x2 = SCREENWIDTH - pF3->x2;
                break;
            }
            case PolyFT3Code:
            {
                POLY_FT3 *pFT3 = (POLY_FT3 *)pPrim;
                pFT3->x0 = SCREENWIDTH - pFT3->x0;
                pFT3->x1 = SCREENWIDTH - pFT3->x1;
                pFT3->x2 = SCREENWIDTH - pFT3->x2;
                break;
            }
            case PolyG3Code:
            {
                POLY_G3 *pG3 = (POLY_G3 *)pPrim;
                pG3->x0 = SCREENWIDTH - pG3->x0;
                pG3->x1 = SCREENWIDTH - pG3->x1;
                pG3->x2 = SCREENWIDTH - pG3->x2;
                break;
            }
            case PolyGT3Code:
            {
                POLY_GT3 *pGT3 = (POLY_GT3 *)pPrim;
                pGT3->x0 = SCREENWIDTH - pGT3->x0;
                pGT3->x1 = SCREENWIDTH - pGT3->x1;
                pGT3->x2 = SCREENWIDTH - pGT3->x2;
                break;
            }
            case PolyF4Code:
            {
                POLY_F4 *pF4 = (POLY_F4 *)pPrim;
                pF4->x0 = SCREENWIDTH - pF4->x0;
                pF4->x1 = SCREENWIDTH - pF4->x1;
                pF4->x2 = SCREENWIDTH - pF4->x2;
                pF4->x3 = SCREENWIDTH - pF4->x3;
                break;
            }
            case PolyFT4Code:
            {
                POLY_FT4 *pFT4 = (POLY_FT4 *)pPrim;
                pFT4->x0 = SCREENWIDTH - pFT4->x0;
                pFT4->x1 = SCREENWIDTH - pFT4->x1;
                pFT4->x2 = SCREENWIDTH - pFT4->x2;
                pFT4->x3 = SCREENWIDTH - pFT4->x3;
                break;
            }
            case PolyG4Code:
            {
                POLY_G4 *pG4 = (POLY_G4 *)pPrim;
                pG4->x0 = SCREENWIDTH - pG4->x0;
                pG4->x1 = SCREENWIDTH - pG4->x1;
                pG4->x2 = SCREENWIDTH - pG4->x2;
                pG4->x3 = SCREENWIDTH - pG4->x3;
                break;
            }
            case PolyGT4Code:
            {
                POLY_GT4 *pGT4 = (POLY_GT4 *)pPrim;
                pGT4->x0 = SCREENWIDTH - pGT4->x0;
                pGT4->x1 = SCREENWIDTH - pGT4->x1;
                pGT4->x2 = SCREENWIDTH - pGT4->x2;
                pGT4->x3 = SCREENWIDTH - pGT4->x3;
                break;
            }
            }
            pPrim = (P_TAG *)pLink->addr;
        }
    }
}

/** Brightest shadow, from which the brightness of the skater is taken off. */
enum { MaxShadowShade = 31 };

/**
 * Render one camera viewport: the environment, the skaters, the gameplay
 * objects, effects, and background.  A one-player
 * skater with a shadow is drawn a second time, flattened along the normal of
 * the ground below.  In a game of tag the skater who is it gets an arrow that
 * points at the other one.
 *
 * @param pViewport  Projection and screen bounds for this render pass.
 * @param ViewportNumber  Camera and ordering-table slice used by the viewport.
 * @return Nothing, though a number is declared.
 */
Sint32 Display_Viewport(SViewport *pViewport, Sint32 ViewportNumber)
{
    if (Career_GetCheat(CHEAT_WIREFRAME)) M3d_WireframeMode = WIREFRAME_JUST;
    if (GNumberOfPlayers == 2) M3d_WireframeMode = WIREFRAME_NONE;

    Camera_CurrentMikeCamera = ViewportNumber;

    pDoubleBuffer->ViewportOT = &pDoubleBuffer->OrderingTable[ViewportNumber * OTSIZE];
    M3d_RenderSetup(&MikeCamera[ViewportNumber], pViewport, pDoubleBuffer->ViewportOT);

    if (GSkater[ViewportNumber]->mPos.vy >= SKATER_IN_POOL_Y)
        ChangePoolPushback(true, GenerateRegion);
    else
        ChangePoolPushback(false, GenerateRegion);

    Mick_MapDoit = Mick_MapMode;
    M3d_Render(EnviroList);
    Mick_MapDoit = 0;
    M3d_Render(EnvironmentalObjectList);

    // Spider-Man is never drawn as a wireframe.
    if (Stats[GSkater[0]->mSkaterType].Flags & SKATER_BLOODLESS) M3d_WireframeMode = WIREFRAME_NONE;

    OldSP = (void *)SetSp(DisplayStackAddress);
    GSkater[0]->TempTransform();
    if (GSkater[1] != 0) GSkater[1]->TempTransform();
    SetSp((unsigned long)OldSP);

    GSkater[0]->HandleBloodSplat();
    if (GSkater[1] != 0) GSkater[1]->HandleBloodSplat();

    Sint32 t1 = M3d_OTPushback;
    Sint32 t2 = M3d_OTPushback2;
    Sint32 t3 = M3d_OTPushback3;
    M3d_OTPushback = -64;
    if (GSkater[0]->mPhysicsState != PHYSICS_ON_GROUND && GSkater[0]->mInBail == 0)
    {
        M3d_OTPushback2 = 128;
    }
    else
    {
        M3d_OTPushback2 = 0;
    }
    M3d_OTPushback3 = 64;

    if (Cheat_30) GSkater[0]->mShadowLights = 0;
    Uint8 DoShadow = GSkater[0]->mShadowLights;
    GSkater[0]->mShadowLights = 0;

    // The skaters are drawn one at a time, each with its board in place.
    CItem *pTempNextItem = MechList->mNextItem;
    MechList->mNextItem = 0;
    GSkater[0]->ShiftBoard(GSkater[0]->mBoardShift);
    M3d_Render(GSkater[0]);
    if (GSkater[1] != 0)
    {
        GSkater[1]->ShiftBoard(GSkater[1]->mBoardShift);
        M3d_Render(GSkater[1]);
    }
    MechList->mNextItem = pTempNextItem;
    GSkater[0]->mShadowLights = DoShadow;

    if (GNumberOfPlayers == 1 && DoShadow)
    {
        MATRIX SheerMatrix;
        VECTOR zero;
        // Something else was kept here that nothing uses any more. What it was is a best guess.
        MATRIX Rotation;
        VECTOR Normal;

        zero.vx = zero.vy = zero.vz = 0;
        TransMatrix(&SheerMatrix, &zero);
        SheerMatrix.m[0][0] = ONE;
        SheerMatrix.m[0][1] = 0;
        SheerMatrix.m[0][2] = 0;
        SheerMatrix.m[1][0] = -(GSkater[0]->mShadowNormal.vx << FRACBITS) / GSkater[0]->mShadowNormal.vy;
        SheerMatrix.m[1][1] = 0;
        SheerMatrix.m[1][2] = -(GSkater[0]->mShadowNormal.vz << FRACBITS) / GSkater[0]->mShadowNormal.vy;
        SheerMatrix.m[2][0] = 0;
        SheerMatrix.m[2][1] = 0;
        SheerMatrix.m[2][2] = ONE;
        MulMatrix(&SheerMatrix, &GSkater[0]->mRotationMatrix);
        GSkater[0]->mRotationMatrix = SheerMatrix;

        CVector OldPos = GSkater[0]->mPos;
        GSkater[0]->mPos = GSkater[0]->mShadowPos;
        M3d_BuildTransform(GSkater[0]);
        Patch_Black = 1;

        // The brighter the skater, the darker the shadow.
        Sint32 bright = GSkater[0]->mBrightness / 2;
        bright /= 4;
        bright = (MaxShadowShade - bright) / 2;
        if (bright < 0) bright = 0;
        if (bright > MaxShadowShade) bright = MaxShadowShade;
        GShadowColor = (bright << 16) | (bright << 8) | bright;
        M3d_RenderSuperQuick(MechList);
        Patch_Black = 0;
        GSkater[0]->mPos = OldPos;
    }

    OldSP = (void *)SetSp(DisplayStackAddress);
    GSkater[0]->TempRestore();
    if (GSkater[1] != 0) GSkater[1]->TempRestore();
    SetSp((unsigned long)OldSP);

    M3d_OTPushback = t1;
    M3d_OTPushback2 = t2;
    M3d_OTPushback3 = t3;

    Bit_Display();
    M3d_Render(BaddyList);
    M3d_Render(PowerUpList);
    if (ViewportMode == VIEWPORT_FULL && !Cheat_30)
    {
        M3d_RenderBackground(BackgroundList);
    }

    if (GGame == GAME_TAG && TagMode == TAG_PLAYING && pTag_It == GSkater[ViewportNumber])
    {
        CBruce *pFrom = pTag_It;
        CBruce *pTo = pTag_NotIt;

        CVector Front = pFrom->mPos - pFrom->mpCamera->mPos;
        Front.vy = 0;
        M3dUtils_NormaliseVector(&Front);
        CVector Dir = pTo->mPos - pFrom->mPos;
        Dir.vy = 0;
        M3dUtils_NormaliseVector(&Dir);
        Sint32 TargetAngle = (QuarterTurn - ratan2(Dir.vz, Dir.vx)) & AngleMask;
        Sint32 SkaterAngle = (QuarterTurn - ratan2(Front.vz, Front.vx)) & AngleMask;
        pIcon3d->mAngles.vy = (TargetAngle - SkaterAngle) & AngleMask;
        pIcon3d->Display();
    }

    M3d_RenderCleanup();
    if (Cheat_FlipScreen && GNumberOfPlayers == 1)
    {
        FlipPrimitives();
    }
    M3d_WireframeMode = WIREFRAME_NONE;
}

/**
 * Draws a flat-shaded quad (POLY_F4) primitive.
 * The corners are given in order around the quad; the third corner is stored
 * as POLY_F4 vertex 3 and the fourth as vertex 2.  X1 and X2, and Y2 and Y3,
 * are each increased by one.
 * Links the primitive into the first ordering-table entry and advances pPoly.
 *
 * @param X0  First corner X coordinate.
 * @param Y0  First corner Y coordinate.
 * @param X1  Second corner X coordinate.
 * @param Y1  Second corner Y coordinate.
 * @param X2  Third corner X coordinate.
 * @param Y2  Third corner Y coordinate.
 * @param X3  Fourth corner X coordinate.
 * @param Y3  Fourth corner Y coordinate.
 * @param c  Color; its high byte does not count, as the command takes its place.
 */
void Draw_Rect(Sint32 X0, Sint32 Y0, Sint32 X1, Sint32 Y1, Sint32 X2, Sint32 Y2, Sint32 X3, Sint32 Y3, Sint32 c)
{
    POLY_F4 *pF4 = (POLY_F4 *)pPoly;
    Uint8 *newppoly = (Uint8 *)(pF4 + 1);
    // The color shares its word with the command, which is set further down.
    *(Sint32 *)&pF4->r0 = c;

    pF4->x0 = X0;
    pF4->y0 = Y0;
    pF4->x1 = X1 + 1;
    pF4->y1 = Y1;
    pF4->x3 = X2 + 1;
    pF4->y3 = Y2 + 1;
    pF4->x2 = X3;
    pF4->y2 = Y3 + 1;

    SetPolyF4(pF4);
    addPrim(pDoubleBuffer->OrderingTable, pPoly);
    pPoly = (Uint32 *)newppoly;
}

/**
 * Draws a black filled rectangle by calling Draw_Rect with the four corner
 * coordinates computed from (x, y, w, h).  The high byte of the color has no
 * effect.
 *
 * @param x  Left screen coordinate.
 * @param y  Top screen coordinate.
 * @param w  Width in pixels.
 * @param h  Height in pixels.
 */
void BlackOut(Sint32 x, Sint32 y, Sint32 w, Sint32 h)
{
    Draw_Rect(x, y, x + w, y, x + w, y + h, x, y + h, 0x40000000);
}

/**
 * Updates the active camera and viewport layout, draws the game and panel
 * overlays, and updates the front end that lies over them.  The bytes of
 * primitives are counted for the frame.
 */
void Display(void)
{
    // The Select button was up since the view last changed.
    static Sint32 Released = 1;

    if (pAutoTestRestartName)
    {
        Mess_SetRGB(255, 0, 0, 0);
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_DrawText(256, 60, pAutoTestRestartName, 0);
    }

    if (Cheat_30)
    {
        M3d_FadeColour = DbBlackSky;
        Db_SkyColor = 0;
        Db_UpdateSky();
    }

    ApocalypseViewport.Zoom = CAMERA_FIRST->GetZoom();

    if (!GameFrozen || Cheat_ScreenShots)
    {
        Ob_AI(&CameraList);
    }

    if (!Cheat_ScreenShots)
    {
        if (Pad[0].Select.Pressed)
        {
            if (Released)
            {
                Released = 0;
                if (GNumberOfPlayers == 2 && GGame != GAME_HORSE && GGame != GAME_CONTEST)
                {
                    ViewportMode++;
                    if (ViewportMode > VIEWPORT_CORNERS)
                    {
                        ViewportMode = VIEWPORT_FULL;
                    }
                }
                else
                {
                    CloseCam ^= 1;
                }
            }
        }
        else
        {
            Released = 1;
        }

        if (Pad[1].Select.Triggered)
        {
            Pad[1].Select.Triggered = 0;
            ViewportMode++;
            if (ViewportMode > VIEWPORT_CORNERS)
            {
                ViewportMode = VIEWPORT_FULL;
            }
        }
    }

    if (GNumberOfPlayers == 2 && ViewportMode == VIEWPORT_FULL && GGame != GAME_HORSE && GGame != GAME_CONTEST)
    {
        ViewportMode = VIEWPORT_LEFT_RIGHT;
    }

    // Textures that move on the taxi and the bull.
    Sint32 Region = Spool_FindRegion("c_taxi");
    if (Region != NoRegion) M3d_PreprocessWibblyTextures(Region);
    Region = Spool_FindRegion("c_bull");
    if (Region != NoRegion) M3d_PreprocessWibblyTextures(Region);

    switch (ViewportMode)
    {
    case VIEWPORT_FULL:
        if (!GameFrozen)
        {
            if (CloseCam)
            {
                camDist = 386;
                camPitch = 30;
                camYOffset = -160;
            }
            else
            {
                camDist = DefaultCamDist;
                camPitch = DefaultCamPitch;
                camYOffset = DefaultCamYOffset;
            }
        }
        Display_Viewport(&ApocalypseViewport, 0);
        break;

    case VIEWPORT_LEFT_RIGHT:
        if (!GameFrozen)
        {
            camDist = 286;
            camPitch = 118;
            camYOffset = -140;
        }
        BlackOut(254, 0, 4, SCREENHEIGHT);
        Display_Viewport(&LeftViewport, 0);
        Display_Viewport(&RightViewport, 1);
        break;

    case VIEWPORT_TOP_BOTTOM:
        if (!GameFrozen)
        {
            camDist = 450;
            camPitch = 60;
            camYOffset = -120;
        }
        BlackOut(0, 118, SCREENWIDTH, 4);
        Display_Viewport(&TopViewport, 0);
        Display_Viewport(&BottomViewport, 1);
        break;

    case VIEWPORT_CORNERS:
        if (!GameFrozen)
        {
            camDist = 642;
            camPitch = 32;
            camYOffset = -172;
        }
        BlackOut(256, 0, 256, 120);
        BlackOut(0, 120, 256, 120);
        Display_Viewport(&TopLeftViewport, 0);
        Display_Viewport(&BottomRightViewport, 1);
        break;

    case VIEWPORT_BIG_CORNERS:
        if (!GameFrozen)
        {
            camDist = 610;
            camPitch = 0;
            camYOffset = -200;
        }
        BlackOut(304, 0, 208, 88);
        BlackOut(0, 152, 208, 88);
        Display_Viewport(&TopLeftBigViewport, 0);
        Display_Viewport(&BottomRightBigViewport, 1);
        break;
    }

    if (!Cheat_Light) Panel_Display();
    Pad_Restore();
    Front_Update();
    Pad_Remap();
    Front_Display();
    Mess_Display();

    if (!GSkater[1])
    {
        if (GSkater[0]->mManual && GSkater[0]->mKeepManual)
        {
            Panel_BalanceUD(GSkater[0]->mManualLean, BalanceLimit, 30, 200, 120, BalanceLineColor, BalanceMarkerColor);
        }
    }
    else
    {
        if (GSkater[0]->mManual && GSkater[0]->mKeepManual)
        {
            Panel_BalanceUD(GSkater[0]->mManualLean, BalanceLimit, 25, 80, 120, BalanceLineColor, BalanceMarkerColor);
        }
        if (GSkater[1]->mManual && GSkater[1]->mKeepManual)
        {
            Panel_BalanceUD(GSkater[1]->mManualLean, BalanceLimit, 25, 336, 120, BalanceLineColor, BalanceMarkerColor);
        }
    }

    if (GamePaused && Status != STATUS_STARTHORSE)
    {
        Mick_Darken();
    }
    else
    {
        Mick_Darkness = 0;
    }

    Flash_Display();

    PolyBufferBytesUsed = ((Uint32)pPoly & DbCachedAddressMask) - ((Uint32)pDoubleBuffer->Polys & DbCachedAddressMask);
}

/** Nothing uses it. */
static Sint32 FPSShown = 0;

/** Entry of FPS that the next frame fills. */
Sint32 FPSIndex = 0;

/** Bottom of the list of light settings. Nothing sets it. */
Sint32 MickY = 0;

/** A line of the list of light settings: its name and its value. */
struct SMod
{
    char *pName;
    Sint32 Value;
};

// clang-format off
/** The ambient light and the three lamps of the level. Nothing uses them. */
static SMod Mods[] =
{
    {"Amb", 0}, {"  R", 0}, {"  G", 0}, {"  B", 0},
    {"Bot", 0}, {"  R", 0}, {"  G", 0}, {"  B", 0},
    {"Top", 0}, {"  R", 0}, {"  G", 0}, {"  B", 0},
    {"Mid", 0}, {"  R", 0}, {"  G", 0}, {"  B", 0},
    {"Ang", 0}
};
// clang-format on

/** Length of this frame in frames of the original speed, 20.12 fixed point. */
Sint32 FrameTime = 0;

/** The same in whole frames, which nothing reads, and the sixtieths left over. */
Sint32 LastFrameLength = 0;
Sint32 Remaining60ths = 0;

/** Run the game a quarter faster. */
Sint32 Cheat_Faster = 0;

/**
 * Draws the list of light settings. It does nothing.
 */
void Font_Display(void)
{
}

/**
 * Starts the measuring of the frame time as if the last frames had been of
 * normal speed.
 *
 * @return Nothing, though a number is declared.
 */
Sint32 FPS_Init(void)
{
    for (Sint32 i = 0; i < FPSFRAMES; i++)
        FPS[i] = NormalFrameBlanks;
    LastXblanks = Xblanks - NormalFrameBlanks;
}

/**
 * Updates the game time scale from a rolling three-frame average, and the
 * length of the frame for the code that runs on the clock instead.  Sixtieths
 * that do not make a whole frame of the original speed are carried over.  The
 * text of the frame rate is made when its cheat is on, but never shown.
 *
 * @return Nothing, though a number is declared.
 */
Sint32 FPS_Display(void)
{
    if (!GamePaused)
    {
        FPS[FPSIndex] = Xblanks - LastXblanks;
        FPSIndex++;
        if (FPSIndex == FPSFRAMES)
        {
            FPSIndex = 0;
        }
    }

    FrameTime = (Xblanks - LastXblanks) << (FRACBITS - 1);
    Remaining60ths += Xblanks - LastXblanks;
    LastFrameLength = Remaining60ths / 2;
    Remaining60ths &= 1;
    LastXblanks = Xblanks;

    Sint32 Total = 0;
    for (Sint32 i = 0; i < FPSFRAMES; i++)
        Total += FPS[i];

    Sint32 AverageFPS = FramesPerSecond * FPSFRAMES / Total;
    if (Total > MaxFrameBlanks * FPSFRAMES)
    {
        Total = MaxFrameBlanks * FPSFRAMES;
    }

    if (!GamePaused)
    {
        TimeScale = NormalTimeScale * Total / (NormalFrameBlanks * FPSFRAMES);
        if ((GSkater[0]->mPhysicsState != PHYSICS_ON_GROUND || GSkater[0]->mManual) && Career_GetCheat(CHEAT_SLOW_NIC))
        {
            TimeScale /= 4;
            FrameTime /= 4;
        }
        if (Cheat_Faster)
        {
            TimeScale = TimeScale * 125 / 100;
        }

        XFramesShifted += TimeScale * 2;
        Sint32 XDiff = (XFramesShifted >> TimeScaleShift) - XFrames;
        TimeScaleSquared = (TimeScale * TimeScale) >> TimeScaleShift;
        // The clock of the skater who is not it stands still.
        if (GGame == GAME_TAG)
        {
            pTag_NotIt->mPlayTime += XDiff;
        }
        XFrames = XFramesShifted >> TimeScaleShift;
    }

    if (Cheat_FPS)
    {
        static Sint32 FPS_Pulse;
        FPS_Pulse += 10;
        FPS_Pulse &= 127;

        static char tmp1[100];
        sprintf(tmp1, " %d FPS", AverageFPS);
    }
    if (Cheat_Light)
    {
        Font_Display();
    }
}

/**
 * Resets per-game state before a level starts: makes the arrow for tag, clears
 * the pad-clear requests and GState, sets each viewport's field of view
 * (narrower for the side-by-side and quarter-screen layouts), zeroes the frame
 * and vblank counters, clears controller input and EndCode, reseeds the random
 * number generator with a fixed value, flushes the collision cache and makes
 * sure the tricks are loaded.  HORSE plays without music; every other mode
 * goes on to the next song.
 */
void PlayAway_Init(void)
{
    pIcon3d = new CIcon3d(0, 0);
    Tag_Init();

    MMU_AlreadySavedCareer = 0;
    GClear1 = 0;
    GClear2 = 0;
    GState = RUN_GOING;
    ApocalypseViewport.TanHalf = FullViewTanHalf;
    LeftViewport.TanHalf = SplitViewTanHalf;
    RightViewport.TanHalf = SplitViewTanHalf;
    TopViewport.TanHalf = FullViewTanHalf;
    BottomViewport.TanHalf = FullViewTanHalf;
    TopLeftViewport.TanHalf = SplitViewTanHalf;
    BottomRightViewport.TanHalf = SplitViewTanHalf;
    TopLeftBigViewport.TanHalf = SplitViewTanHalf;
    BottomRightBigViewport.TanHalf = SplitViewTanHalf;
    XFramesShifted = 0;
    XFrames = 0;
    Vblanks = 0;
    Xblanks = 0;
    LastXblanks = Xblanks;
    TTime = 0;
    EveryOther = 0;

    ResetMainDemoTimer();
    Pad_ClearAll();
    EndCode = ENDCODE_NONE;
    Utils_InitialRand(RANDSEED);
    M3dColij_FlushCache();
    EnsureGTricksLoaded();
    UpdateTrickTables();
    if (GGame != GAME_HORSE)
        Redbook_XANextTrack(1);
    else
        Redbook_XAStop();
}

/**
 * Set up a skater's model, animation order and board picture.
 *
 * A guest or another built skater is put together from its parts.  Any other
 * skater takes the model of the costume, in the copy for the player, and the
 * "sk2anim" animation hierarchy is ordered against the model's hierarchy.  The
 * underside of the board then gets the picture of the deck the player last
 * used, or the one a replay was recorded with.  A guest gets the first deck of
 * the built skaters' set.
 *
 * @param skaterIndex  Player who controls the skater.
 * @param pBruce       Skater to set up.
 * @param filename     Skater model name.
 */
void SetSkater(Sint32 skaterIndex, CBruce *pBruce, char *filename)
{
    char board_texture_name[32];

    if (FrontEnd2_SkaterManager.UsesLoadBufferSlot(skaterIndex))
    {
        FrontEnd2_SkaterManager.SwapLoadBuffer(skaterIndex);
        Set_Selected_Skater(GetCustomSkaterIndex(skaterIndex), skaterIndex);
        Create_BuildCustomSkater(GCustomSkater[skaterIndex], pBruce);
    }
    else if (Stats[pBruce->mSkaterType].Flags & SKATER_CUSTOM)
    {
        Create_BuildCustomSkater(GCustomSkater[skaterIndex], pBruce);
    }
    else
    {
        strcpy(board_texture_name, filename);
        board_texture_name[0] = skaterIndex + '0';
        pBruce->InitItem(board_texture_name);

        char *PSH_AnimHierarchy[MaxPartNames];
        Sint32 mAnimPartCount = 0;
        char *PSH_ModelHierarchy[MaxPartNames];
        Sint32 mModelPartCount = 0;
        char *pData1 = Spool_LoadPSH("sk2anim", PSH_AnimHierarchy, 0, &mAnimPartCount, MaxPartNames);
        char *pData2 = Spool_LoadPSH(filename, PSH_ModelHierarchy, 0, &mModelPartCount, MaxPartNames);
        pBruce->CalculateAnimOrder(PSH_AnimHierarchy, mAnimPartCount, PSH_ModelHierarchy, mModelPartCount);
        Mem_Delete(pData1);
        Mem_Delete(pData2);
    }

    pBruce->mBoardPart[0] = pBruce->TranslatedPartNumber(ANIMPART_BOARD);
    pBruce->mBoardPart[1] = pBruce->TranslatedPartNumber(ANIMPART_FRONT_WHEEL);
    pBruce->mBoardPart[2] = pBruce->TranslatedPartNumber(ANIMPART_BACK_WHEEL);

    Uint32 checksumToReplace = Spool_GetBoardChecksum(pBruce);
    Sint32 set = GCareer.LastDeckSet[skaterIndex];
    Sint32 deck = GCareer.LastDeck[skaterIndex];
    if (GVideoRestart.NumSkaters != 0)
    {
        set = GVideoRestart.BoardOwners[skaterIndex];
        deck = GVideoRestart.Boards[skaterIndex];
    }
    if (FrontEnd2_SkaterManager.UsesLoadBufferSlot(skaterIndex))
    {
        set = GetCustomSkaterIndex(0);
        deck = 0;
    }
    sprintf(board_texture_name, "%s", GetBoardInfoPointer(set, deck)->BoardTexture);
    board_texture_name[2] = 'g';
    ReplaceTexture(checksumToReplace, board_texture_name);

    if (FrontEnd2_SkaterManager.UsesLoadBufferSlot(skaterIndex)) FrontEnd2_SkaterManager.SwapLoadBuffer(skaterIndex);
}

/**
 * Resets the trick tips, then creates the on-screen skaters and a camera
 * following each.  Two skaters are made in two-player games other than HORSE
 * and the contest, one otherwise, which in HORSE is the one of the player
 * whose turn it is.  Each loads the model of its costume (the smaller one when
 * two are on screen), takes its stance and its board and skater stats.  The
 * two skaters are linked to each other, and a one-player competition, or the
 * chopper drop, starts with the camera's competition intro unless a replay plays.
 */
void CreateSkatersAndCameras(void)
{
    TrickTips_Init();
    GSkater[0] = 0;
    GSkater[1] = 0;
    Sint32 NumberOfOnscreenSkaters = 1;
    if (GNumberOfPlayers == 2 && GGame != GAME_HORSE && GGame != GAME_CONTEST) NumberOfOnscreenSkaters = 2;
    for (Sint32 i = 0; i < NumberOfOnscreenSkaters; i++)
    {
        CBruce *pBruce = new CBruce;
        GSkater[i] = pBruce;
        pBruce->mIndex = i;
        pBruce->mSkaterType = FrontEnd2_SkaterManager.GetSkaterID(0);
        if (i > 0 || (GGame == GAME_HORSE && GHorsePlayer != 0)) pBruce->mSkaterType = FrontEnd2_SkaterManager.GetSkaterID(1);
        CCamera *pCam = new CCamera(pBruce, 0);
        pCam->SetMode(CAMERAMODE_NORMAL);
        pBruce->mpCamera = pCam;

        Sint32 player = i;
        if (GGame == GAME_HORSE) player = GHorsePlayer;
        Sint32 Costume = FrontEnd2_SkaterManager.GetCostumeID(player);
        char *Name;
        if (NumberOfOnscreenSkaters > 1)
            Name = Skater_GetCostumeName2(pBruce->mSkaterType, Costume);
        else
            Name = GetPSXName(pBruce->mSkaterType, Costume);
        SetSkater(player, pBruce, Name);
        pBruce->mNaturalStance = FrontEnd2_SkaterManager.IsRegularStance(player);
        if (pBruce->mNaturalStance) pBruce->mExtraFlags |= CSuper::EXTRAFLAGS_FLIPANIM;
        pBruce->GetBoardStats();
    }
    if (GNumberOfPlayers == 2 && GSkater[1] != 0)
    {
        GSkater[1]->mpOtherPlayer = GSkater[0];
        GSkater[0]->mpOtherPlayer = GSkater[1];
    }
    if (GNumberOfPlayers == 1 && (Competition_InCompetition() || GLevel == LEVEL_CHOPPER_DROP) && GVideoRestart.NumSkaters == 0 && GVideoReplay == 0)
    {
        GSkater[0]->mpCamera->StartCompetitionIntro();
    }
}

/**
 * Load the replay of the level about to start.  One the player has asked for
 * comes from the memory card, and the attract demo takes the next one on the
 * disc, after which the header and the highlights are copied out of it.
 *
 * @return Zero when the level can start, otherwise not zero.
 */
Sint32 Video_Loading(void)
{
    if (IsReplayMode()) return Video_LoadReplay();

    if (DemoTimer != 0)
    {
        Sint32 LoadError = MMU_LoadVideoFromDisk(GVInfo1.pBlockStart, GVInfo2.pBlockStart, DemoName);
        if (++DemoName[DemoLetterPlace] > LastDemoLetter)
        {
            DemoName[DemoLetterPlace] = FirstDemoLetter;
        }
        if (LoadError != 0)
        {
            EndCode = ENDCODE_LOADVIDEOFAILED;
            return -1;
        }

        SVideoHead *VH = Card_VideoHeader(GVInfo1.pBlockStart);
        GVideoRestart = *VH;
        GVideoRestart.BoardOwners[0] = GVideoRestart.Skaters[0];
        GVInfo1.NumFrames = VH->NumFrames;
        for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
            GVInfo1.Highlights[i] = VH->Highlights[i];
        if (GVideoRestart.NumSkaters == 2)
        {
            SVideoHead *VH = Card_VideoHeader(GVInfo2.pBlockStart);
            GVInfo2.NumFrames = VH->NumFrames;
            for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
                GVInfo2.Highlights[i] = VH->Highlights[i];
        }
        GVideoReplay = ReplayWholeRun;
        GVideoRestart.NumSkaters = -GVideoRestart.NumSkaters;
    }
    return 0;
}

/**
 * Decide which of a level's items are already gone.  A career level leaves out
 * the letters, the tape and the items the skater has collected; other modes
 * leave them all out.  A replay uses what was recorded with it.
 */
void Video_HandleFlags(void)
{
    if (GVideoReplay == 0)
    {
        if (GGame == GAME_CAREER)
        {
            GVideoFlags = 0;
            if (Career_GotGoalType(GOAL_TAPE)) GVideoFlags |= VideoTapeTaken;
            if (Career_GotGoalType(GOAL_LETTERS)) GVideoFlags |= VideoLettersTaken;
            if (Career_GotGoalType(GOAL_ITEMS)) GVideoFlags |= VideoItemsTaken;
        }
        else
        {
            GVideoFlags = VideoAllTaken;
        }
        SCharacterProgress *pProgress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
        GVideoFlagMask = pProgress->Medals[GLevel];
        GVideoMoneyMask = pProgress->MoneyMask[GLevel];
    }
    else if (GVInfo1.pHeader != 0)
    {
        GVInfo1.VideoMode = VIDEO_PLAYBACK;
        GVideoFlags = GVInfo1.pHeader->VideoFlags;
        GVideoFlagMask = GVInfo1.pHeader->VideoFlagMask;
        GVideoMoneyMask = GVInfo1.pHeader->VideoMoneyMask;
    }
}

/**
 * Start playing the replay, or the highlight of it that was chosen, for each
 * skater.  Without one, start recording the run.
 */
void Video_Startup(void)
{
    if (GVideoReplay != 0)
    {
        if (GVideoReplay > 0)
        {
            GVInfo1.ReplayHighlight = GVideoReplay;
            GVInfo2.ReplayHighlight = GVideoReplay;
            Video_Start(GSkater[0], VIDEO_PLAYBACK, GVInfo1.Highlights[GVideoReplay - 1].FromFrame, GVInfo1.Highlights[GVideoReplay - 1].ToFrame);
            if (GSkater[1] != 0)
            {
                Video_Start(GSkater[1], VIDEO_PLAYBACK, GVInfo1.Highlights[GVideoReplay - 1].FromFrame, GVInfo1.Highlights[GVideoReplay - 1].ToFrame);
            }
            Video_SyncObsIfNeeded();
        }
        else
        {
            GVideoReplay = 0;
            GVInfo1.ReplayHighlight = 0;
            GVInfo2.ReplayHighlight = 0;
            Video_Start(GSkater[0], VIDEO_PLAYBACK, 1, VideoNoEndFrame);
            if (GSkater[1] != 0) Video_Start(GSkater[1], VIDEO_PLAYBACK, 1, VideoNoEndFrame);
        }
        GState = RUN_GOING;
        Flash_Reset();
        GSkater[0]->mPlayTime = Xblanks + CBruce::ReplayDurationTicks;
        if (GSkater[1] != 0) GSkater[1]->mPlayTime = Xblanks + CBruce::ReplayDurationTicks;
    }
    else
    {
        Video_Start(GSkater[0], VIDEO_RECORD, 1, VideoNoEndFrame);
        if (GSkater[1] != 0) Video_Start(GSkater[1], VIDEO_RECORD, 1, VideoNoEndFrame);
    }
}

/** Decide which items of the level about to start are gone. Always returns 0. */
Sint32 Video_StartupStuff(void)
{
    Video_HandleFlags();
    return 0;
}

/**
 * Brings a level up to its first logic frame.  Restarts the attract timer and
 * the crowd and starts the replay or the recording.  The camera is then
 * settled by running ten AI passes with the skater launched along its facing
 * vector.
 */
void Game_Init(void)
{
    PlayAway_Init();
    Sint32 XStart = Xblanks; // The time is taken twice, but nothing uses it.
    Pause(1);
    FPS_Init();
    Crowd_Init();
    Crowd_Start();
    EndCode = ENDCODE_NONE;
    ResetMainDemoTimer();
    Video_Startup();
    XStart = Xblanks;

    if (GNumberOfPlayers == 1)
    {
        PadEnableCom(1);
    }
    GSkater[0]->mVel.vx = GSkater[0]->mFront.vx * 20;
    GSkater[0]->mVel.vy = GSkater[0]->mFront.vy * 20;
    GSkater[0]->mVel.vz = GSkater[0]->mFront.vz * 20;
    for (Sint32 i = 0; i < 10; i++)
        Ob_AI(&CameraList);
    GSkater[0]->mVel.vx = 0;
    GSkater[0]->mVel.vy = 0;
    GSkater[0]->mVel.vz = 0;
    GameFade = 0;
    if (Cheat_Disco) Trickob_Disco();
}

/**
 * Reads the controllers for this frame.  The button configuration is undone,
 * the pads are updated, and the configuration is applied again; while the
 * second HORSE player has the turn the two pad records are exchanged around
 * the update so that Pad[0] holds that player's controller.  A pending
 * GClear1 or GClear2 request then clears player one's or player two's input.
 */
void System_Logic(void)
{
    SControl TempPad;

    if (GGame == GAME_HORSE && GHorsePlayer == 1)
    {
        TempPad = Pad[0];
        Pad[0] = Pad[1];
        Pad[1] = TempPad;
    }
    Pad_Restore();
    Pad_Update();
    Pad_Remap();
    if (GGame == GAME_HORSE && GHorsePlayer == 1)
    {
        TempPad = Pad[0];
        Pad[0] = Pad[1];
        Pad[1] = TempPad;
    }
    if (GClear1 != 0) Pad_ClearAllOne(0);
    if (GClear2 != 0) Pad_ClearAllOne(1);
}

/**
 * Finishes the run once the skaters have come to rest.  A skater who has
 * stopped steps off the board, and either HORSE player can end the wait with
 * X.  When the wait is over recording stops.  Points of a landed trick that
 * are still being counted keep the run going, and the player can have them
 * added at once with any action button.  Otherwise the rolling and grinding
 * sounds stop (for the first skater a live grind handle stops his wallride
 * voice and is cleared) and the menu at the end of a level is switched on.
 */
void CheckEndGame(void)
{
    if (!((GSkater[0]->mPhysicsState == PHYSICS_ON_GROUND && GSkater[0]->mManual == 0) || GSkater[0]->mPhysicsState == PHYSICS_STOPPED)) return;
    if (!(GSkater[1] == 0 || (GSkater[1]->mPhysicsState == PHYSICS_ON_GROUND && GSkater[1]->mManual == 0) || GSkater[1]->mPhysicsState == PHYSICS_STOPPED)) return;

    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        if (GSkater[i] != 0 && GSkater[i]->mPhysicsState == PHYSICS_STOPPED && GState == RUN_ENDING)
        {
            Sint32 Anim = GSkater[i]->mAnim;
            if (Anim == SKATER_ANIM_IDLE || Anim == SKATER_ANIM_GET_OFF_BOARD || Anim == SKATER_ANIM_OFF_BOARD)
            {
                if (Anim == SKATER_ANIM_GET_OFF_BOARD || Anim == SKATER_ANIM_OFF_BOARD)
                {
                    if (GSkater[i]->mAnimFinished) GSkater[i]->RunAnim(SKATER_ANIM_OFF_BOARD, 0, CSuper::END, CSuper::NO_TURN_BACK);
                }
                else
                {
                    GSkater[i]->RunAnim(SKATER_ANIM_GET_OFF_BOARD, 0, CSuper::END, CSuper::NO_TURN_BACK);
                }
            }
        }
    }

    if (GGame == GAME_HORSE && GState == RUN_ENDING && GSpin < SKIP_TIME)
    {
        if (Pad[0].X.Pressed || Pad[1].X.Pressed) GSpin = 1;
    }

    if (GState == RUN_ENDING && --GSpin < 1)
    {
        Video_Stop(GSkater[0]);
        Video_Stop(GSkater[1]);

        if (GGame != GAME_HORSE && (GSkater[0]->mPanelData.mLandedTotal != 0 || (GSkater[1] != 0 && GSkater[1]->mPanelData.mLandedTotal != 0)))
        {
            GSpinSpeed = 0;
            GSpin = 1;
            if (GSkater[0]->mPanelData.mLandedTotal != 0)
            {
                if (Pad[0].X.Pressed || Pad[0].Circle.Pressed || Pad[0].Square.Pressed || Pad[0].Triangle.Pressed)
                {
                    GSkater[0]->mPanelData.mTotalScore += GSkater[0]->mPanelData.mLandedTotal;
                    GSkater[0]->mPanelData.mLandedTotal = 0;
                }
            }
            if (GSkater[1] != 0 && GSkater[1]->mPanelData.mLandedTotal != 0)
            {
                if (Pad[1].X.Pressed || Pad[1].Circle.Pressed || Pad[1].Square.Pressed || Pad[1].Triangle.Pressed)
                {
                    GSkater[1]->mPanelData.mTotalScore += GSkater[1]->mPanelData.mLandedTotal;
                    GSkater[1]->mPanelData.mLandedTotal = 0;
                }
            }
            return;
        }

        if (GSkater[0]->mSFXGrind != 0)
        {
            // The grind is meant, a mistake of the original: its sound goes on.
            SFX_Stop(GSkater[0]->mSFXWallride);
            GSkater[0]->mSFXGrind = 0;
            // The handle was just cleared, so this never runs.
            if (GSkater[0]->mSFXGrind != 0)
            {
                SFX_Stop(GSkater[0]->mSFXGrind);
                GSkater[0]->mSFXGrind = 0;
            }
        }
        if (GSkater[0]->mSFXGround != 0)
        {
            SFX_Stop(GSkater[0]->mSFXGround);
            GSkater[0]->mSFXGround = 0;
        }
        if (GSkater[1] != 0)
        {
            if (GSkater[1]->mSFXGrind != 0)
            {
                SFX_Stop(GSkater[1]->mSFXGrind);
                GSkater[1]->mSFXGrind = 0;
            }
            if (GSkater[1] != 0 && GSkater[1]->mSFXGround != 0)
            {
                SFX_Stop(GSkater[1]->mSFXGround);
                GSkater[1]->mSFXGround = 0;
            }
        }
        GState = RUN_GOING;
        Front_SwitchOnEndLevelMenu();
    }
}

/**
 * Brings the skaters to a halt after the run has ended.  While the game is not
 * paused, each player whose skater is rolling on the ground outside a manual,
 * or has stopped, has all controller input cleared except Circle, and Down is
 * held so the skater brakes.  Player two is handled only in two-player games.
 */
void CheckSkatersStop(void)
{
    if (GState == RUN_ENDING && GamePaused == 0)
    {
        if ((GSkater[0]->mPhysicsState == PHYSICS_ON_GROUND || GSkater[0]->mPhysicsState == PHYSICS_STOPPED) && GSkater[0]->mManual == 0)
        {
            Sint32 t = Pad[0].Circle.Pressed;
            Pad_ClearAllOne(0);
            Pad[0].Down.Pressed = 1;
            Pad[0].Circle.Pressed = t;
        }

        if (GNumberOfPlayers == 2)
        {
            if ((GSkater[1]->mPhysicsState == PHYSICS_ON_GROUND || GSkater[1]->mPhysicsState == PHYSICS_STOPPED) && GSkater[1]->mManual == 0)
            {
                Sint32 t = Pad[1].Circle.Pressed;
                Pad_ClearAllOne(1);
                Pad[1].Down.Pressed = 1;
                Pad[1].Circle.Pressed = t;
            }
        }
    }
}

/**
 * Runs one frame of game logic.  Handles the end-of-game checks, crowd and
 * replay stepping, and clears player two's input (except Select) in
 * one-player games or when HORSE requests it, unless the screenshot cheat is
 * on.  Then, unless the game is paused or frozen, runs the skaters, bits,
 * rails, power-ups, trick objects, environment, background and baddies, and
 * turns the cameras while the game-over spin is running.  While it is paused
 * or frozen only the icons that follow the camera run, and the cameras once
 * the run is over.  The panel, trick tips, messages, spooling and file I/O
 * update every frame, HORSE shows its name entry or start menu at the start of
 * a turn, the other two-player games ask for the time to play, and EndCode
 * becomes ENDCODE_BRUCEDIED when the first skater is dead.
 */
void Game_Logic(void)
{
    CheckEndGame();
    Crowd_Update();
    CalcPolyBufferEnd();
    Video_HandleStepping();
    CheckSkatersStop();

    if ((GNumberOfPlayers == 1 || (GGame == GAME_HORSE && GHorseClearInput2 != 0)) && Cheat_ScreenShots == 0)
    {
        // Select of the second pad still changes the view.
        Sint32 t = Pad[1].Select.Pressed;
        Pad_ClearAllOne(1);
        Pad[1].Select.Pressed = t;
    }
    ++TTime;

    Sint32 Frozen = GamePaused || GameFrozen;

    if (!Frozen)
    {
        Flash_Update();
        Utils_ClearExplosionStack();
        Ob_ClearInputFlags(BaddyList);
        Ob_ClearInputFlags(EnvironmentalObjectList);
        Ob_AI(&MechList);
        if (GamePaused == 0)
        {
            Bit_Move();
            Ob_AI(&PowerUpList);
            TrickOb_Update();
            Ob_QuickAI(&EnvironmentalObjectList);
            Ob_QuickAI(&BackgroundList);
            Ob_MaybeUnSuspendOrCull();
            Ob_AI(&BaddyList);
            Bit_RemoveDeadBits();

            // Turn the cameras for the game-over spin once the skaters are at rest.
            if (GGame != GAME_HORSE && GState == RUN_ENDING && GSpin < SPIN_TIME)
            {
                if ((GSkater[0]->mPhysicsState == PHYSICS_ON_GROUND && GSkater[0]->mManual == 0) || GSkater[0]->mPhysicsState == PHYSICS_STOPPED)
                {
                    if (GSkater[1] == 0 || (GSkater[1]->mPhysicsState == PHYSICS_ON_GROUND && GSkater[1]->mManual == 0) || GSkater[1]->mPhysicsState == PHYSICS_STOPPED)
                    {
                        GSkater[0]->mpCamera->extra_YRot += GSpinSpeed;
                        if (GSkater[1] != 0)
                        {
                            GSkater[1]->mpCamera->extra_YRot += GSpinSpeed;
                        }
                    }
                }
            }
        }
    }
    else
    {
        if (GState == RUN_ENDING) Ob_AI(&CameraList);

        // The icons that follow the camera do so while the game is stopped.
        CPowerUp *pPowerUp = (CPowerUp *)PowerUpList;
        while (pPowerUp != 0)
        {
            CPowerUp *pNext = (CPowerUp *)pPowerUp->mNextItem;
            if (pPowerUp->mCameraPos.vz) pPowerUp->AI();
            pPowerUp = pNext;
        }
    }

    Shatter_MaybeMakeGlassShatterSound();
    Panel_Update();

    // While the second HORSE player has the turn, the pads are exchanged and
    // exchanged back, with nothing in between.
    if (GGame == GAME_HORSE && GHorsePlayer == 1)
    {
        TempPad = Pad[0];
        Pad[0] = Pad[1];
        Pad[1] = TempPad;
    }
    if (GGame == GAME_HORSE && GHorsePlayer == 1)
    {
        TempPad = Pad[0];
        Pad[0] = Pad[1];
        Pad[1] = TempPad;
    }

    TrickTips_Update();
    Mess_Update();
    Spool_Continue();
    FileIO_Continue();

    if (GGame == GAME_HORSE)
    {
        if (GHorseWordChosen == 0)
        {
            GHorseDoneStart = 1;
            GHorseWordChosen = 1;
            Front_SwitchOnHorseName();
        }
        else if (GHorseDoneStart == 0)
        {
            GHorseDoneStart = 1;
            Front_SwitchOnStartLevelMenu();
        }
    }

    if ((GGame == GAME_TRICK || GGame == GAME_GRAFFITI || GGame == GAME_TAG) && G2PDoneStart == 0 && Status == STATUS_NORMAL && !Video_Playing())
    {
        G2PDoneStart = 1;
        Front_SwitchOnTimeSelectMenu();
    }

    if (MechList->IsDead() != 0) EndCode = ENDCODE_BRUCEDIED;
}

/**
 * Draws one game frame: updates the frame rate and time scale, renders the
 * viewports and overlays, puts black boxes behind the light settings and the
 * frame-rate counter when those cheats are on, and flashes the demo caption
 * during the attract demo.  The in-level movie stream is serviced, decoding
 * new data only when the level has a movie, a video-textured model was drawn
 * this frame, and one skater is on screen; then the XA music is serviced.
 */
void Game_Display(void)
{
    FPS_Display();
    Display();
    if (Cheat_Light)
    {
        Panel_DrawFlatShadedPoly(18, 18, 110, MickY + 3, 0, 0, 0, 0);
    }
    if (GameFrozen == 0 && Cheat_FPS != 0)
    {
        Panel_DrawFlatShadedPoly(448, 208, 54, 18, 0, 0, 0, 0);
    }
    if (DemoTimer != 0)
    {
        Front_PrintDemo();
    }
    if (Levels[GLevel].FMV)
    {
        if (GNumberOfPlayers == 1 || GGame == GAME_HORSE || GGame == GAME_CONTEST)
            GameFMV_SyncFMV(GModelVideoDisplayed);
        else
            GameFMV_SyncFMV(0);
    }
    else
    {
        GameFMV_SyncFMV(0);
    }
    Redbook_XAUpdate();
    GModelVideoDisplayed = 0;
}

/**
 * Paces the frame: pauses if no vblank has passed since GStartTime,
 * renders, pauses again if only one has passed, then records the
 * new GStartTime and polls the host.
 *
 * @return Nothing, though a number is declared.
 */
Sint32 MainLoop_End(void)
{
    if (Vblanks == GStartTime)
    {
        Pause(1);
    }
    Db_Render();
    if (Vblanks == GStartTime + 1)
    {
        Pause(1);
    }
    GStartTime = Vblanks;
    PollHost();
}

/** Movie to play when the frame is done, and the menu to go to after it. */
Sint32 GVideoNumberToPlayAtEndOfMainLoop = 0;
EPausedStatus StatusToBeInAfterPlayingVideo = STATUS_DUMMY;

/**
 * Play the movie that was asked for during the frame, if any.  In a career the
 * tricks and, in the competition levels, the environment are unloaded to make
 * room for it and loaded again afterward.  The menu that was waiting for the
 * movie is then switched on.
 */
void MaybePlayAVideo(void)
{
    if (GVideoNumberToPlayAtEndOfMainLoop != 0)
    {
        CdControlB(CdlStop, 0, 0);
        Pause(10);
        DrawSync(0);
        Db_WaitRender();
        DrawSync(0);
        Pause(1);
        Db_Reset();
        Front_ClearScreen();
        if (GGame == GAME_CAREER)
        {
            UnloadGTricks();
            if (GLevel == LEVEL_MARSEILLE || GLevel == LEVEL_SKATESTREET || GLevel == LEVEL_BULLRING) ClearRegion(EnvRegions[0], 1, 0);
        }
        GameFMV_PlayMovie(GVideoNumberToPlayAtEndOfMainLoop);
        if (GGame == GAME_CAREER)
        {
            Db_Init(0, 0, true, false);
            FileIO_LoadHed();
            if (GLevel == LEVEL_BULLRING)
                Spool_PSX("SKBul", FILE_ENVPSX, 0, BIGHEAP);
            else if (GLevel == LEVEL_MARSEILLE)
                Spool_PSX("SKMar", FILE_ENVPSX, 0, BIGHEAP);
            else if (GLevel == LEVEL_SKATESTREET)
                Spool_PSX("SKSS", FILE_ENVPSX, 0, BIGHEAP);
            Spool_Sync();
            EnsureGTricksLoaded();
            Db_Reset();
            FileIO_UnloadHed();
        }
        Flash_Reset();
        Db_Init(0, 0, true, false);
        GVideoNumberToPlayAtEndOfMainLoop = 0;
        if (StatusToBeInAfterPlayingVideo != STATUS_DUMMY)
        {
            if (StatusToBeInAfterPlayingVideo != STATUS_MEDALSAVE || !Front_ShowUnlocked(STATUS_MEDALSAVE)) Status = StatusToBeInAfterPlayingVideo;
            StatusToBeInAfterPlayingVideo = STATUS_DUMMY;
        }
    }
}

/**
 * Plays a level: initializes the game, then runs the system logic, game logic
 * and display each frame, and any movie that was asked for, until EndCode is
 * set.  The automatic test ends a level after half a second.  Finally the
 * tricks are unloaded, both pad ports are enabled, spooling is finished, the
 * display buffers are reset unless the judges' ladder is still to be shown,
 * and the crowd is stopped.
 */
void PlayAway(void)
{
    Game_Init();
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        if (GSkater[i] != 0) GSkater[i]->RunAnim(SKATER_ANIM_GET_ON_BOARD, 0, CSuper::END, CSuper::NO_TURN_BACK);
    }
    FileIO_UnloadHed();
    GStartTime = Vblanks;
    GSkater[0]->mJumpInhibit = XFrames + 1;
    if (GSkater[1] != 0) GSkater[1]->mJumpInhibit = XFrames + 1;

    while (EndCode == ENDCODE_NONE)
    {
        System_Logic();
        Game_Logic();
        if (EndCode != ENDCODE_NONE) break;

        Db_WaitRender();
        Game_Display();
        MainLoop_End();
        MaybePlayAVideo();
        if (Cheat_AutoTest && Vblanks > FramesPerSecond / 2) EndCode = ENDCODE_TWEAKJUMP;
    }

    delete pIcon3d;
    UnloadGTricks();
    PadEnableCom(3);
    Spool_Sync();
    M3d_OTPushback = 1;
    Db_WaitRender();
    DrawSync(0);
    if (Status != STATUS_ENDHEATLADDER) Db_Init(0, 0, true, false);
    Crowd_Stop();
}

/** Nothing uses it. */
static Sint32 StartupMovie = 0;

/**
 * Play the logos and the introduction.  Holding Start, or L1 and L2, skips the
 * ones that have not started, and a mark left by the program that started the
 * game skips them all.
 */
static void PlayStartupMovies(void)
{
    if (*getScratchAddr(0) != ReturnedFromOtherProgram)
    {
        Pad_Update();
        if (!Pad[0].Start.Pressed && (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
        {
            GameFMV_PlayMovie(-MOVIE_ACTIVISIONLOGO);
            if (!Pad[0].Start.Pressed && (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
            {
                GameFMV_PlayMovie(-MOVIE_LOGO);
            }
            if (!Pad[0].Start.Pressed && (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
            {
                GameFMV_PlayMovie(-MOVIE_INTRO);
            }
        }
    }
}

/** Put the background of the front end on the screen while it loads. */
static void ShowStartupPicture(void)
{
    Front_DisplayScreen("s2bgd0.bmp");
    Pad_Update();
    Pad[0].Start.Triggered = 0;
    Pad[0].X.Triggered = 0;
    Pad[1].Start.Triggered = 0;
    Pad[1].X.Triggered = 0;

    for (Sint32 i = 0; i < 2; i++)
    {
        Pause(1);
        Pad_Update();
        if (Pad[0].Start.Triggered || Pad[0].X.Triggered || Pad[1].Start.Triggered || Pad[1].X.Triggered)
        {
            break;
        }
    }
    Pad[0].Start.Triggered = 0;
    Pad[0].X.Triggered = 0;
    Pad[1].Start.Triggered = 0;
    Pad[1].X.Triggered = 0;
}

/**
 * Show a message in the middle of an empty screen, in both display buffers.
 *
 * @param pFont  Font to draw the message with.
 * @param text  The message.
 */
void main_displayLoadingMessage(Font *pFont, const char *text)
{
    Db_SkyColor = DbBlackSky;
    Db_UpdateSky();

    Font font = *pFont;
    font.JustX = JUST_CENTER;
    font.JustY = JUST_CENTER;
    font.Scale = 3076;
    font.R = 128;
    font.G = 64;
    font.B = 0;
    for (Sint32 i = 0; i < 2; i++)
    {
        Db_FlipClear();
        font.draw(256, 105, text, 0);
        DrawSync(0);
        VSync(0);
        Db_DisplayDraw();
    }
}

/**
 * Initializes the game systems, plays the startup movies and runs the front
 * end.  When the front end is left, a loading message is put on the screen,
 * the memory cards, sound and interrupts are shut down, and the BMX demo on
 * the same disc is started.
 *
 * @return 0, if the other program cannot be started
 */
Sint32 main(void)
{
    SetDispMask(0);
    Reloc_Init();
    Options_Init();
    Init_AtStart();
    Init_Restart(PACK512x240, SMALL_HEAP_SIZE);
    Db_Init(0, 0, true, false);
    Mem_SuperDebugUsage();
    PlayStartupMovies();
    ShowStartupPicture();
    FrontEnd2_Main();

    FontManager::LoadFont("s2tricks.fnt");
    Front_DemoFont = *FontManager::GetFont("s2tricks.fnt");
    main_displayLoadingMessage(&Front_DemoFont, "loading...");
    FontManager::UnloadFont("s2tricks.fnt");
    Pause(2);
    MMU_Uninit();
    Init_AtEnd();
    ResetCallback();
    SetGraphDebug(0);
    StopCallback();
    _96_init();
    LoadExec("cdrom:\\BMX\\X.EXE;1", LoadedStackTop, LoadedStackSize);
    return 0;
}

/**
 * Plays a level for the front end. The cheats that are on are applied, the game
 * systems are set up and the level is loaded. A replay that cannot be loaded
 * only shows a message, and a level that was backed out of names the screen to
 * go back to. The level is built again and played again each time it ends with
 * ENDCODE_TWEAKJUMP.
 *
 * @param level  Index into Levels of the level to play.
 */
void kickIt(Sint32 level)
{
    GLevel = level;

    if (Career_GetCheat(CHEAT_STUD)) Cheat_StatsOverride = FullStatsOverride;
    if (Career_GetCheat(CHEAT_SKIP_TO_RESTART)) Cheat_RestartSkip = 1;
    if (Career_GetCheat(CHEAT_DISCO)) Cheat_Disco = 1;
    if (Career_GetCheat(CHEAT_LEVEL_FLIP)) Cheat_FlipScreen = 1;
    if (GGame == GAME_GRAFFITI) Cheat_Disco = 0;

    Init_Restart(PACK512x240, SMALL_HEAP_SIZE);
    Init_ForGame();
    EndCode = ENDCODE_TWEAKJUMP;
    Cheat_AutoTest = GAutoTest;
    Front_LoadGame();

    if (EndCode == ENDCODE_LOADVIDEOFAILED)
    {
        FontManager::LoadFont("s2tricks.fnt");
        Front_DemoFont = *FontManager::GetFont("s2tricks.fnt");
        main_displayLoadingMessage(&Front_DemoFont, GameText.pLoadFailed);
        FontManager::UnloadFont("s2tricks.fnt");
        LoadingScreen_GaugeOff();
        GVideoRestart.NumSkaters = -Abs(GVideoRestart.NumSkaters);
    }
    else
    {
        // Leave the right and lower edge of the shadow's picture out.
        STexture *pShadow = Spool_FindAnim("Shadow")->pTexture;
        pShadow->u1--;
        pShadow->u3--;
        pShadow->v2--;
        pShadow->v3--;

        // These two are switched off and on again, so that the new skaters get them.
        if (Career_GetCheat(CHEAT_BIG_HEAD))
        {
            GCareer.Options.Cheats[CHEAT_BIG_HEAD].Active = 0;
            GCareer.Options.Cheats[CHEAT_KID].Active = 0;
            Career_SetCheat(CHEAT_BIG_HEAD, 1, 1);
        }
        if (Career_GetCheat(CHEAT_KID))
        {
            GCareer.Options.Cheats[CHEAT_KID].Active = 0;
            Career_SetCheat(CHEAT_KID, 1, 1);
        }

        Sint32 weight = Career_GetCheat(CHEAT_WEIGHT);
        if (weight != CSuper::NormalWeight)
        {
            GSkater[0]->Fatten(weight, 0, OrdinaryBuild);
            if (GSkater[1]) GSkater[1]->Fatten(weight, 0, OrdinaryBuild);
        }

        if (BackOut)
        {
            if (DemoTimer)
                StartScreen = START_AFTER_DEMO;
            else
                StartScreen = START_LEVEL;
            BackOut = 0;
        }
        else
        {
            if (GGame == GAME_HORSE) Horse_Reset();

            G2PDoneStart = 0;
            EndCode = ENDCODE_TWEAKJUMP;
            do
            {
                Pad[0].X.Pressed = 1;
                Pad[0].X.Triggered = 0;
                Pad[1].X.Pressed = 1;
                Pad[1].X.Triggered = 0;

                CloseCam = 0;
                ViewportMode = VIEWPORT_FULL;
                if (GNumberOfPlayers == 2 && GGame != GAME_HORSE && GGame != GAME_CONTEST) ViewportMode = VIEWPORT_LEFT_RIGHT;

                PlayAway();
                if (GAutoTest) EndCode = ENDCODE_PLAYERQUIT;
                GClear1 = 0;
                GClear2 = 0;
                GHorseDoneStart = 0;

                if (EndCode == ENDCODE_TWEAKJUMP)
                {
                    if (GEditedPark)
                        Init_Cleanup(LEVEL_EDITOR_CLEANUP);
                    else
                        Init_Cleanup(SOFT_CLEANUP);
                    FileIO_LoadHed();
                    CreateSkatersAndCameras();
                    Trig_ParseTRGFile();
                    Rail_CreateRails();
                    Trig_ExecuteRestart();
                }
            } while (EndCode == ENDCODE_TWEAKJUMP);
        }

        if (GEditedPark)
        {
            if (PSXRegion[GenerateRegion].pColourTable) Mem_Delete(PSXRegion[GenerateRegion].pColourTable);
            PSXRegion[GenerateRegion].pColourTable = 0;
            pColourTable = 0;
        }
        else
        {
            main_displayLoadingMessage(&Front_DemoFont, "loading...");
        }
        Panel_Uninit();
    }

    Init_Restart(PACK512x240, SMALL_HEAP_SIZE);
    FileIO_LoadHed();
    GNumberOfPlayers = 1;
}
