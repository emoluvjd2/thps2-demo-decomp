// MAIN.cpp -- Game setup and main loop: skater and camera creation, per-frame
// logic and display, viewport and rectangle drawing, texture replacement, FPS display

#include "TYPES.h"
#include "MAIN.h"
#include "BMP8.h"
#include "CAMERALIST.h"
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
#include "SHELL.h"
#include "SHELLUTILS.h"
#include "CARD.h"
#include "CAREER.h"
#include "FLASH.h"
#include "GAMEFMV.h"
#include "MOVIETRACKS.h"
#include "HIRES.h"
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
#include "FONT.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "CSUPER.h"
#include <LIBGPU.H>
#include "CCAMERA.h"
#include "PAD.h"
#include <LIBPAD.H>
#include <LIMITS.H>
#include "SAVEGAME.h"
#include "SCAMERA.h"
#include "DB.h"
#include "FADEPAGE.h"
#include "PAL.h"
#include "TEXTURE.h"
#include "FILEIO.h"
#include "MEM.h"
#include "SPOOL.h"
#include "PSXREGION.h"
#include "CBRUCE.h"
#include "FRONTFLOWSTATE.h"
#include "MESS.h"
#include "PANEL.h"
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
#include "SVIDEOINFO.h"
#include "LOCALTXT.h"
#include "DEMONAME.h"
#include "SFX.h"
#include "GPUCODES.h"
#include "CAMPT.h"
#include <STDIO.H>
#include <STRINGS.H>
#include <LIBAPI.H>
#include "CITEM.h"
#include "DEFAULTANIMATIONS.h"
#include "PLAYERSELECT_DATA.h"
#include "CUSTOMSKATER.h"
#include "COMPETITION.h"
#include "SKATERVAB.h"
#include "MEMCARD.h"
#include "RCOSSIN.h"
#include "M3DMATHS.h"
#include "M3DUTILS.h"
#include "CVECTOROPS.h"
#include "EDITORGLOBAL.h"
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

/** The progress, options and high scores that are saved on the memory card. */
SCareer GCareer;

/** Holds a pad while the two are exchanged for the second HORSE player. */
SControl TempPad;

/** Show and change the lights of the level in place of the panel. */
Sint32 Cheat_Light = 0;

/** Slot of the main menu chosen last; the menu opens with it. */
Uint8 MainMenu_LastSelection = 2;

/** Leave out what cannot be drawn at 30 frames a second. */
Sint32 Cheat_30 = 0;

/** Mirror the picture, and left and right on the pads. */
Sint32 Cheat_FlipScreen = 0;

/** Loaded trick data shared with the skater logic. */
Uint8 *GTricks = 0;

/** Game mode, level and number of players of the current game. */
Sint32 GGame = GAME_CAREER;
Sint32 GLevel = 0;
Sint32 GNumberOfPlayers = 1;

/** Go through the levels, and end every run after half a second. A cheat code switches it. */
Sint32 GAutoTest = 0;

/** Skaters, level and mode of the automatic test, and what they were when last shown. */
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

/** Draw the level as a map. Nothing sets the mode or reads the switch made from it. */
Sint32 Mick_MapMode = 0;
Sint32 Mick_MapDoit = 0;

/** Skater of the second player. */
Sint32 SelectedSkater2 = 0;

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
    n = FntOpen(200, 175, 160, 64, 1, 1024);
    DrawSync(0);
    SetDefDrawEnv(&DrawEnv, 0, 0, SCREENWIDTH, SCREENHEIGHT);
    PutDrawEnv(&DrawEnv);
    if (GNumberOfPlayers == 1)
    {
        sprintf(Temp, "%s\n%s\n%s\n", GameNames[FrontEnd2_GameMode], Levels[FrontEnd2_SelectedLevel].pLevelName, Stats[SelectedSkater].Costumes[0].PSXName);
    }
    else
    {
        sprintf(Temp,
                "%s\n%s\n%s\n%s",
                GameNames[FrontEnd2_GameMode],
                Levels[FrontEnd2_SelectedLevel].pLevelName,
                Stats[SelectedSkater].Costumes[0].PSXName,
                Stats[SelectedSkater2].Costumes[0].PSXName);
    }
    FntPrint(Temp);
    FntFlush(n);
}

/** Logic count, duration, button and state of one recorded demo step. */
struct SDemo
{
    Uint32 Logics;
    Uint16 Time;
    Uint8 Button;
    Uint8 State;
};

/** Four recorded steps of pressing buttons. Nothing plays them. */
SDemo pLittleDemo[4] = {
    {5, 5, 10, 1},
    {5, 5, 0, 1},
    {5, 5, 2, 1},
    {10, 0xffff, 0, 0},
};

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

/** Name of the restart point the automatic test is at, shown over the game. Nothing sets it. */
static char *pAutoTestRestartName = 0;

/** Why the level is to end, or ENDCODE_NONE while it goes on. */
EEndCode EndCode = ENDCODE_NONE;

/** Frames of the level, or of the high-resolution menus, so far. */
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

/** Cheats and debugging switches. The codes entered on the pause screen change them; the automatic test follows GAutoTest. */
Sint32 Cheat_PanelOn = 1;
Sint32 Cheat_PerfectBalance = 0;
Sint32 Cheat_LevelSelect = 0;
Sint32 Cheat_AutoTest = 0;
Sint32 Cheat_RestartSkip = 0;
Sint32 Cheat_GameInfo = 0;
Sint32 Cheat_FPS = 0;
Sint32 Cheat_Blood = 1;
Sint32 Cheat_SlowMo = 0;
Sint32 Cheat_BigHead = 0;
Sint32 Cheat_ScreenShots = 0;
Sint32 Cheat_Fire = 0;

