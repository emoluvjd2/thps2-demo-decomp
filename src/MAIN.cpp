// MAIN.cpp -- Game setup and main loop: skater and camera creation, per-frame
// logic and display, viewport and rectangle drawing, texture replacement, FPS display

#include "TYPES.h"
#include "MAIN.h"
#include "BMP8.h"

// Camera list, demo timer, environment list, level, replay descriptors,
// polygon-buffer size, palette area and display buffer.
#include "CAMERALIST.h"
#include "DEMOTIMER.h"
#include "ENVIROLIST.h"
#include "GLEVEL.h"
#include "VIDEOINFO.h"
#include "POLYBUFFERSIZE.h"
#include "PAL256.h"
#include "PDOUBLEBUFFER.h"
#include "APOCALYPSEVIEWPORT.h"
#include "GSKATER_STATE.h"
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
#include "HIRES.h"
#include "INIT.h"
#include "PACK.h"
#include "POWERUP.h"
#include "CPOWERUP.h"
#include "REDBOOK.h"
#include "SHATTER.h"
#include "STATS.h"
#include "BOARDSTATSSTATE.h"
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

// FILEIO declares C++ functions, so it is included outside the C-linkage
// block below.
#include "FILEIO.h"
#include "MEM.h"
#include "SPOOL.h"
#include "PSXREGION.h"
#include "CBRUCE.h"
#include "STARTUPGAMESTATE.h"
#include "FRONTFLOWSTATE.h"
#include "GENERATELEVEL.h"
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

// Camera-selection and body-list declarations used by Display_Viewport.
#include "CAMERASELECTION.h"
#include "BODYLISTS.h"
#include "MECHLIST.h"
#include "M3DCOLIJ.h"
#include "CREATE.h"
#include "SVIDEOINFO.h"
#include "LOCALTXT.h"
#include "DEMONAME.h"
#include "SFX.h"

/** Persistent career/save state, zeroed at startup. */
SCareer GCareer;

/** Temporary controller state used while remapping or restoring input. */
SControl TempPad;

/** Mirror the rendered image horizontally. */
Sint32 Cheat_FlipScreen = 0;

/** Loaded trick data shared with the skater logic. */
Sint16 *GTricks = 0;

#include "COMPCHECK.h"

/** Logic count, duration, button and state of one recorded demo step. */
struct SDemo {
    Uint32 Logics;
    Uint16 Time;
    Uint8 Button;
    Uint8 State;
};

/** Four recorded controller steps from the demo. */
SDemo pLittleDemo[4] =
{
    {5, 5, 10, 1},
    {5, 5, 0, 1},
    {5, 5, 2, 1},
    {10, 0xffff, 0, 0},
};

/** Full-screen viewport used by the single-screen mode (ViewportMode 0). */
SViewport ApocalypseViewport =
    {DbScreenWidth, DbScreenHeight, 0, 0, 10, 30000, 0, 0, 0, 0};

/** Left half of the two-player horizontal layout. */
SViewport LeftViewport =
    {254, DbScreenHeight, 0, 0, 10, 30000, 0, 0, 0, 0};

/** Right half of the two-player horizontal layout. */
SViewport RightViewport =
    {DbScreenWidth, DbScreenHeight, 258, 0, 10, 30000, 0, 0, 0, 0};

/** Top half of the two-player vertical layout. */
SViewport TopViewport =
    {DbScreenWidth, 118, 0, 0, 10, 30000, 0, 0, 0, 0};

/** Bottom half of the two-player vertical layout. */
SViewport BottomViewport =
    {DbScreenWidth, DbScreenHeight, 0, 122, 10, 30000, 0, 0, 0, 0};

/** Top-left quadrant of the four-way layout. */
SViewport TopLeftViewport =
    {256, 120, 0, 0, 10, 30000, 0, 0, 0, 0};

/** Bottom-right quadrant of the four-way layout. */
SViewport BottomRightViewport =
    {DbScreenWidth, DbScreenHeight, 256, 120, 10, 30000, 0, 0, 0, 0};

/** Enlarged top-left viewport used by asymmetric layouts. */
SViewport TopLeftBigViewport =
    {304, 152, 0, 0, 10, 30000, 3413, 0, 0, 0};

/** Small bottom-right viewport paired with TopLeftBigViewport. */
SViewport BottomRightBigViewport =
    {DbScreenWidth, DbScreenHeight, 208, 88, 10, 30000, 0, 0, 0, 0};

/** Game mode, auto-test settings, cheat flags, water levels and frame state. */
Sint32 GGame = 1;
Sint32 GNumberOfPlayers = 1;
Sint32 GAutoTest = 0;
Sint32 GAutoPlayer1 = 0;
Sint32 GAutoPlayer2 = 0;
Sint32 GAutoLevel = 0;
Sint32 GAutoGame = 0;
Sint32 GAutoPlayer1a = 0;
Sint32 GAutoPlayer2a = 0;
Sint32 GAutoLevela = 0;
Sint32 GAutoGamea = 0;
Sint32 GHorseWordChosen = 0;
Sint32 Mick_MapMode = 0;
Sint32 Mick_MapDoit = 0;
Sint32 SelectedSkater2 = 0;

/** Optional auto-test restart label displayed over the current frame. */
static char *pAutoTestRestartName = 0;

EEndCode EndCode = ENDCODE_NONE;
Sint32 TTime = 0;
Sint32 EveryOther = 0;
Sint32 Restart = 0;
Sint32 CurrentWaterLevel = INT_MAX;
Sint32 CurrentWaterLevel2 = INT_MAX;
Sint32 CurrentDualShockLevel = 2;
Sint32 GameFrozen = 0;
Sint32 Cheat_PanelOn = 1;
Sint32 Cheat_L2KillsBaddies = 0;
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
Sint32 PolyBufferBytesUsed = 0;
Sint32 MusicStopped = 0;
VECTOR Zero = {0, 0, 0, 0};
Sint32 TotalCClassUsage = 0;
Sint32 Mick_Darkness = 0;
Sint32 ViewportMode = 0;
Sint32 PatchX = 16;
Sint32 PatchY = 150;

/**
 * Globals without initializers, in the order MAIN.h declares them: the words
 * at the end of the unit's small data, after its functions' literals.
 */
void *OldSP;
Sint32 CurrentGameLevel;
Sint32 CurrentWaterDamage;
Sint32 CurrentDifficultyLevel;
Sint32 XFrames;
Sint32 TimeScale;
Sint32 TimeScaleSquared;
Uint8 *PolyBufferEnd;
Sint32 GState;
Sint32 GSpin;
Sint32 GSpinSpeed;
Sint32 GStartTime;
Sint32 GSkaterRegion[2];
Sint32 GHorsePlayer;
Sint32 GHorseMode;
Sint32 GHorseScore;
Sint32 GHorseDoneStart;
Sint32 GHorseRestart;
/** Per-player counts of letters accumulated in the current HORSE round. */
Sint32 GHorseLetters[2];
Sint32 GHorseCursorPos;
Sint32 GHorseWaitTime;
Sint32 GHorseClearInput2;
char GVideoFlags;
Sint16 *GTricksKeys;
Sint16 *GGrindTricksList;
Sint16 *GBailsList;
CBruce *GSkater[2];

CPowerUp *GPowS;
CPowerUp *GPowK;
CPowerUp *GPowA;
CPowerUp *GPowT;
CPowerUp *GPowE;
CPowerUp *GPowTape;
Sint32 GClear1;
Sint32 GClear2;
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
Sint32 CloseCam;
Sint32 PrimitiveCount;
Sint32 XFramesShifted;
Sint32 FPS[3];
Sint32 LastXblanks;
Sint32 Profile_Bop;
Sprite *pScoreSprite;
Sprite *pSpecialSprite;
Sprite *pBarSprite;
Sprite *pPausedSprite;
Sint32 MemDumpLoop;
Sint32 DemoSize;