/** Bytes of primitives in the last frame. */
Sint32 PolyBufferBytesUsed = 0;

/** The music and the movies are stopped while a replay stands still. */
Sint32 MusicStopped = 0;

/** A vector of zeros. */
VECTOR Zero = {0, 0, 0, 0};

/** Bytes of the big heap that objects take. */
Sint32 TotalCClassUsage = 0;

/** How dark the screen gets while the game is paused. */
enum { PauseDarkness = 40 };

/** How much the screen is darkened while the game is paused, up to PauseDarkness. */
Sint32 Mick_Darkness = 0;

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

/** 1 while the run is over and the skaters are coming to a halt, otherwise 0. */
Sint32 GState;

/** Frames left of the wait at the end of a run, and how fast the camera turns in it. */
Sint32 GSpin;
Sint32 GSpinSpeed;

/** Vertical blank at which the frame started. */
Sint32 GStartTime;

/** Region of each skater's model. Nothing reads them. */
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

/** What is already collected in the level: 1 for the tape, 2 for the letters. */
char GVideoFlags;

/** Tables in the trick file. */
Sint16 *GTricksKeys;
Sint16 *GGrindTricksList;
Sint16 *GBailsList;

/** Ignore the first or second pad. */
Sint32 GClear1;
Sint32 GClear2;

/** The skater of each player. */
CBruce *GSkater[MaxSkatersInLevel];

/** The letters and the tape of the level. */
CPowerUp *GPowS;
CPowerUp *GPowK;
CPowerUp *GPowA;
CPowerUp *GPowT;
CPowerUp *GPowE;
CPowerUp *GPowTape;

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

/** Number of primitives, shown by Panel_Update. Nothing counts them, so it stays zero. */
Sint32 PrimitiveCount;

/** XFrames in 24.8 fixed point. */
Sint32 XFramesShifted;

/** Vertical blanks that each of the last frames took, and when the last one ended. */
Sint32 FPS[FPSFRAMES];
Sint32 LastXblanks;

/** Left edge of the list of light settings. */
Sint32 MickX;

/** Nothing uses it. */
Sint32 Profile_Bop;

/** Frames of the level so far, for the report of the memory. */
Sint32 MemDumpLoop;

/** Nothing uses it. */
Sint32 DemoSize;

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

/** The wait at the end of a run: its frames, how many are left when the camera starts to turn, and how fast it turns. */
enum { RUN_END_TIME = 80, SPIN_TIME = 40, SPIN_SPEED = 64 };

/**
 * Ends the current game.  Fades out the XA music; in a graffiti game
 * (GAME_GRAFFITI) with unequal tag counts, updates each player's wins, losses
 * and streak and their best tag counts; then, if the game is still running,
 * starts the game-over spin (RUN_ENDING) and clears the second skater's lean.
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
 * Replace a texture in VRAM with a picture from an 8-bit BMP file.  The picture
 * takes the place and the palette of the texture, so it must have the same size
 * and the texture must have 256 colors.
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
    Sint32 ClutX = Pal256X;
    Sint32 ClutY = Pal256Y + pTexture->pPalette->slot;
    char *buf = (char *)Mem_New(FileIO_Open(pFile), BIGHEAP, 1);
    FileIO_Load(buf);
    FileIO_Sync();
    DownloadBMP(buf, X, Y, ClutX, ClutY);
    Mem_Delete(buf);
}

/** Reflect the corners of a triangle or a quad of a type across the width of the screen. */
#define FlipTriangle(type, prim)                               \
    ((type *)(prim))->x0 = SCREENWIDTH - ((type *)(prim))->x0; \
    ((type *)(prim))->x1 = SCREENWIDTH - ((type *)(prim))->x1; \
    ((type *)(prim))->x2 = SCREENWIDTH - ((type *)(prim))->x2
#define FlipQuad(type, prim)  \
    FlipTriangle(type, prim); \
    ((type *)(prim))->x3 = SCREENWIDTH - ((type *)(prim))->x3

/**
 * Mirror the horizontal coordinates of polygon primitives linked
 * into the active panel ordering table.  The chain is walked from the
 * table's last entry to the end marker, skipping empty link entries; flat,
 * Gouraud and textured triangles and quads are reflected across the screen
 * width, and other primitives are left alone.  Display calls this when the
 * flip-screen cheat is on.
 */
void FlipPrimitives(void)
{
    // The commands without their lowest bits, which select texture and transparency modes.
    enum { EndOfChain = 0xffffff, PrimitiveMask = 0x7c };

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
            Uint8 code = pPrim->code & PrimitiveMask;
            switch (code)
            {
            case PolyF3Code: FlipTriangle(POLY_F3, pPrim); break;
            case PolyFT3Code: FlipTriangle(POLY_FT3, pPrim); break;
            case PolyG3Code: FlipTriangle(POLY_G3, pPrim); break;
            case PolyGT3Code: FlipTriangle(POLY_GT3, pPrim); break;
            case PolyF4Code: FlipQuad(POLY_F4, pPrim); break;
            case PolyFT4Code: FlipQuad(POLY_FT4, pPrim); break;
            case PolyG4Code: FlipQuad(POLY_G4, pPrim); break;
            case PolyGT4Code: FlipQuad(POLY_GT4, pPrim); break;
            case Tile1Code:
                // Single-pixel tiles are left in place.
                break;
            }
            pPrim = (P_TAG *)pPrim->addr;
        }
    }
}

/**
 * Render one camera viewport: the environment, the skaters, the gameplay
 * objects, effects, and background.  A one-player
 * skater with a shadow is drawn a second time, flattened along the normal of
 * the ground below.
 *
 * @param pViewport  Projection and screen bounds for this render pass.
 * @param ViewportNumber  Camera and ordering-table slice used by the viewport.
 * @return Nothing, though a number is declared.
 */
Sint32 Display_Viewport(SViewport *pViewport, Sint32 ViewportNumber)
{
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

    OldSP = (void *)SetSp(DisplayStackAddress);
    GSkater[0]->TempTransform();
    if (GSkater[1] != 0) GSkater[1]->TempTransform();
    SetSp((unsigned long)OldSP);

    GSkater[0]->HandleBloodSplat();
    if (GSkater[1] != 0) GSkater[1]->HandleBloodSplat();

    Sint32 t1 = M3d_OTPushback;
    Sint32 t2 = M3d_OTPushback2;
    M3d_OTPushback = -64;
    if (GSkater[0]->mPhysicsState != PHYSICS_ON_GROUND && GSkater[0]->mInBail == 0)
    {
        M3d_OTPushback2 = 128;
    }
    else
    {
        M3d_OTPushback2 = 0;
    }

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

    Bit_Display();
    M3d_Render(BaddyList);
    M3d_Render(PowerUpList);
    if (ViewportMode == VIEWPORT_FULL && !Cheat_30)
    {
        M3d_RenderBackground(BackgroundList);
    }

    M3d_RenderCleanup();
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

    if (Cheat_FlipScreen)
    {
        FlipPrimitives();
    }

    Font_Display();
    if (!Cheat_Light) Panel_Display();
    if (!GSkater[1])
    {
        if (GSkater[0]->mManual && GSkater[0]->mAnimMode == CSuper::ANIM_PINGPONG)
        {
            Panel_BalanceUD(GSkater[0]->mManualLean, BalanceLimit, 30, 200, 120, BalanceLineColor, BalanceMarkerColor);
        }
    }
    else
    {
        if (GSkater[0]->mManual && GSkater[0]->mAnimMode == CSuper::ANIM_PINGPONG)
        {
            Panel_BalanceUD(GSkater[0]->mManualLean, BalanceLimit, 25, 80, 120, BalanceLineColor, BalanceMarkerColor);
        }
        if (GSkater[1]->mManual && GSkater[1]->mAnimMode == CSuper::ANIM_PINGPONG)
        {
            Panel_BalanceUD(GSkater[1]->mManualLean, BalanceLimit, 25, 336, 120, BalanceLineColor, BalanceMarkerColor);
        }
    }

    Pad_Restore();
    Front_Update();
    Pad_Remap();
    Front_Display();
    Mess_Display();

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
static Uint32 LoopTimer = 0;

/** Entry of FPS that the next frame fills. */
Sint32 FPSIndex = 0;

/** Bottom of the list of light settings. */
Sint32 MickY = 0;

/** A line of the list of light settings: its name and its value. */
struct SMod
{
    char *pName;
    Sint32 Value;
};

/** Places of the light settings in the list: groups of a brightness with its red, green and blue, and an angle.
    The mask gives the first place of a group. */
enum { ModGroupMask = 0xfffc, ModAmbient = 0, ModBottom = 4, ModTop = 8, ModMiddle = 12, ModAngle = 16, NumMods = 17 };

/** Step of a light setting and the most a brightness can have. */
enum { ModStep = 64, MaxModValue = 0x2000 };

// clang-format off
/** The ambient light and the three lamps of the first skater, and the angle of the third lamp. */
static SMod Mods[NumMods] =
{
    {"Amb", 0}, {"  R", 0}, {"  G", 0}, {"  B", 0},
    {"Bot", 0}, {"  R", 0}, {"  G", 0}, {"  B", 0},
    {"Top", 0}, {"  R", 0}, {"  G", 0}, {"  B", 0},
    {"Mid", 0}, {"  R", 0}, {"  G", 0}, {"  B", 0},
    {"Ang", 0}
};
// clang-format on

/** Line of the list that the pad changes, and whether Up and Down were let go since the last step. */
static Sint32 SelectedMod = 0;
static Sint32 ModReleased = 0;

/**
 * Bring the brightness of a light and its colors in line after one of them has
 * changed. The brightness is that of the strongest color. The name is a best guess.
 *
 * @param Changed  Place in the list of the value that has changed.
 */
void Light_MatchMods(Sint32 Changed)
{
    if (Changed < ModAngle)
    {
        Sint32 Group = Changed & ModGroupMask;
        Sint32 Brightness = Mods[Group].Value;
        Sint32 R = Mods[Group + 1].Value;
        Sint32 G = Mods[Group + 2].Value;
        Sint32 B = Mods[Group + 3].Value;

        Sint32 Strongest = R;
        if (Strongest < G) Strongest = G;
        if (Strongest < B) Strongest = B;

        if (Changed == Group)
        {
            if (R == G && G == B)
            {
                R = G = B = Brightness;
            }
            else
            {
                R = R * Brightness / Strongest;
                G = G * Brightness / Strongest;
                B = B * Brightness / Strongest;
            }
            Mods[Group + 1].Value = R;
            Mods[Group + 2].Value = G;
            Mods[Group + 3].Value = B;
        }
        else
        {
            Mods[Group].Value = Strongest;
        }
    }
}

/**
 * Show the lights on the first skater as a list and put them on him. While the
 * level stands still, the pad changes them: Up and Down choose a line, Left and
 * Right change its value. Otherwise the list follows the lights of the skater.
 * The name is a best guess.
 */
void Light_DisplayMods(void)
{
    static char Text[NumMods][30];

    MickY = MickX = 20;
    for (Sint32 i = 0; i < NumMods; i++)
    {
        sprintf(Text[i], "%s %d", Mods[i].pName, Mods[i].Value);
        if (i != SelectedMod)
            Font_String(MickX, MickY, Text[i], 80, 30, 30, 1);
        else
            Font_String(MickX, MickY, Text[i], 128, 128, 128, 1);
        MickY += 10;
    }

    Sint32 X = Sine(Mods[ModAngle].Value);
    Sint32 Y = 0;
    Sint32 Z = Cosine(Mods[ModAngle].Value);
    static char Direction[30];
    sprintf(Direction, "%d,%d,%d", X, Y, Z);
    Font_String(MickX, MickY, Direction, 30, 80, 30, 1);
    MickY += 10;

    if (GameFrozen)
    {
        if (Pad[0].Up.Pressed || Pad[0].Down.Pressed)
        {
            if (ModReleased)
            {
                if (Pad[0].Up.Pressed)
                {
                    if (SelectedMod > 0) SelectedMod--;
                }
                if (Pad[0].Down.Pressed)
                {
                    if (SelectedMod < ModAngle) SelectedMod++;
                }
            }
            ModReleased = 0;
        }
        else
        {
            ModReleased = 1;
        }

        if (Pad[0].Left.Pressed)
        {
            Mods[SelectedMod].Value -= ModStep;
            if (Mods[SelectedMod].Value < 0 && SelectedMod < ModAngle) Mods[SelectedMod].Value = 0;
            if (SelectedMod == ModAngle) Mods[ModAngle].Value &= AngleMask;
            Light_MatchMods(SelectedMod);
        }
        if (Pad[0].Right.Pressed)
        {
            Mods[SelectedMod].Value += ModStep;
            if (Mods[SelectedMod].Value > MaxModValue && SelectedMod < ModAngle) Mods[SelectedMod].Value = MaxModValue;
            if (SelectedMod == ModAngle) Mods[ModAngle].Value &= AngleMask;
            Light_MatchMods(SelectedMod);
        }
    }
    else
    {
        Mods[ModAmbient + 1].Value = GSkater[0]->mpLight->BackColor[0];
        Mods[ModAmbient + 2].Value = GSkater[0]->mpLight->BackColor[1];
        Mods[ModAmbient + 3].Value = GSkater[0]->mpLight->BackColor[2];
        Light_MatchMods(ModAmbient + 1);
        Mods[ModBottom + 1].Value = GSkater[0]->mpLight->ColorMatrix[0][0];
        Mods[ModBottom + 2].Value = GSkater[0]->mpLight->ColorMatrix[1][0];
        Mods[ModBottom + 3].Value = GSkater[0]->mpLight->ColorMatrix[2][0];
        Light_MatchMods(ModBottom + 1);
        Mods[ModTop + 1].Value = GSkater[0]->mpLight->ColorMatrix[0][1];
        Mods[ModTop + 2].Value = GSkater[0]->mpLight->ColorMatrix[1][1];
        Mods[ModTop + 3].Value = GSkater[0]->mpLight->ColorMatrix[2][1];
        Light_MatchMods(ModTop + 1);
        Mods[ModMiddle + 1].Value = GSkater[0]->mpLight->ColorMatrix[0][2];
        Mods[ModMiddle + 2].Value = GSkater[0]->mpLight->ColorMatrix[1][2];
        Mods[ModMiddle + 3].Value = GSkater[0]->mpLight->ColorMatrix[2][2];
        Light_MatchMods(ModMiddle + 1);
    }

    GSkater[0]->mpLight->BackColor[0] = Mods[ModAmbient + 1].Value;
    GSkater[0]->mpLight->BackColor[1] = Mods[ModAmbient + 2].Value;
    GSkater[0]->mpLight->BackColor[2] = Mods[ModAmbient + 3].Value;
    GSkater[0]->mpLight->ColorMatrix[0][0] = Mods[ModBottom + 1].Value;
    GSkater[0]->mpLight->ColorMatrix[1][0] = Mods[ModBottom + 2].Value;
    GSkater[0]->mpLight->ColorMatrix[2][0] = Mods[ModBottom + 3].Value;
    GSkater[0]->mpLight->ColorMatrix[0][1] = Mods[ModTop + 1].Value;
    GSkater[0]->mpLight->ColorMatrix[1][1] = Mods[ModTop + 2].Value;
    GSkater[0]->mpLight->ColorMatrix[2][1] = Mods[ModTop + 3].Value;
    GSkater[0]->mpLight->ColorMatrix[0][2] = Mods[ModMiddle + 1].Value;
    GSkater[0]->mpLight->ColorMatrix[1][2] = Mods[ModMiddle + 2].Value;
    GSkater[0]->mpLight->ColorMatrix[2][2] = Mods[ModMiddle + 3].Value;
    GSkater[0]->mpLight->LightMatrix[2][0] = X;
    GSkater[0]->mpLight->LightMatrix[2][1] = Y;
    GSkater[0]->mpLight->LightMatrix[2][2] = Z;
}

/** Longest frame, in vertical blanks, that larger steps make up for; with longer ones the game slows down. */
enum { MaxFrameBlanks = 5 };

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
 * Updates the game time scale from a rolling three-frame average and draws
 * the optional frame-rate diagnostic.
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
        if (Cheat_SlowMo)
        {
            TimeScale /= 4;
        }

        TimeScaleSquared = (TimeScale * TimeScale) >> TimeScaleShift;
        XFramesShifted += TimeScale * 2;
        XFrames = XFramesShifted >> TimeScaleShift;
    }

    if (Cheat_FPS)
    {
        static Sint32 FPS_Pulse;
        FPS_Pulse += 10;
        FPS_Pulse &= 127;

        static char tmp1[100];
        sprintf(tmp1, " %d FPS", AverageFPS);
        if (!GameFrozen)
        {
            if (AverageFPS >= 25)
            {
                Font_String(450, 210, tmp1, 50, 100, 50, 1);
            }
            else if (AverageFPS >= 22)
            {
                Font_String(450, 210, tmp1, 100, 100, 50, 1);
            }
            else
            {
                Font_String(450, 210, tmp1, 50 + FPS_Pulse, 50, 50, 1);
            }
        }
    }
    if (Cheat_Light)
    {
        Light_DisplayMods();
    }
}