// Externals
extern "C"
{
    #include <STDIO.H>
    #include <STRINGS.H>
    #include <LIBAPI.H>
}

/** The display stack starts 16 words below the end of scratchpad RAM. */
static const unsigned long DisplayStackAddress =
    (unsigned long)getScratchAddr(ScratchpadDisplayStack);

/**
 * Test how easily a score code can be guessed, by trying random codes until
 * one is valid for the score. Nothing calls this, so the linker kept only
 * its two messages. The rest is inferred from them and from COMPCHECK.h.
 */
void CheckSum_TestGuesses(Uint32 Score, Sint32 MaxTries)
{
    Sint32 Tries;
    for (Tries = 1; Tries <= MaxTries; ++Tries)
    {
        Uint32 Guess = (Rnd(0x10000) << 16) | Rnd(0x10000);
        Uint8 Random = Guess ^ CHECKSUM_FINAL_XOR;
        if (CheckSum_Calculate(Score, Random, 0) == Guess)
        {
            printf("FOUND Valid checksum %lx , score %d, on the %dth try\n",
                   Guess, Score, Tries);
            return;
        }
    }
    printf("Tried\t%d randoms numbers, \n", MaxTries);
}

/**
 * Debug diagnostic: prints the previous auto-test level, players and game
 * with the debug font, then records the current values for the next call.
 */
void DumpAutoTest(void)
{
    DISPENV DispEnv;
    DRAWENV DrawEnv;
    char Temp[200];
    Sint32 n;

    SetDispMask(1);
    SetGraphDebug(0);
    FntLoad(0, 0);
    n = FntOpen(200, 175, 160, 16, 1, 1024);
    DrawSync(0);
    SetDefDrawEnv(&DrawEnv, 0, 0, DbScreenWidth, DbScreenHeight);
    PutDrawEnv(&DrawEnv);
    sprintf(Temp, "L-%d, P1-%d, P2-%d, G-%d", GAutoLevela, GAutoPlayer1a,
            GAutoPlayer2a, GAutoGamea);
    FntPrint(Temp);
    FntFlush(n);

    // Remember the current stats for the next display.
    GAutoLevela = GAutoLevel;
    GAutoPlayer1a = GAutoPlayer1;
    GAutoPlayer2a = GAutoPlayer2;
    GAutoGamea = GAutoGame;
}

/**
 * Hook for restarting the main-loop demo timer; the body is empty.  It is
 * called when the pads are initialized or a button is pressed, and when the
 * title screen or a game starts.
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
    void *pnew = Mem_New(size, 0, 1);
    size = (size + 3) & ~3;
    Uint32 *p = (Uint32 *)pnew;
    Sint32 i;
    for (i = 0; i < size / sizeof(*p); i++)
    {
        *p++ = 0;
    }
    TotalCClassUsage += size + MemAllocationOverhead;
    return pnew;
}

/**
 * Frees the allocation and subtracts the drop in Used[BigHeap] from
 * TotalCClassUsage.
 *
 * @param p  CClass allocation to release.
 */
void CClass::operator delete(void *p)
{
    Sint32 Before = Used[BigHeap];
    Mem_Delete(p);
    Before -= Used[BigHeap];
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
    PolyBufferEnd = (Uint8 *)((Uint32)(pDoubleBuffer->Polys +
                                       POLYBUFFERSIZE - PolyBufferReserve) &
        DbCachedAddressMask);
}

/**
 * Hook for servicing the development host connection at the end of each
 * frame; the body is empty.
 */
void PollHost(void)
{
}

/**
 * Ends the current game.  Fades out the XA music; in a graffiti game
 * (GGame 8) with unequal tag counts, updates each player's wins, losses and
 * streak and their best tag counts; then, if the game is still running,
 * starts the game-over spin (GState 1) and clears the second skater's lean.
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

            if (GHighTags1 < GSkater[0]->mTags)
                GHighTags1 = GSkater[0]->mTags;
            if (GHighTags2 < GSkater[1]->mTags)
                GHighTags2 = GSkater[1]->mTags;
        }
    }

    if (GState == 0)
    {
        GState = 1;
        GSpin = 80;
        GSpinSpeed = 64;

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
 * max 40), and a DR_TPAGE selecting subtractive blending.  Both are linked
 * into the second panel ordering-table entry, the DR_TPAGE ahead of the quad.
 * Nothing is drawn when the polygon buffer is full.
 */
void Mick_Darken(void)
{
    POLY_F4 *aPoly;
    DR_TPAGE *ptpage;
    Uint8 *newppoly;
    Uint32 *OTPos = pDoubleBuffer->PanelOT;

    if (Mick_Darkness < 40)
        Mick_Darkness += 4;

    aPoly = (POLY_F4 *)pPoly;
    ptpage = (DR_TPAGE *)(aPoly + 1);
    newppoly = (Uint8 *)(aPoly + 1) + sizeof(DR_TPAGE);
    if (newppoly <= PolyBufferEnd)
    {
        pPoly = (Uint32 *)newppoly;

        setPolyF4(aPoly);
        setSemiTrans(aPoly, 1);
        setRGB0(aPoly, Mick_Darkness, Mick_Darkness, Mick_Darkness);

        aPoly->x0 = 0;   aPoly->x1 = DbScreenWidth;
        aPoly->y0 = 0;   aPoly->y1 = 0;
        aPoly->x2 = 0;   aPoly->x3 = DbScreenWidth;
        aPoly->y2 = DbScreenHeight; aPoly->y3 = DbScreenHeight;
        addPrim(OTPos + 1, aPoly);

        ptpage->tag = FadePageTag;
        ptpage->code[0] = FadeSubtractiveMode;
        addPrim(OTPos + 1, ptpage);
    }
}

/**
 * Uploads an 8-bit BMP image held in memory to VRAM.  The palette is
 * converted to 15-bit colors and loaded as a 256-entry color table: an entry
 * with red and blue above 247 and no green becomes the transparent color 0,
 * and an entry whose channels are all below 8 (black after the conversion)
 * becomes 0x8000 so it stays opaque.  The bottom-up pixel rows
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
    Uint16 colorTab[Bmp8PaletteSize];
    RECT r;

    const Uint16 *header = (const Uint16 *)pData;
    Sint32 w, h;
    w = header[Bmp8WidthWord];
    h = header[Bmp8HeightWord];

    Sint32 colors = header[Bmp8ColorCountWord];
    if (colors == 0)
        colors = Bmp8PaletteSize;

    char *pColor = pData + Bmp8PaletteOffset;
    Sint32 i = 0;
    Sint32 transparent_color = 0;
    if (colors != 0)
    {
        Sint32 solidBlack = 0x8000;
        Uint16 *cp = colorTab;
        char *pRed = pColor + 2;
        do
        {
            Uint16 r, g, b;
            b = *pColor;
            g = *(pRed - 1);
            r = *pRed;
            if (b > 247 && g == 0 && r > 247)
            {
                transparent_color = i;
                *cp = 0;
            }
            else
            {
                b = b >> 3;
                g = g >> 3;
                r = r >> 3;
                if (b == 0 && g == 0 && r == 0)
                    *cp = solidBlack;
                else
                    *cp = (b << 10) + (g << 5) + r;
            }
            pRed += Bmp8PaletteEntryBytes;
            pColor += Bmp8PaletteEntryBytes;
            i++;
            cp++;
        } while (i < colors);
    }

    r.x = ClutX;
    r.y = ClutY;
    r.w = Bmp8PaletteSize;
    r.h = 1;
    LoadImage(&r, (unsigned long *)colorTab);
    DrawSync(0);

    Sint32 pad = w % 4;
    if (pad > 0)
        pad = 4 - pad;
    w += pad;

    char *data = (char *)Mem_New((w + 3) * h, 1, 1);
    char *in = pData + Bmp8PaletteOffset + colors * Bmp8PaletteEntryBytes;
    char *out = data + (h - 1) * w;
    for (Sint32 row = 0; row < h; row++)
    {
        for (Sint32 c = 0; c < w - pad; c++)
            *out++ = *in++;

        for (Sint32 f = 0; f < pad; f++)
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
 * Replace a texture in VRAM with data from a BMP file
 * Looks up a texture by checksum, loads a BMP file from disc into RAM,
 * and downloads it to the texture's VRAM location. Used for dynamic
 * texture replacement (e.g. custom skater graphics).
 * The palette Y coordinate is computed from the 256-color palette base
 * plus the palette entry's slot index.
 *
 * @param Checksum  Checksum of the loaded texture to replace.
 * @param pFile  Name of the BMP file to load.
 */