/**
 * Resets per-game state before a level starts: clears the pad-clear
 * requests and GState, sets each viewport's field of view (narrower for the
 * side-by-side and quarter-screen layouts), zeroes the frame and vblank
 * counters, leaves the shell, clears controller input and EndCode, reseeds
 * the random number generator with a fixed value, flushes the collision
 * cache, makes sure the trick table is loaded, and starts a random XA track.
 *
 * @return Nonzero once the XA track has started seeking. Nothing uses it.
 */
Sint32 PlayAway_Init(void)
{
    char tex[2][16];

    GClear1 = 0;
    GClear2 = 0;

    // The names of the players' boards are made ready, but nothing uses them.
    strcpy(tex[0], Stats[SelectedSkater].Boards[GCareer.LastDeck[0]].BoardTexture);
    strcpy(tex[1], Stats[SelectedSkater2].Boards[GCareer.LastDeck[1]].BoardTexture);

    for (Sint32 i = 0; i < 2; i++)
        tex[i][1] = '_';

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
    return Redbook_XAPlayRandom();
}

/**
 * Set up a skater's model and animation order.
 *
 * A skater built by a player is put together from its parts.  Any other
 * skater takes the model of the costume, and the "sk2anim" animation hierarchy
 * is ordered against the model's hierarchy.
 *
 * @param skaterIndex  Player who controls the skater.
 * @param pBruce       Skater to set up.
 * @param filename     Skater model name.
 */