void ReplaceTexture(Uint32 Checksum, char *pFile)
{
    Texture *pTexture;
    Sint32 X;
    Sint32 Y;
    Sint32 ClutX;
    Sint32 ClutY;
    char *buf;

    pTexture = Spool_FindTextureEntry(Checksum);
    if (pTexture != 0)
    {
        ClutY = Pal256Y;
        X = pTexture->x;
        Y = pTexture->y;
        ClutY += pTexture->pPalette->slot;
        ClutX = Pal256X;
        buf = (char *)Mem_New(FileIO_Open(pFile), 1, 1);
        FileIO_Load(buf);
        FileIO_Sync();
        DownloadBMP(buf, X, Y, ClutX, ClutY);
        Mem_Delete(buf);
    }
}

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
    // Command bytes used by LIBGPU's setPoly and setTile1 macros.
    enum {
        EndOfChain = 0xffffff,
        PrimitiveMask = 0x7c,
        FlatTriangle = 0x20,
        TexturedTriangle = 0x24,
        GouraudTriangle = 0x30,
        TexturedGouraudTriangle = 0x34,
        FlatQuad = 0x28,
        TexturedQuad = 0x2c,
        GouraudQuad = 0x38,
        TexturedGouraudQuad = 0x3c,
        SinglePixel = 0x68
    };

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
            POLY_F3 *pF3;
            POLY_FT3 *pFT3;
            POLY_G3 *pG3;
            POLY_GT3 *pGT3;
            POLY_F4 *pF4;
            POLY_FT4 *pFT4;
            POLY_G4 *pG4;
            POLY_GT4 *pGT4;

            // Ignore modulation and semi-transparency when decoding the packet.
            switch (pPrim->code & PrimitiveMask)
            {
                case FlatTriangle:
                    pF3 = (POLY_F3 *)pPrim;
                    pF3->x0 = DbScreenWidth - pF3->x0;
                    pF3->x1 = DbScreenWidth - pF3->x1;
                    pF3->x2 = DbScreenWidth - pF3->x2;
                    break;
                case TexturedTriangle:
                    pFT3 = (POLY_FT3 *)pPrim;
                    pFT3->x0 = DbScreenWidth - pFT3->x0;
                    pFT3->x1 = DbScreenWidth - pFT3->x1;
                    pFT3->x2 = DbScreenWidth - pFT3->x2;
                    break;
                case GouraudTriangle:
                    pG3 = (POLY_G3 *)pPrim;
                    pG3->x0 = DbScreenWidth - pG3->x0;
                    pG3->x1 = DbScreenWidth - pG3->x1;
                    pG3->x2 = DbScreenWidth - pG3->x2;
                    break;
                case TexturedGouraudTriangle:
                    pGT3 = (POLY_GT3 *)pPrim;
                    pGT3->x0 = DbScreenWidth - pGT3->x0;
                    pGT3->x1 = DbScreenWidth - pGT3->x1;
                    pGT3->x2 = DbScreenWidth - pGT3->x2;
                    break;
                case FlatQuad:
                    pF4 = (POLY_F4 *)pPrim;
                    pF4->x0 = DbScreenWidth - pF4->x0;
                    pF4->x1 = DbScreenWidth - pF4->x1;
                    pF4->x2 = DbScreenWidth - pF4->x2;
                    pF4->x3 = DbScreenWidth - pF4->x3;
                    break;
                case TexturedQuad:
                    pFT4 = (POLY_FT4 *)pPrim;
                    pFT4->x0 = DbScreenWidth - pFT4->x0;
                    pFT4->x1 = DbScreenWidth - pFT4->x1;
                    pFT4->x2 = DbScreenWidth - pFT4->x2;
                    pFT4->x3 = DbScreenWidth - pFT4->x3;
                    break;
                case GouraudQuad:
                    pG4 = (POLY_G4 *)pPrim;
                    pG4->x0 = DbScreenWidth - pG4->x0;
                    pG4->x1 = DbScreenWidth - pG4->x1;
                    pG4->x2 = DbScreenWidth - pG4->x2;
                    pG4->x3 = DbScreenWidth - pG4->x3;
                    break;
                case TexturedGouraudQuad:
                    pGT4 = (POLY_GT4 *)pPrim;
                    pGT4->x0 = DbScreenWidth - pGT4->x0;
                    pGT4->x1 = DbScreenWidth - pGT4->x1;
                    pGT4->x2 = DbScreenWidth - pGT4->x2;
                    pGT4->x3 = DbScreenWidth - pGT4->x3;
                    break;
                case SinglePixel:
                    // Single-pixel tiles are left in place.
                    break;
            }
            pPrim = (P_TAG *)pPrim->addr;
        }
    }
}

/**
 * Render one camera viewport and its environment, skaters,
 * gameplay objects, effects, and background in ordering-table
 * order.
 *
 * Declared to return int but has no return statement.
 *
 * @param pViewport  Projection and screen bounds for this render pass.
 * @param ViewportNumber  Camera and ordering-table slice used by the viewport.
 */