void SetSkater(Sint32 skaterIndex, CBruce *pBruce, char *filename)
{
    if (Create_UseSkater(pBruce->mSkaterType))
    {
        Create_BuildCustomSkater(GCustomSkater[skaterIndex], pBruce);
    }
    else
    {
        pBruce->InitItem(filename);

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
}

/**
 * Resets the trick tips, then creates the on-screen skaters and a
 * normal-mode camera following each.
 * Two skaters are made in two-player games other than HORSE and a contest, one
 * otherwise; the first is SelectedSkater and the second SelectedSkater2, who is
 * also the one when the second player of HORSE has the turn.  Each loads its
 * model (the two-player model when two are on screen) and has its animations
 * mirrored when it rides regular.  The two skaters are linked to each other in
 * two-player games, and a competition level of the career or a contest that is
 * not restarting or replaying a video starts the camera's competition intro.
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
        pBruce->mSkaterType = SelectedSkater;
        pBruce->mCustomSkaterID = SelectedCustomSkater;
        if (i > 0 || (GGame == GAME_HORSE && GHorsePlayer != 0))
        {
            pBruce->mSkaterType = SelectedSkater2;
            pBruce->mCustomSkaterID = SelectedCustomSkater2;
        }
        CCamera *pCam = new CCamera(pBruce, 0);
        pCam->SetMode(CAMERAMODE_NORMAL);
        pBruce->mpCamera = pCam;
        if (NumberOfOnscreenSkaters > 1)
            SetSkater(i, pBruce, GetPSXName2(pBruce->mSkaterType, MultiPlayerCostume[i]));
        else
            SetSkater(i, pBruce, GetPSXName(pBruce->mSkaterType, MultiPlayerCostume[i]));
        if (Stats[pBruce->mSkaterType].Ability[SkaterStanceSlot] == StanceRegular) pBruce->mExtraFlags |= CSuper::EXTRAFLAGS_FLIPANIM;
    }
    if (GNumberOfPlayers == 2)
    {
        GSkater[1]->mpOtherPlayer = GSkater[0];
        GSkater[0]->mpOtherPlayer = GSkater[1];
    }
    if (Competition_InCompetition() && GVideoRestart.NumSkaters == 0 && GVideoReplay == 0)
    {
        GSkater[0]->mpCamera->StartCompetitionIntro();
    }
}

/**
 * Brings a level up to its first logic frame.  Restarts the attract timer and
 * the crowd.  When the attract demo is due, its next replay is loaded from the
 * disc.  Without a replay, recording starts, unless the introduction of a
 * competition runs.
 * In a career level that is not a competition, the SKATE letters and the secret
 * tape are removed when the career (or the replay being played) has already
 * collected them.
 * The camera is then settled by running ten AI passes with the skater launched
 * along its facing vector.  A replay that was asked for but is not there paints
 * the "load failed" prompt, waits for X or Start, and leaves
 * ENDCODE_LOADVIDEOFAILED so the main loop quits back to the front end.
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

    if (GVideoRestart.NumSkaters > 0 && DemoTimer == 0)
    {
        Front_SetLoadAction(LOAD_VIDEO);
        Mess_SetCurrentFont("ingame1.fnt");
        HiRes_ClearOTag();
        ResetOT();
        SetClippingBox(0, 0, SCREENWIDTH, SCREENHEIGHT);
        DrawColoredBox(0, 0, SCREENWIDTH, SCREENHEIGHT, 0, 0, 0);
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_SetScale(255);
        Mess_SetRGB(150, 100, 25, 0);
        Mess_DrawText(256, 110, GameText.pLoadFailed, 1);
        Mess_DrawText(256, 130, GameText.pPressXToContinue, 1);
        HiRes_DrawOTag();
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        while (Pad[0].X.Triggered == 0 && Pad[1].X.Triggered == 0 && Pad[0].Start.Triggered == 0 && Pad[1].Start.Triggered == 0)
        {
            Pad_Update();
        }
        EndCode = ENDCODE_LOADVIDEOFAILED;
        return;
    }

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
            return;
        }
        else
        {
            SVideoHead *VH = (SVideoHead *)GVInfo1.pBlockStart;
            GVideoRestart.NumSkaters = VH->NumSkaters;
            GVideoRestart.Skater = VH->Skater;
            GVideoRestart.Skater2 = VH->Skater2;
            GVideoRestart.Level = VH->Level;
            GVideoRestart.GGame = VH->GGame;
            GVInfo1.NumFrames = VH->NumFrames;
            for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
                GVInfo1.Highlights[i] = VH->Highlights[i];
            if (GVideoRestart.NumSkaters == 2)
            {
                SVideoHead *VH = (SVideoHead *)GVInfo2.pBlockStart;
                GVInfo2.NumFrames = VH->NumFrames;
                for (Sint32 i = 0; i < MAX_HIGHLIGHTS; i++)
                    GVInfo2.Highlights[i] = VH->Highlights[i];
            }
        }
        GVideoReplay = ReplayWholeRun;
        GVideoRestart.NumSkaters = -GVideoRestart.NumSkaters;
        Front_DemoFont = *FontManager::GetFont("s2tricks.fnt");
        Front_DemoFont.JustX = JUST_CENTER;
        Front_DemoFont.JustY = JUST_TOP;
        Front_DemoFont.Shadow = true;
        Front_DemoFont.SpaceX = 3;
        Front_DemoFont.SpaceY = 1;
        Front_DemoFont.Scale = NormalTextScale;
        Front_DemoFont.ShadowDx = 2;
        Front_DemoFont.ShadowDy = 2;
    }

    if (GVideoReplay == 0)
    {
        if (GGame == GAME_CAREER)
        {
            GVideoFlags = 0;
            if (Career_GotGoalType(GOAL_TAPE) != 0)
            {
                GVideoFlags |= VideoTapeTaken;
            }
            if (Career_GotGoalType(GOAL_LETTERS) != 0)
            {
                GVideoFlags |= VideoLettersTaken;
            }
        }
        else
        {
            GVideoFlags = VideoTapeTaken | VideoLettersTaken;
        }
    }
    else
    {
        GVideoFlags = Card_VideoHeader(GVInfo1.pBlockStart)->VideoFlags;
    }

    if (GGame == GAME_CAREER && Levels[GLevel].isCompetition == 0)
    {
        if ((GVideoFlags & VideoLettersTaken) != 0)
        {
            GPowS->mLifetime = 1;
            GPowK->mLifetime = 1;
            GPowA->mLifetime = 1;
            GPowT->mLifetime = 1;
            GPowE->mLifetime = 1;
        }
        if ((GVideoFlags & VideoTapeTaken) != 0)
        {
            GPowTape->mLifetime = 1;
        }
    }

    if (GVideoReplay != 0)
    {
        CBruce *pSkater = SKATER_FIRST;
        CBruce *pSkater2 = SKATER_NEXT(pSkater);

        if (GVideoReplay > 0)
        {
            GVInfo1.ReplayHighlight = GVideoReplay;
            GVInfo2.ReplayHighlight = GVideoReplay;
            Video_Start(pSkater, VIDEO_PLAYBACK, GVInfo1.Highlights[GVideoReplay - 1].FromFrame, GVInfo1.Highlights[GVideoReplay - 1].ToFrame);
            if (pSkater2 != 0)
            {
                Video_Start(pSkater2, VIDEO_PLAYBACK, GVInfo1.Highlights[GVideoReplay - 1].FromFrame, GVInfo1.Highlights[GVideoReplay - 1].ToFrame);
            }
            Video_SyncObsIfNeeded();
        }
        else
        {
            GVideoReplay = 0;
            GVInfo1.ReplayHighlight = 0;
            GVInfo2.ReplayHighlight = 0;
            Video_Start(pSkater, VIDEO_PLAYBACK, 1, VideoNoEndFrame);
            if (pSkater2 != 0)
            {
                Video_Start(pSkater2, VIDEO_PLAYBACK, 1, VideoNoEndFrame);
            }
        }
        GState = RUN_GOING;
        Flash_Reset();
        SKATER_FIRST->mPlayTime = Xblanks + CBruce::ReplayDurationTicks;
        if (MechList->mNextItem != 0) SKATER_NEXT(MechList)->mPlayTime = Xblanks + CBruce::ReplayDurationTicks;
    }
    else
    {
        Video_Cleanup();
        CBruce *pSkater = SKATER_FIRST;
        CBruce *pSkater2 = SKATER_NEXT(pSkater);
        if (GVInfo1.VideoMode == VIDEO_OFF && CAMERA_FIRST->InCompetitionIntro() == 0)
        {
            Video_Start(pSkater, VIDEO_RECORD, 1, VideoNoEndFrame);
            if (pSkater2 != 0)
            {
                Video_Start(pSkater2, VIDEO_RECORD, 1, VideoNoEndFrame);
            }
            Card_VideoHeader(GVInfo1.pBlockStart)->VideoFlags = GVideoFlags;
        }
    }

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
}

/** Running byte count for the memory report. */
Sint32 MemTotal = 0;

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
 * Finishes a run once the game is over and every skater has come to rest
 * (rolling on the ground outside a manual, or stopped).  While GState is RUN_ENDING
 * the GSpin countdown runs only on frames when the skaters are at rest.
 * When it expires with a landed trick score still pending outside HORSE, the
 * camera spin stops and the check repeats next frame; otherwise the rolling
 * sounds and the second skater's grind sound are stopped (for the first
 * skater a live grind handle stops his wallride voice and is cleared),
 * GState returns to RUN_GOING, and the end-heat menu (career competitions) or
 * end-level menu is switched on.
 */