Sint32 Display_Viewport(SViewport *pViewport, Sint32 ViewportNumber)
{
    Camera_CurrentMikeCamera = ViewportNumber;

    SDoubleBuffer *doubleBuffer =
        pDoubleBuffer;
    Uint32 *viewportOT =
        doubleBuffer->OrderingTable + ViewportNumber * DbViewportEntries;
    doubleBuffer->ViewportOT = viewportOT;
    M3d_RenderSetup(
        &MikeCamera[ViewportNumber], pViewport, viewportOT);

    Mick_MapDoit = Mick_MapMode;
    M3d_Render(EnviroList);
    Mick_MapDoit = 0;
    M3d_Render(EnvironmentalObjectList);

    OldSP = (void *)SetSp(DisplayStackAddress);
    GSkater[0]->TempTransform();
    if (GSkater[1] != 0)
    {
        GSkater[1]->TempTransform();
    }
    SetSp((unsigned long)OldSP);

    Sint32 t1 = M3d_OTPushback;
    CBruce *skater = GSkater[0];
    Sint32 t2 = M3d_OTPushback2;
    M3d_OTPushback = -64;

    if (skater->mPhysicsState != PHYSICS_ON_GROUND &&
        skater->mInBail == 0)
    {
        M3d_OTPushback2 = 128;
    }
    else
    {
        M3d_OTPushback2 = 0;
    }

    M3d_Render(MechList);

    OldSP = (void *)SetSp(DisplayStackAddress);
    GSkater[0]->TempRestore();
    if (GSkater[1] != 0)
    {
        GSkater[1]->TempRestore();
    }
    SetSp((unsigned long)OldSP);

    M3d_OTPushback = t1;
    M3d_OTPushback2 = t2;

    Bit_Display();
    M3d_Render(BaddyList);
    M3d_Render(PowerUpList);
    if (ViewportMode == 0)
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
 * @param c  Packed primitive command and flat color.
 */
void Draw_Rect(Sint32 X0, Sint32 Y0, Sint32 X1, Sint32 Y1, Sint32 X2, Sint32 Y2, Sint32 X3, Sint32 Y3, Sint32 c)
{
    POLY_F4 *pF4 = (POLY_F4 *)pPoly;
    Uint8 *newppoly = (Uint8 *)(pF4 + 1);
    memcpy(&pF4->r0, &c, sizeof(P_CODE));

    pF4->x0 = X0;
    pF4->y0 = Y0;
    pF4->x1 = X1 + 1;
    pF4->y1 = Y1;
    pF4->x3 = X2 + 1;
    pF4->y3 = Y2 + 1;
    pF4->x2 = X3;
    pF4->y2 = Y3 + 1;

    SetPolyF4(pF4);
    addPrim(pDoubleBuffer->OrderingTable,
            pPoly);
    pPoly = (Uint32 *)newppoly;
}

/**
 * Draws a black filled rectangle by calling Draw_Rect with the four corner
 * coordinates computed from (x, y, w, h) and a flag/color of 0x40000000.
 *
 * @param x  Left screen coordinate.
 * @param y  Top screen coordinate.
 * @param w  Width in pixels.
 * @param h  Height in pixels.
 */
void BlackOut(Sint32 x, Sint32 y, Sint32 w, Sint32 h)
{
    Sint32 x2 = x + w;
    Sint32 y2 = y + h;
    Draw_Rect(x, y, x2, y, x2, y2, x, y2, 0x40000000);
}

/**
 * Updates the active camera and viewport layout, draws the game and panel
 * overlays, and records the primitive-buffer usage for the frame.
 */
void Display(void)
{
    // Select-button edge latch.
    static Sint32 Released = 1;

    if (pAutoTestRestartName)
    {
        Mess_SetRGB(255, 0, 0, 0);
        Mess_SetScale(256);
        Mess_SetTextJustify(0);
        Mess_DrawText(
            256, 60, pAutoTestRestartName, 0, 0, 256, false);
    }

    ApocalypseViewport.Zoom = ((CCamera *)CameraList)->GetZoom();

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
                if (GNumberOfPlayers == 2 && GGame != GAME_HORSE)
                {
                    ViewportMode++;
                    if (ViewportMode > 3)
                    {
                        ViewportMode = 0;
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
            if (ViewportMode > 3)
            {
                ViewportMode = 0;
            }
        }
    }

    if (GNumberOfPlayers == 2 && ViewportMode == 0 && GGame != GAME_HORSE)
    {
        ViewportMode = 1;
    }

    switch (ViewportMode)
    {
    case 0:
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
                camDist = 290;
                camPitch = 150;
                camYOffset = -108;
            }
        }
        Display_Viewport(&ApocalypseViewport, 0);
        break;

    case 1:
        if (!GameFrozen)
        {
            camDist = 286;
            camPitch = 118;
            camYOffset = -140;
        }
        BlackOut(254, 0, 4, DbScreenHeight);
        Display_Viewport(&LeftViewport, 0);
        Display_Viewport(&RightViewport, 1);
        break;

    case 2:
        if (!GameFrozen)
        {
            camDist = 450;
            camPitch = 60;
            camYOffset = -120;
        }
        BlackOut(0, 118, DbScreenWidth, 4);
        Display_Viewport(&TopViewport, 0);
        Display_Viewport(&BottomViewport, 1);
        break;

    case 3:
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

    case 4:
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
    Panel_Display();

    if (!GSkater[1])
    {
        if (GSkater[0]->mManual)
        {
            Panel_BalanceUD(GSkater[0]->mManualLean,
                            4000, 30, 200, 120, 255, 0xff00);
        }
    }
    else
    {
        if (GSkater[0]->mManual)
        {
            Panel_BalanceUD(GSkater[0]->mManualLean,
                            4000, 25, 80, 120, 255, 0xff00);
        }
        if (GSkater[1]->mManual)
        {
            Panel_BalanceUD(GSkater[1]->mManualLean,
                            4000, 25, 336, 120, 255, 0xff00);
        }
    }

    OldSP = (void *)SetSp(DisplayStackAddress);
    Front_Display();
    Mess_Display();
    SetSp((unsigned long)OldSP);

    if (GamePaused && Status != STATUS_STARTHORSE)
    {
        Mick_Darken();
    }
    else
    {
        Mick_Darkness = 0;
    }

    Flash_Display();

    PolyBufferBytesUsed =
        ((Uint32)pPoly & DbCachedAddressMask) -
        ((Uint32)pDoubleBuffer->Polys & DbCachedAddressMask);
}

/** Unused frame-loop timer. */
static Uint32 LoopTimer = 0;

Sint32 FPSIndex = 0;

/**
 * Initializes FPS tracking: sets 3 frame counters to 2 and stores
 * current Xblanks - 2 into LastXblanks.
 *
 * Declared to return int but has no return statement.
 */
Sint32 FPS_Init(void)
{
    Sint32 i = 0;
    Sint32 value = 2;
    Sint32 *pFPS = FPS;
    do
    {
        *pFPS = value;
        i++;
        pFPS++;
    } while (i < 3);
    LastXblanks = Xblanks - 2;
}

/**
 * Updates the game time scale from a rolling three-frame average and draws
 * the optional frame-rate diagnostic.
 *
 * Declared to return int but has no return statement.
 */