void CheckEndGame(void)
{
    if (!((GSkater[0]->mPhysicsState == PHYSICS_ON_GROUND && GSkater[0]->mManual == 0) || GSkater[0]->mPhysicsState == PHYSICS_STOPPED)) return;
    if (!(GSkater[1] == 0 || (GSkater[1]->mPhysicsState == PHYSICS_ON_GROUND && GSkater[1]->mManual == 0) || GSkater[1]->mPhysicsState == PHYSICS_STOPPED)) return;

    if (GState == RUN_ENDING && --GSpin < 1)
    {
        if (GGame != GAME_HORSE && GSkater[0]->mPanelData.mLandedTotal != 0)
        {
            GSpinSpeed = 0;
            GSpin = 1;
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
        if (Competition_InCompetition())
            Front_SwitchOnEndHeat();
        else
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
 * turns the cameras while the game-over spin is running (a paused or frozen
 * game over runs only the cameras).  The panel, trick tips, messages, spooling
 * and file I/O update every frame, HORSE shows its name entry or start menu at
 * the start of a turn, and EndCode becomes ENDCODE_BRUCEDIED when the first
 * skater is dead.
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

    Font_Reset();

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

/**
 * Print a number of bytes and its percentage of the console's memory, and add it
 * to the running count. The name is a best guess.
 */
void ReportMem(const char *name, Sint32 bytes)
{
    const Sint32 ramBytes = 2 * 1024 * 1024;
    printf("%5d,%03d - %s (%d%%)\n", bytes / 1000, bytes % 1000, name, bytes * 100 / ramBytes);
    MemTotal += bytes;
}

/**
 * Report the memory in use after a level has loaded. The name is a best guess.
 */
void TellMem(void)
{
    Sint32 codeEnd = (Sint32)EndOfCode;

    printf("\nMEMORY USAGE  (1K = 1000 bytes\n\n");
    ReportMem("System Area", 32 * 1024);
    ReportMem("Code", codeEnd - (Sint32)_text_obj);
    ReportMem("Tables and Variables", TopOfCode - codeEnd);

    // Begin a separate tally for the big heap.
    MemTotal = 0;
    ReportMem("2 Poly Buffers ", 2 * POLYBUFFERSIZE);
    // Db_Init requests two extra bytes after each table of 32-bit entries.
    Sint32 tableBytes = Db_OTSize() * sizeof(Uint32) + DbPanelEntries;
    ReportMem("2 OTs", 2 * tableBytes);
    ReportMem("Tricks.bin", Mem_GetBlockSize(GTricks));

    const Sint32 regionCount = sizeof(PSXRegion) / sizeof(PSXRegion[0]);
    for (Sint32 i = 0; i < regionCount; ++i)
    {
        if (PSXRegion[i].pPSX) ReportMem(PSXRegion[i].Filename, PSXRegion[i].Size);
    }

    ReportMem(".TRG file", TrigFileSize);
    ReportMem("CClass usage", TotalCClassUsage);
    ReportMem("Command Point usage", TotalCommandPointMemory);
    ReportMem("Palletes", TotalPaletteUsage);
    ReportMem("Pack Regions", TotalPackUsage);
    ReportMem("Texture Info", TotalTextureUsage);
    ReportMem("VAB Headers", TotalVabUsage);
    ReportMem("Bits effects (glows, fringes)", TotalBitUsage);

    ReportMem("Skater 1 Decompress Buffer", Mem_GetBlockSize(GSkater[0]->mpDecompressedFrame));
    ReportMem("Skater 1 Video Replay buffer", Mem_GetBlockSize(GVInfo1.pBlockStart));
    if (GSkater[1])
    {
        ReportMem("Skater 2 Decompress Buffer", Mem_GetBlockSize(GSkater[1]->mpDecompressedFrame));
        ReportMem("Skater 2 Video Replay buffer", Mem_GetBlockSize(GVInfo2.pBlockStart));
    }

    ReportMem("Other Heap Usage", Used[BIGHEAP] - MemTotal);
    printf("---------\n");
    ReportMem("Free Memory", HeapDefs[BIGHEAP][HTOP] - HeapDefs[BIGHEAP][HBOT] - Used[BIGHEAP]);
    printf("---------\n");
    Mem_SuperDebugUsage();
}

/** Frame of a level in which the use of the memory is reported. */
enum { MemDumpFrame = 5 };

/**
 * Plays a level: initializes the game, then runs the system logic, game logic
 * and display each frame until EndCode is set.  With Circle held in the fifth
 * frame, the use of the memory is reported.  The automatic test ends a level
 * after half a second.  Finally the tricks are unloaded, both pad ports are
 * enabled, spooling is finished, the display buffers are reset and the crowd
 * is stopped.
 */
void PlayAway(void)
{
    Game_Init();
    MemDumpLoop = 0;
    GStartTime = Vblanks;
    while (EndCode == ENDCODE_NONE)
    {
        MemDumpLoop++;
        if (Pad[0].Circle.Pressed && MemDumpLoop == MemDumpFrame) TellMem();

        System_Logic();
        Game_Logic();
        if (EndCode != ENDCODE_NONE) break;

        Db_WaitRender();
        Game_Display();
        MainLoop_End();
        if (Cheat_AutoTest && Vblanks > FramesPerSecond / 2) EndCode = ENDCODE_TWEAKJUMP;
    }

    UnloadGTricks();
    PadEnableCom(3);
    Spool_Sync();
    M3d_OTPushback = 1;
    Db_WaitRender();
    DrawSync(0);
    Db_Init(0, 0);
    Crowd_Stop();
}

/** Nothing uses it. */
Sint32 DemoDiskMode = 0;

/**
 * Initializes the game systems, plays the startup movies, shows a picture for
 * a moment and enters the front end, which is never left.
 *
 * @return 0
 */
Sint32 main(void)
{
    printf("xxx main\n");
    Reloc_Init();
    printf("9,");
    Options_Init();
    printf("10,");
    printf("11,");
    Init_AtStart();
    printf("12,");
    Init_Restart(PACK512x240, SMALL_HEAP_SIZE);
    printf("13\n");
    Db_Init(0, 0);
    Mem_SuperDebugUsage();

    Pad_Update();
    if (!Pad[0].Start.Pressed && (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-MOVIE_ACTIVISIONLOGO);
    }

    Pad_Update();
    if (!Pad[0].Start.Pressed && (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-MOVIE_LOGO);
    }

    Pad_Update();
    if (!Pad[0].Start.Pressed && (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-MOVIE_INTRO);
    }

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

    FrontEnd2_Main();

    return 0;
}

/** Play a level with a skater. */
void kickIt(Sint32 Selected, Sint32 guy)
{
    SelectedSkater = guy;
    GLevel = Selected;
    kickIt(Selected);
}

/**
 * Play the level that was chosen, as often as it ends with ENDCODE_TWEAKJUMP.
 *
 * @param level  Not used. GLevel has the level.
 * @return Always 0.
 */
Sint32 kickIt(Sint32 level)
{
    Init_Restart(PACK512x240, SMALL_HEAP_SIZE);
    Init_ForGame();
    if (GAutoTest) DumpAutoTest();
    Cheat_AutoTest = GAutoTest;
    Front_LoadGame();

    if (BackOut)
    {
        if (DemoTimer)
            StartScreen = START_AFTER_DEMO;
        else
            StartScreen = START_LEVEL;
        BackOut = 0;
        Init_Restart(PACK512x240, SMALL_HEAP_SIZE);
        return 0;
    }

    if (GGame == GAME_HORSE) Horse_Reset();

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
            printf("ENDCODE_TWEAKJUMP\n");
            if (GEditedPark)
                Init_Cleanup(LEVEL_EDITOR_CLEANUP);
            else
                Init_Cleanup(SOFT_CLEANUP);
            if (Competition_NeedToLoadNewSkater)
            {
                Competition_LoadNewSkater();
                Competition_NeedToLoadNewSkater = 0;
            }
            CreateSkatersAndCameras();
            Trig_ParseTRGFile();
            Rail_CreateRails();
            Trig_ExecuteRestart();
        }
    } while (EndCode == ENDCODE_TWEAKJUMP);
    printf("not .... ENDCODE_TWEAKJUMP, exiting LaunchGame\n");

    if (GEditedPark)
    {
        if (PSXRegion[GenerateRegion].pColourTable) Mem_Delete(PSXRegion[GenerateRegion].pColourTable);
        PSXRegion[GenerateRegion].pColourTable = 0;
        pColourTable = 0;
    }
    Panel_Uninit();
    Init_Restart(PACK512x240, SMALL_HEAP_SIZE);
    GNumberOfPlayers = 1;
    return 0;
}