Sint32 FPS_Display(void)
{
    if (!GamePaused)
    {
        FPS[FPSIndex] = Xblanks - LastXblanks;
        FPSIndex++;
        if (FPSIndex == 3)
        {
            FPSIndex = 0;
        }
    }

    LastXblanks = Xblanks;

    Sint32 Total = 0;
    Sint32 i = 0;
    Sint32 *fps = FPS;
    do
    {
        Total += *fps++;
        i++;
    } while (i < 3);

    Sint32 averageFPS = 60 * 3 / Total;
    if (Total > 5 * 3)
    {
        Total = 5 * 3;
    }

    if (!GamePaused)
    {
        TimeScale = 256 * Total / (2 * 3);
        if (Cheat_SlowMo)
        {
            TimeScale /= 4;
        }

        TimeScaleSquared = (TimeScale * TimeScale) >> 8;
        XFramesShifted += TimeScale * 2;
        XFrames = XFramesShifted >> 8;
    }

    if (Cheat_FPS)
    {
        static Sint32 FPS_Pulse;
        FPS_Pulse += 10;
        FPS_Pulse &= 127;

        static char tmp1[100];
        sprintf(tmp1, " %d FPS", averageFPS);
        if (!GameFrozen)
        {
            if (averageFPS >= 25)
            {
                Font_String(450, 210, tmp1, 50, 100, 50, 1);
            }
            else if (averageFPS >= 22)
            {
                Font_String(450, 210, tmp1, 100, 100, 50, 1);
            }
            else
            {
                Font_String(
                    450, 210, tmp1, 50 + FPS_Pulse, 50, 50, 1);
            }
            Font_Display();
        }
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
 * @return Nonzero once the XA track has started seeking.
 */
Sint32 PlayAway_Init(void)
{
    char tex[2][16];

    GClear1 = 0;
    GClear2 = 0;

    strcpy(tex[0], Stats[SelectedSkater].Boards[GCareer.LastDeck[0]].BoardTexture);
    strcpy(tex[1], Stats[SelectedSkater2].Boards[GCareer.LastDeck[1]].BoardTexture);

    for (Sint32 i = 0; i < 2; i++)
        tex[i][1] = '_';

    GState = 0;
    ApocalypseViewport.TanHalf = 3413;
    LeftViewport.TanHalf = 2275;
    RightViewport.TanHalf = 2275;
    TopViewport.TanHalf = 3413;
    BottomViewport.TanHalf = 3413;
    TopLeftViewport.TanHalf = 2275;
    BottomRightViewport.TanHalf = 2275;
    TopLeftBigViewport.TanHalf = 2275;
    BottomRightBigViewport.TanHalf = 2275;
    XFramesShifted = 0;
    XFrames = 0;
    Vblanks = 0;
    Xblanks = 0;
    LastXblanks = Xblanks;
    TTime = 0;
    EveryOther = 0;

    ResetMainDemoTimer();
    InShell = 0;
    Pad_ClearAll();
    EndCode = ENDCODE_NONE;
    Utils_InitialRand(0x12a6cc58);
    M3dColij_FlushCache();
    EnsureGTricksLoaded();
    return Redbook_XAPlayRandom();
}

/**
 * Set up a skater's model and animation order.
 *
 * When Create_UseSkater accepts the skater's type, the skater is built by
 * Create_BuildSkater.  Otherwise the item is initialized from `filename`, and
 * the default "sk2anim" animation hierarchy is ordered against the model
 * hierarchy from `filename`.
 *
 * @param pBruce    Skater to set up.
 * @param filename  Skater model name.
 */
void SetSkater(CBruce *pBruce, char *filename)
{
    if (Create_UseSkater(
            pBruce->mSkaterType) != 0)
    {
        Create_BuildSkater(pBruce);
        return;
    }
    pBruce->InitItem(filename);
    char *PSH_AnimHierarchy[32];
    Sint32 mAnimPartCount = 0;
    char *PSH_ModelHierarchy[32];
    Sint32 mModelPartCount = 0;
    char *pData1 = Spool_LoadPSH(
        "sk2anim", PSH_AnimHierarchy, &mAnimPartCount, 32);
    char *pData2 = Spool_LoadPSH(
        filename, PSH_ModelHierarchy, &mModelPartCount, 32);
    pBruce->CalculateAnimOrder(
        PSH_AnimHierarchy, mAnimPartCount,
        PSH_ModelHierarchy, mModelPartCount);
    Mem_Delete(pData1);
    Mem_Delete(pData2);
}

/**
 * Resets the trick tips, then creates the on-screen skaters and a
 * normal-mode camera following each.
 * Two skaters are made in two-player games other than HORSE, one otherwise;
 * the second takes SelectedSkater2 and the rest SelectedSkater.  Each loads
 * its model (the two-player model name when two are on screen), starts in
 * the flipped stance when its stance ability is zero, and takes its board
 * and skater stats.  The two skaters are linked to each other in two-player
 * games, and a career competition level that is not restarting or replaying
 * a video starts the camera's competition intro.
 */
void CreateSkatersAndCameras(void)
{
    TrickTips_Init();
    Sint32 NumberOfOnscreenSkaters = 1;
    CBruce **skaters = GSkater;
    skaters[0] = 0;
    skaters[1] = 0;
    if (GNumberOfPlayers == 2 && GGame != GAME_HORSE)
        NumberOfOnscreenSkaters = 2;
    Sint32 i = 0;
    if (NumberOfOnscreenSkaters != 0)
    {
        Sint32 oneP = NumberOfOnscreenSkaters < 2;
        SStats *stats = Stats;
        char *multiplayerStats = (char *)&stats[0].PSXName2;
        BoardStats *bs = GBoardStats;
        ECameraMode cameraActive = CAMERAMODE_NORMAL;
        do
        {
            CBruce *pBruce = new CBruce;
            Sint32 selectedSkater = SelectedSkater;
            GSkater[i] = pBruce;
            pBruce->mIndex = i;
            pBruce->mSkaterType = selectedSkater;
            if (i > 0 && (GGame != GAME_HORSE || GHorsePlayer != 0))
                pBruce->mSkaterType = SelectedSkater2;
            CCamera *pCam = new CCamera(pBruce, 0);
            pCam->SetMode(cameraActive);
            pBruce->mpCamera = pCam;
            char *skaterFilename;
            if (!oneP)
                skaterFilename = *(char **)(
                    multiplayerStats + pBruce->mSkaterType * sizeof(SStats));
            else
                skaterFilename = stats[pBruce->mSkaterType].PSXName;
            SetSkater(pBruce, skaterFilename);
            if (stats[pBruce->mSkaterType].Ability[SkaterStanceSlot] == 0)
                pBruce->mExtraFlags |= CSuper::Mirrored;
            pBruce->mpBoardStats = bs;
            pBruce->GetStats(i);
            i++;
            bs++;
        } while (i < NumberOfOnscreenSkaters);
    }
    if (GNumberOfPlayers == 2)
    {
        GSkater[1]->mpOtherPlayer = GSkater[0];
        GSkater[0]->mpOtherPlayer = GSkater[1];
    }
    if (Levels[GLevel].isCompetition != 0 && GGame == 1 && GVideoRestart.NumSkaters == 0)
    {
        if (GVideoReplay == 0)
            GSkater[0]->mpCamera->StartCompetitionIntro();
    }
}

/**
 * Brings a level up to its first logic frame.  Restarts the attract timer and
 * the crowd, then either reloads a replay (memory card while a demo is queued,
 * otherwise the next CD demo) or arms a fresh recording.  In a career level
 * that is not a competition, the SKATE letters and the secret tape are removed
 * when the career (or the replay being played) has already collected them.
 * The camera is then settled by running ten AI passes with the skater launched
 * along its facing vector.  A card failure paints the "load failed" prompt,
 * waits for X or Start, and leaves ENDCODE_LOADVIDEOFAILED so the main loop
 * quits back to the front end.
 */
void Game_Init(void)
{
    Sint32 XStart;

    PlayAway_Init();
    XStart = Xblanks;
    Pause(1);
    FPS_Init();
    Crowd_Init();
    Crowd_Start();
    EndCode = ENDCODE_NONE;
    ResetMainDemoTimer();

    if (GVideoRestart.NumSkaters > 0)
    {
        if (DemoTimer != 0)
        {
            Sint32 LoadError;

            Front_SetLoadAction(LOAD_VIDEO);
            VblankUpdateBar = 1;
            if (GVideoRestart.NumSkaters == 1)
            {
                LoadError =
                    Card_Load(THPS_VIDEO_FILE, GVInfo1.pBlockStart, 0);
            }
            else
            {
                LoadError = Card_Load(
                    THPS_VIDEO_FILE, GVInfo1.pBlockStart, GVInfo2.pBlockStart);
            }
            VblankUpdateBar = 0;
            if (LoadError != 0)
            {
                Mess_SetCurrentFont("ingame1.fnt");
                HiRes_ClearOTag();
                ResetOT();
                SetClippingBox(0, 0, DbScreenWidth, DbScreenHeight);
                DrawColoredBox(0, 0, DbScreenWidth, DbScreenHeight, 0, 0, 0);
                Mess_SetTextJustify(0);
                Mess_SetScale(255);
                Mess_SetRGB(150, 100, 25, 0);
                Mess_DrawText(
                    256, 110, GameText.pLoadFailed, 1, 0, 256, 0);
                Mess_DrawText(
                    256, 130, GameText.pPressXToContinue, 1, 0, 256, 0);
                HiRes_DrawOTag();
                Pad_ClearTriggers(&Pad[0]);
                Pad_ClearTriggers(&Pad[1]);
                while (Pad[0].X.Triggered == 0 &&
                       Pad[1].X.Triggered == 0 &&
                       Pad[0].Start.Triggered == 0 &&
                       Pad[1].Start.Triggered == 0)
                {
                    Pad_Update();
                }
                EndCode = ENDCODE_LOADVIDEOFAILED;
                return;
            }
            {
                Sint32 i;
                SVideoHead *VH1 = Card_VideoHeader(GVInfo1.pBlockStart);
                SHighlight *pDst;
                SHighlight *pSrc;

                i = 0;
                pDst = GVInfo1.Highlights;
                pSrc = VH1->Highlights;
                GVInfo1.NumFrames = VH1->NumFrames;
                do
                {
                    *pDst = *pSrc;
                    pDst++;
                    pSrc++;
                    i++;
                } while (i < 5);
            }
            if (GVideoRestart.NumSkaters == 2)
            {
                Sint32 i;
                SVideoHead *VH2 = Card_VideoHeader(GVInfo2.pBlockStart);
                SHighlight *pDst;
                SHighlight *pSrc;

                i = 0;
                pDst = GVInfo2.Highlights;
                pSrc = VH2->Highlights;
                GVInfo2.NumFrames = VH2->NumFrames;
                do
                {
                    *pDst = *pSrc;
                    pDst++;
                    pSrc++;
                    i++;
                } while (i < 5);
            }
            GVideoReplay = -1;
            GVideoRestart.NumSkaters =
                -GVideoRestart.NumSkaters;
        }
    }

    if (DemoTimer == 0)
    {
        Sint32 LoadError;
        SVideoHead *VH;

        VblankUpdateBar = 1;
        LoadError = Card_LoadReplayFromCD(
            GVInfo1.pBlockStart, GVInfo2.pBlockStart, DemoName);
        DemoName[4]++;
        if (DemoName[4] > 'J')
        {
            DemoName[4] = 'A';
        }
        VblankUpdateBar = 0;
        if (LoadError != 0)
        {
            EndCode = ENDCODE_LOADVIDEOFAILED;
            return;
        }
        VH = Card_VideoHeader(GVInfo1.pBlockStart);
        GVideoRestart.NumSkaters = VH->NumSkaters;
        GVideoRestart.Skater = VH->Skater;
        GVideoRestart.Skater2 = VH->Skater2;
        GVideoRestart.Level = VH->Level;
        GVideoRestart.GGame = VH->GGame;
        {
            Sint32 i;
            SHighlight *pDst;
            SHighlight *pSrc;

            i = 0;
            pDst = GVInfo1.Highlights;
            pSrc = VH->Highlights;
            GVInfo1.NumFrames = VH->NumFrames;
            do
            {
                *pDst = *pSrc;
                pDst++;
                pSrc++;
                i++;
            } while (i < 5);
        }
        if (GVideoRestart.NumSkaters == 2)
        {
            Sint32 i;
            SVideoHead *VH2 = Card_VideoHeader(GVInfo2.pBlockStart);
            SHighlight *pDst;
            SHighlight *pSrc;

            i = 0;
            pDst = GVInfo2.Highlights;
            pSrc = VH2->Highlights;
            GVInfo2.NumFrames = VH2->NumFrames;
            do
            {
                *pDst = *pSrc;
                pDst++;
                pSrc++;
                i++;
            } while (i < 5);
        }
        GVideoReplay = -1;
        GVideoRestart.NumSkaters = -GVideoRestart.NumSkaters;
    }

    if (GVideoReplay == 0)
    {
        if (GGame == 1)
        {
            GVideoFlags = 0;
            if (Career_Got(3) != 0)
            {
                GVideoFlags |= 1;
            }
            if (Career_Got(2) != 0)
            {
                GVideoFlags |= 2;
            }
        }
        else
        {
            GVideoFlags = 3;
        }
    }
    else
    {
        GVideoFlags =
            Card_VideoHeader(GVInfo1.pBlockStart)->VideoFlags;
    }

    if (GGame == 1 && Levels[GLevel].isCompetition == 0)
    {
        if ((GVideoFlags & 2) != 0)
        {
            GPowS->mLifetime = 1;
            GPowK->mLifetime = 1;
            GPowA->mLifetime = 1;
            GPowT->mLifetime = 1;
            GPowE->mLifetime = 1;
        }
        if ((GVideoFlags & 1) != 0)
        {
            GPowTape->mLifetime = 1;
        }
    }

    if (GVideoReplay != 0)
    {
        CBruce *pSkater = (CBruce *)MechList;
        CBruce *pSkater2 = (CBruce *)pSkater->mNextItem;

        if (GVideoReplay > 0)
        {
            GVInfo1.ReplayHighlight = GVideoReplay;
            GVInfo2.ReplayHighlight = GVideoReplay;
            Video_Start(pSkater, VIDEO_PLAYBACK,
                        GVInfo1.Highlights[GVideoReplay - 1].FromFrame,
                        GVInfo1.Highlights[GVideoReplay - 1].ToFrame);
            if (pSkater2 != 0)
            {
                Video_Start(pSkater2, VIDEO_PLAYBACK,
                            GVInfo1.Highlights[GVideoReplay - 1].FromFrame,
                            GVInfo1.Highlights[GVideoReplay - 1].ToFrame);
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
        GState = 0;
        Flash_Reset();
        {
            CBruce *pMech = (CBruce *)MechList;

            pMech->mPlayTime = Xblanks + CBruce::ReplayDurationTicks;
            if (pMech->mNextItem != 0)
            {
                ((CBruce *)pMech->mNextItem)->mPlayTime =
                    Xblanks + CBruce::ReplayDurationTicks;
            }
        }
    }
    else
    {
        CBruce *pSkater;
        CBruce *pSkater2;

        Video_Cleanup();
        pSkater = (CBruce *)MechList;
        pSkater2 = (CBruce *)pSkater->mNextItem;
        if (GVInfo1.VideoMode == 0 &&
            ((CCamera *)CameraList)->InCompetitionIntro() == 0)
        {
            Video_Start(pSkater, VIDEO_RECORD, 1, VideoNoEndFrame);
            if (pSkater2 != 0)
            {
                Video_Start(pSkater2, VIDEO_RECORD, 1, VideoNoEndFrame);
            }
            Card_VideoHeader(GVInfo1.pBlockStart)->VideoFlags =
                GVideoFlags;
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
    {
        Sint32 i;

        for (i = 0; i < 10; i++)
        {
            Ob_AI(&CameraList);
        }
    }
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
    if (GClear1 != 0)
        Pad_ClearAllOne(0);
    if (GClear2 != 0)
        Pad_ClearAllOne(1);
}

/**
 * Finishes a run once the game is over and every skater has come to rest
 * (rolling on the ground outside a manual, or stopped).  While GState is 1
 * the GSpin countdown runs only on frames when the skaters are at rest.
 * When it expires with a landed trick score still pending outside HORSE, the
 * camera spin stops and the check repeats next frame; otherwise the rolling
 * sounds and the second skater's grind sound are stopped (for the first
 * skater a live grind handle stops his wallride voice and is cleared),
 * GState returns to 0, and the end-heat menu (career competitions) or
 * end-level menu is switched on.
 */
void CheckEndGame(void)
{
    CBruce *p0 = GSkater[0];
    if (((p0->mPhysicsState == PHYSICS_ON_GROUND && p0->mManual == 0) ||
         p0->mPhysicsState == PHYSICS_STOPPED)
        && (GSkater[1] == 0
            || (GSkater[1]->mPhysicsState == PHYSICS_ON_GROUND && GSkater[1]->mManual == 0)
            || GSkater[1]->mPhysicsState == PHYSICS_STOPPED)
        && GState == 1 && --GSpin < 1)
    {
        if (GGame != GAME_HORSE && GSkater[0]->mPanelData.mLandedTotal != 0)
        {
            GSpinSpeed = 0;
            GSpin = GState;
            return;
        }

        CBruce *b0 = GSkater[0];
        if (b0->mSFXGrind != 0)
        {
            SFX_Stop(b0->mSFXWallride);
            GSkater[0]->mSFXGrind = 0;
            if (GSkater[0]->mSFXGrind != 0)
            {
                SFX_Stop(
                    GSkater[0]->mSFXGrind);
                GSkater[0]->mSFXGrind = 0;
            }
        }
        if (GSkater[0]->mSFXGround != 0)
        {
            SFX_Stop(
                GSkater[0]->mSFXGround);
            GSkater[0]->mSFXGround = 0;
        }
        if (GSkater[1] != 0)
        {
            if (GSkater[1]->mSFXGrind != 0)
            {
                SFX_Stop(
                    GSkater[1]->mSFXGrind);
                GSkater[1]->mSFXGrind = 0;
            }
            if (GSkater[1] != 0 &&
                GSkater[1]->mSFXGround != 0)
            {
                SFX_Stop(
                    GSkater[1]->mSFXGround);
                GSkater[1]->mSFXGround = 0;
            }
        }
        GState = 0;
        if (Levels[GLevel].isCompetition != 0 && GGame == 1)
            Front_SwitchOnEndHeat();
        else
            Front_SwitchOnEndLevelMenu();
    }
}

/**
 * Brings the skaters to a halt after the game is over.  While GState is 1
 * and the game is not paused, each player whose skater is rolling on the
 * ground outside a manual has all controller input cleared except Circle,
 * and Down is held so the skater brakes.  Player two is handled only in
 * two-player games.
 */
void CheckSkatersStop(void)
{
    Sint32 state = GState;
    if (state != 1)
        return;
    if (GamePaused != 0)
        return;

    CBruce *player0 = GSkater[0];
    if (player0->mPhysicsState == PHYSICS_ON_GROUND)
    {
        if (player0->mManual == 0)
        {
            Sint32 t = Pad[0].Circle.Pressed;
            Pad_ClearAllOne(0);
            Pad[0].Down.Pressed = state;
            Pad[0].Circle.Pressed = t;
        }
    }

    if (GNumberOfPlayers != 2)
        return;

    CBruce *player1 = GSkater[1];
    if (player1->mPhysicsState != PHYSICS_ON_GROUND)
        return;
    if (player1->mManual != 0)
        return;

    Sint32 t = Pad[1].Circle.Pressed;
    Pad_ClearAllOne(1);
    Pad[1].Down.Pressed = 1;
    Pad[1].Circle.Pressed = t;
}

/**
 * Runs one frame of game logic.  Handles the end-of-game checks, crowd and
 * replay stepping, and clears player two's input (except Select) in
 * one-player games or when HORSE requests it, unless the screenshot cheat is
 * on.  Then, unless the game is paused or frozen, runs the skaters, bits,
 * rails, power-ups, trick objects, environment, background and baddies, and
 * turns the cameras
 * while the game-over spin is running (a paused or frozen game over runs
 * only the cameras).  The panel, front end, trick tips, messages, spooling
 * and file I/O update every frame, HORSE shows its letters or start menu at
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

    if ((GNumberOfPlayers == 1 || (GGame == GAME_HORSE && GHorseClearInput2 != 0)) &&
        Cheat_ScreenShots == 0)
    {
        /* Preserve player 2's Select across the input clear. */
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
            Rail_Update();
            Ob_AI(&PowerUpList);
            TrickOb_Update();
            Ob_QuickAI(&EnvironmentalObjectList);
            Ob_QuickAI(&BackgroundList);
            Ob_MaybeUnSuspendOrCull();
            Ob_AI(&BaddyList);
            Bit_RemoveDeadBits();

            /* Turn the cameras for the game-over spin once the skaters are at rest. */
            if (GGame != GAME_HORSE && GState == 1 && GSpin < 40)
            {
                if ((GSkater[0]->mPhysicsState == PHYSICS_ON_GROUND &&
                     GSkater[0]->mManual == 0) ||
                    GSkater[0]->mPhysicsState == PHYSICS_STOPPED)
                {
                    if (GSkater[1] == 0 ||
                        (GSkater[1]->mPhysicsState == PHYSICS_ON_GROUND &&
                         GSkater[1]->mManual == 0) ||
                        GSkater[1]->mPhysicsState == PHYSICS_STOPPED)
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
        if (GState == 1)
            Ob_AI(&CameraList);
    }

    Shatter_MaybeMakeGlassShatterSound();
    Panel_Update();

    /* While the second HORSE player has the turn, swap the pad records around
     * the front-end update so Pad[0] holds that player's controller. */
    if (GGame == GAME_HORSE && GHorsePlayer == 1)
    {
        TempPad = Pad[0];
        Pad[0] = Pad[1];
        Pad[1] = TempPad;
    }
    Pad_Restore();
    Front_Update();
    Pad_Remap();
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
            Front_PrintHorseLetters();
        }
        else if (GHorseDoneStart == 0)
        {
            GHorseDoneStart = 1;
            Front_SwitchOnStartLevelMenu();
        }
    }

    if (MechList->IsDead() != 0)
        EndCode = ENDCODE_BRUCEDIED;
}

/**
 * Draws one game frame: updates the frame rate and time scale, renders the
 * viewports and overlays, puts a black box behind the frame-rate counter
 * when that cheat is on, and flashes the demo caption during the attract
 * demo.  The in-level movie stream is serviced, decoding new data only when
 * the level has a movie, a video-textured model was drawn this frame, and
 * the game is one-player or HORSE; then the XA music is serviced.
 */
void Game_Display(void)
{
    FPS_Display();
    Display();
    if (GameFrozen == 0 && Cheat_FPS != 0)
    {
        Panel_DrawFlatShadedPoly(448, 208, 54, 18, 0, 0, 0, 0);
    }
    if (DemoTimer == 0)
    {
        Front_PrintDemo();
    }
    if (Levels[GLevel].FMV && (GNumberOfPlayers == 1 || GGame == GAME_HORSE))
    {
        GameFMV_SyncFMV(GModelVideoDisplayed);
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
 * Print a signed byte count in decimal thousands and its percentage of PS1 RAM.
 * A negative unaccounted balance also reduces the running total.
 */
void PrintMemoryUsage(const char *name, Sint32 bytes)
{
    const Sint32 ramBytes = 2 * 1024 * 1024;
    printf("%5d,%03d - %s (%d%%)\n", bytes / 1000, bytes % 1000, name,
           bytes * 100 / ramBytes);
    MemTotal += bytes;
}

/**
 * Report memory in use after the level has loaded.
 *
 * The May demo calls this from PlayAway on the fifth iteration with Circle
 * held. The March demo links out the report but retains its labels. The
 * May build measures code up to a marker before the SDK routines. March
 * lacks that marker, so this reconstruction takes the range as inputs.
 *
 * @param codeStart Load address of the executable.
 * @param codeEnd First address after the game code.
 */
void DumpMemoryUsage(Sint32 codeStart, Sint32 codeEnd)
{
    printf("\nMEMORY USAGE  (1K = 1000 bytes\n\n");
    PrintMemoryUsage("System Area", 32 * 1024);
    PrintMemoryUsage("Code", codeEnd - codeStart);
    PrintMemoryUsage("Tables and Variables", TopOfCode - codeEnd);

    // Begin a separate tally for the big heap.
    MemTotal = 0;
    PrintMemoryUsage("2 Poly Buffers ", 2 * POLYBUFFERSIZE);
    // Db_Init requests two extra bytes after each table of 32-bit entries.
    const Sint32 tableBytes = Db_OTSize() * sizeof(Uint32) + 2;
    PrintMemoryUsage("2 OTs", 2 * tableBytes);
    PrintMemoryUsage("Tricks.bin", Mem_GetBlockSize(GTricks));

    const Sint32 regionCount = sizeof(PSXRegion) / sizeof(PSXRegion[0]);
    for (Sint32 i = 0; i < regionCount; ++i)
    {
        if (PSXRegion[i].pPSX)
            PrintMemoryUsage(PSXRegion[i].Filename, PSXRegion[i].Size);
    }

    PrintMemoryUsage(".TRG file", TrigFileSize);
    PrintMemoryUsage("CClass usage", TotalCClassUsage);
    PrintMemoryUsage("Command Point usage", TotalCommandPointMemory);
    PrintMemoryUsage("Palletes", TotalPaletteUsage);
    PrintMemoryUsage("Pack Regions", TotalPackUsage);
    PrintMemoryUsage("Texture Info", TotalTextureUsage);
    PrintMemoryUsage("VAB Headers", TotalVabUsage);
    PrintMemoryUsage("Bits effects (glows, fringes)", TotalBitUsage);

    PrintMemoryUsage("Skater 1 Decompress Buffer",
                     Mem_GetBlockSize(GSkater[0]->mpDecompressedFrame));
    PrintMemoryUsage("Skater 1 Video Replay buffer",
                     Mem_GetBlockSize(GVInfo1.pBlockStart));
    if (GSkater[1])
    {
        PrintMemoryUsage("Skater 2 Decompress Buffer",
                         Mem_GetBlockSize(GSkater[1]->mpDecompressedFrame));
        PrintMemoryUsage("Skater 2 Video Replay buffer",
                         Mem_GetBlockSize(GVInfo2.pBlockStart));
    }

    PrintMemoryUsage("Other Heap Usage", Used[BigHeap] - MemTotal);
    printf("---------\n");
    PrintMemoryUsage("Free Memory",
                     HeapDefs[BigHeap][HeapEnd] - HeapDefs[BigHeap][HeapStart] - Used[BigHeap]);
    printf("---------\n");

    // May also calls a zero-returning memory stub here and ignores its result.
}

/**
 * Plays a level: initializes the game, then runs the system logic, game logic
 * and display each frame until EndCode is set, and finally unloads the trick
 * table, re-enables both pad ports, finishes spooling, resets the display
 * buffers and stops the crowd.
 */
void PlayAway(void)
{
    Game_Init();
    MemDumpLoop = 0;
    GStartTime = Vblanks;
    while (EndCode == ENDCODE_NONE)
    {
        System_Logic();
        Game_Logic();
        if (EndCode != ENDCODE_NONE)
            break;

        Db_WaitRender();
        Game_Display();
        MainLoop_End();
    }

    UnloadGTricks();
    PadEnableCom(3);
    Spool_Sync();
    M3d_OTPushback = 1;
    Db_WaitRender();
    DrawSync(0);
    Db_Init();
    Crowd_Stop();
}

/** Set when the build runs from the demo disk; unused. */
Sint32 DemoDiskMode = 0;

#include "FRONTSPLASH.h"

/**
 * Initializes the game systems, plays the startup movies, and enters the
 * front end before displaying the high-resolution title screen.
 *
 * @return 0 after the title-screen flow finishes
 */
Sint32 main(void)
{
    printf("xxx main\n");
    printf("9,");
    Options_Init();
    printf("10,");
    Career_Init();
    printf("11,");
    Init_AtStart();
    printf("12,");
    Init_Restart(PACK512x240, 16);
    printf("13\n");
    Db_Init();

    Pad_Update();
    if (!Pad[0].Start.Pressed &&
        (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-MovieActivisionLogo);
    }

    Pad_Update();
    if (!Pad[0].Start.Pressed &&
        (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-MovieLogo);
    }

    Pad_Update();
    if (!Pad[0].Start.Pressed &&
        (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-MovieIntro);
    }

    FRONT_SHOW_SPLASH("s2bgd0.bmp", 120);

    FrontEnd2_Main();

    Options_Init();
    Career_Init();
    Init_AtStart();
    Init_Restart(PACK512x240, 16);
    Db_Init();

    Pad_Update();
    if (!Pad[0].Start.Pressed &&
        (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-MovieActivisionLogo);
    }

    Pad_Update();
    if (!Pad[0].Start.Pressed &&
        (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-MovieLogo);
    }

    Pad_Update();
    if (!Pad[0].Start.Pressed &&
        (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-MovieIntro);
    }

    Init_Restart(PACK512x240, 16);
    Db_Init();
    GNumberOfPlayers = 1;
    Init_Restart(PACK640x480, 16);
    HiRes_Init(true);
    HiRes_TitleScreen();

    return 0;
}

/**
 * Starts gameplay from the front end.  Holding R1 selects the two-player
 * Graffiti mode.  The display and game systems are reinitialized with the
 * startup save state preserved, the loading screen runs and the game is
 * loaded. Backing out of the load returns to the front end instead. The
 * level is then played until it ends, being rebuilt and replayed whenever
 * it ends with ENDCODE_TWEAKJUMP.  Any other end code shows the
 * s2market.bmp screen for up to 480 frames or until Start or X is pressed.
 *
 * @return 0
 */
Sint32 LaunchGame(void)
{
    Sint32 Result = 0;

    if (Pad[0].RightOne.Pressed)
    {
        GGame = GAME_GRAFFITI;
        GNumberOfPlayers = 2;
    }

    Pack_Init();
    Init_Restart(PACK512x240, 16);

    SSaveGame tmp = StartupGameState;
    Init_ForGame();
    StartupGameState = tmp;
    Front_SetPreferences(StartupGameState.Preferences);

    // The demo always takes the normal load path.
    if (Result == 0)
    {
        LoadingScreen_Main();
        if (GAutoTest)
        {
            DumpAutoTest();
        }
        Front_LoadGame(&StartupGameState);
    }

    if (BackOut)
    {
        if (DemoTimer)
        {
            StartScreen = 1;
        }
        else
        {
            StartScreen = 4;
        }
        BackOut = 0;
        return 0;
    }

    if (GGame == GAME_HORSE)
    {
        Horse_Reset();
    }

play_game:
    Pad[0].X.Pressed = 1;
    Pad[0].X.Triggered = 0;
    Pad[1].X.Pressed = 1;
    Pad[1].X.Triggered = 0;

    CloseCam = 0;
    ViewportMode = 0;
    if (GNumberOfPlayers == 2 && GGame != GAME_HORSE)
    {
        ViewportMode = 1;
    }

    PlayAway();
    GClear1 = 0;
    GClear2 = 0;
    GHorseDoneStart = 0;

    switch (EndCode)
    {
    case ENDCODE_TWEAKJUMP:
        printf("ENDCODE_TWEAKJUMP\n");
        Init_Cleanup(GenerateLevel ? CleanupGeneratedRetry : CleanupRetry);
        Trig_ParseTRGFile();
        Rail_CreateRails();
        CreateSkatersAndCameras();
        Trig_ExecuteRestart();
        goto play_game;

    default:
        printf("not .... ENDCODE_TWEAKJUMP\n");
        Panel_Uninit();
        Init_Restart(PACK512x240, 16);
        Db_Init();
        GNumberOfPlayers = 1;
        FRONT_SHOW_SPLASH("s2market.bmp", 480);
    }

    return 0;
}
