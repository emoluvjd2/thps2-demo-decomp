// MAIN.cpp -- Game setup and main loop: skater and camera creation, per-frame
// logic and display, viewport and rectangle drawing, texture replacement, FPS display
// Object: MAIN.CPP, text 0x80033160-0x80036848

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
#include "COMPCHECK_H.h"
#include "CITEM.h"
#include "SHELL.h"
#include "SHELLUTILS.h"
#include "CARD.h"
#include "CAREER.h"
#include "FLASH.h"
#include "GAMEFMV.h"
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
#include "CHEATPANELON.h"
#include "FRONTCHEATS.h"
#include "PAD.h"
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

// Forward declarations for large/opaque types
struct CBody;
struct CSuper;
struct EditorOutModel;
struct EditorInModel;
struct LevelGenerator;
struct CBruce;
struct CBaddy;
struct SModel;
struct SHook;

// Additional shared forward declarations
struct CBit;
struct CGlow;
struct CSpecialDisplay;
struct CFlatBit;
struct Font;
struct TextEffect;
struct FontManager;
struct RailPoint;
struct SCardHead;
struct SCamera;
struct STexWibVertInfo;
struct SViewport;
struct SColCache;
struct SLineInfo;
struct STexWibItemInfo;
struct SBlockHeader;
struct ControllerData;
struct SVideoInfo;
struct SDoubleBuffer;
struct Item;

/**
 * Game-mode selection, auto-test settings, cheat flags, water levels and
 * frame state.
 */
    int Cheat_FlipScreen = 0;
    short *GTricks = 0;
    char Code_String[9] = "12345678";
    int GGame = 1;
    int GNumberOfPlayers = 1;
    int GAutoTest = 0;
    int GAutoPlayer1 = 0;
    int GAutoPlayer2 = 0;
    int GAutoLevel = 0;
    int GAutoGame = 0;
    int GAutoPlayer1a = 0;
    int GAutoPlayer2a = 0;
    int GAutoLevela = 0;
    int GAutoGamea = 0;
    int GHorseWordChosen = 0;
    int Mick_MapMode = 0;
    int Mick_MapDoit = 0;
    int SelectedSkater2 = 0;

/** Optional auto-test restart label displayed over the current frame. */
static char *pAutoTestRestartName = 0;

    EEndCode EndCode = ENDCODE_NONE;
    int TTime = 0;
    int EveryOther = 0;
    int Restart = 0;
    int CurrentWaterLevel = 0x7fffffff;
    int CurrentWaterLevel2 = 0x7fffffff;
    int CurrentDualShockLevel = 2;
    int GameFrozen = 0;
    int Cheat_PanelOn = 1;
    int Cheat_L2KillsBaddies = 0;
    int Cheat_LevelSelect = 0;
    int Cheat_AutoTest = 0;
    int Cheat_RestartSkip = 0;
    int Cheat_GameInfo = 0;
    int Cheat_FPS = 0;
    int Cheat_Blood = 1;
    int Cheat_SlowMo = 0;
    int Cheat_BigHead = 0;
    int Cheat_ScreenShots = 0;
    int Cheat_Fire = 0;
    int PolyBufferBytesUsed = 0;
    int MusicStopped = 0;
    VECTOR Zero = {0, 0, 0, 0};
    #include "TOTALCCLASSUSAGE.h"
    int TotalCClassUsage = 0;
    int Mick_Darkness = 0;
    int ViewportMode = 0;
    int PatchX = 16;
    int PatchY = 150;

/** Select-button edge latch used by Display. */
static int Released = 1;

/** Frame-loop timer; unused. */
static unsigned int LoopTimer = 0;

int FPSIndex = 0;

/**
 * Globals without initializers, in the order MAIN.h declares them: the words
 * at the end of the unit's small data, after its functions' literals.
 */
    void *OldSP;
    int CurrentGameLevel;
    int CurrentWaterDamage;
    int CurrentDifficultyLevel;
    int XFrames;
    int TimeScale;
    int TimeScaleSquared;
    unsigned char *PolyBufferEnd;
    int GState;
    int GSpin;
    int GSpinSpeed;
    int GStartTime;
    int GSkaterRegion[2];
    int GHorsePlayer;
    int GHorseMode;
    int GHorseScore;
    int GHorseDoneStart;
    int GHorseRestart;
    /** Per-player counts of letters accumulated in the current HORSE round. */
    int GHorseLetters[2];
    int GHorseCursorPos;
    int GHorseWaitTime;
    int GHorseClearInput2;
    char GVideoFlags;
    short *GTricksKeys;
    short *GGrindTricksList;
    short *GBailsList;
    CBruce *GSkater[2];

    CPowerUp *GPowS;
    CPowerUp *GPowK;
    CPowerUp *GPowA;
    CPowerUp *GPowT;
    CPowerUp *GPowE;
    CPowerUp *GPowTape;
    int GClear1;
    int GClear2;
    int GRenderedInvisible;
    int GRenderedCulled;
    int GRenderedFast;
    int GRenderedNonRotated;
    int GRenderedRotated;
    int NumPolyF3;
    int NumPolyFT3;
    int NumPolyG3;
    int NumPolyGT3;
    int NumPolyF4;
    int NumPolyFT4;
    int NumPolyG4;
    int NumPolyGT4;
    int NumSetTile;
    int NumTile1;
    int NumOther;
    int CloseCam;
    int PrimitiveCount;
    int XFramesShifted;
    int FPS[3];
    int LastXblanks;
    int Profile_Bop;
    Sprite *pScoreSprite;
    Sprite *pSpecialSprite;
    Sprite *pBarSprite;
    Sprite *pPausedSprite;
    int MemDumpLoop;
    int DemoSize;

// Externals
extern "C"
{
    #include <STDIO.H>
    #include <STRINGS.H>
    #include <LIBAPI.H>
}

/** The display stack starts 16 words below the end of scratchpad RAM. */
static const unsigned long DisplayStackAddress =
    reinterpret_cast<unsigned long>(getScratchAddr(ScratchpadDisplayStack));

static const Uint32 CHECKSUM_RANDOM_MULTIPLIER = 62061;
static const Uint32 CHECKSUM_POLYNOMIAL = 0x4517215A;
static const Uint32 CHECKSUM_VALUE_MASK = 0xFFFFFE00;
static const Uint32 CHECKSUM_GS_BIT = 0x100;
static const Uint32 CHECKSUM_FINAL_XOR = 0xAF350F23;

// Functions

/**
 * Write one hexadecimal digit through the shared lookup table.
 *
 * @param p Destination character.
 * @param n Lookup-table index.
 */
void PutHexDigit(char *p, unsigned int n)
{
    *p = HexDigits[n];
}

/**
 * Write the low byte as two hexadecimal digits.
 *
 * @param p Two-character destination.
 * @param n Value to encode.
 */
void PutHexByte(char *p, unsigned int n)
{
    PutHexDigit(p, n >> 4);
    PutHexDigit(p + 1, n & 0xF);
}

/**
 * Write the low halfword as four hexadecimal digits.
 *
 * @param p Four-character destination.
 * @param n Value to encode.
 */
void PutHex2Byte(char *p, unsigned int n)
{
    PutHexByte(p, n >> 8);
    PutHexByte(p + 2, n & 0xFF);
}

/**
 * Write a complete word as eight hexadecimal digits.
 *
 * @param p Eight-character destination.
 * @param n Value to encode.
 */
void PutHex4Byte(char *p, unsigned int n)
{
    PutHex2Byte(p, n >> 16);
    PutHex2Byte(p + 4, n & 0xFFFF);
}

/**
 * Mix score state into the game's 32-bit check value.
 *
 * @param Score Score value.
 * @param Random Random byte embedded in the result.
 * @param gs Whether to toggle the game-state bit.
 * @return Encoded check value.
 */
Uint32 CheckSum_Calculate(Uint32 Score, Uint8 Random, int gs)
{
    Uint32 c = 0;
    Uint32 x = Score ^ (Random * CHECKSUM_RANDOM_MULTIPLIER);
    for (int i = 0; i < 32; ++i)
    {
        c = (c << 1) | (c >> 31);
        if (x & 1)
            c ^= CHECKSUM_POLYNOMIAL;
        x >>= 1;
    }

    c &= CHECKSUM_VALUE_MASK;
    c |= Random;
    if (gs)
        c ^= CHECKSUM_GS_BIT;
    c ^= CHECKSUM_FINAL_XOR;
    return c;
}

/**
 * Calculate the check value and write its eight hexadecimal characters.
 *
 * @param Score Score value.
 * @param Random Random byte embedded in the result.
 * @param gs Whether to toggle the game-state bit.
 */
void CheckSum_Encode(Uint32 Score, Uint8 Random, int gs)
{
    PutHex4Byte(Code_String, CheckSum_Calculate(Score, Random, gs));
}

/** Format strings from the unused checksum search. */
static const char checksumFound[] =
    "FOUND Valid checksum %lx , score %d, on the %dth try\n";
static const char checksumTried[] = "Tried\t%d randoms numbers, \n";

/**
 * Debug diagnostic: prints the previous auto-test level, players and game
 * with the debug font, then records the current values for the next call.
 *
 * Address:   0x800332F0
 * DumpAutoTest(void)
 */
void DumpAutoTest(void)
{
    DISPENV DispEnv;
    DRAWENV DrawEnv;
    char Temp[200];
    int n;

    SetDispMask(1);
    SetGraphDebug(0);
    FntLoad(0, 0);
    n = FntOpen(0xc8, 0xaf, 0xa0, 0x10, 1, 0x400);
    DrawSync(0);
    SetDefDrawEnv(&DrawEnv, 0, 0, 512, 240);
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
 *
 * Address:   0x800333EC
 * ResetMainDemoTimer(void)
 */
void ResetMainDemoTimer(void)
{
}

/**
 * Allocates object storage from heap 0, zero-fills it a word at a time, and
 * adds the size rounded up to four bytes, plus four, to TotalCClassUsage.
 *
 * Address:   0x800333F4
 * CClass::operator new(unsigned int)
 *
 * @param size  Buffer size in bytes.
 * @return The zeroed storage.
 */
void *CClass::operator new(unsigned int size) throw()
{
    void *pnew = Mem_New(size, 0, 1);
    size = (size + 3) & ~3U;
    unsigned int *p = (unsigned int *)pnew;
    int i;
    for (i = 0; i < size >> 2; i++)
    {
        *p++ = 0;
    }
    TotalCClassUsage += size + 4;
    return pnew;
}

/**
 * Frees the allocation and subtracts the drop in Used[1] from
 * TotalCClassUsage.
 *
 * Address:   0x80033468
 * CClass::operator delete(void *)
 *
 * @param p  CClass allocation to release.
 */
void CClass::operator delete(void *p)
{
    int Before = Used[1];
    Mem_Delete(p);
    Before -= Used[1];
    TotalCClassUsage -= Before;
}

/**
 * Recomputes the active polygon buffer end from the current double buffer.
 * PolyBufferEnd is set 256 bytes short of the end of the buffer's primitive
 * area, so primitive builders can check for room before writing.
 *
 * Address:   0x800334AC
 * CalcPolyBufferEnd(void)
 */
void CalcPolyBufferEnd(void)
{
    PolyBufferEnd = (unsigned char *)(((unsigned int)pDoubleBuffer->Polys +
                                       POLYBUFFERSIZE - 256) & 0x7FFFFFFF);
}

/**
 * Hook for servicing the development host connection at the end of each
 * frame; the body is empty.
 *
 * Address:   0x800334E0
 * PollHost(void)
 */
void PollHost(void)
{
}

/**
 * Ends the current game.  Fades out the XA music; in a graffiti game
 * (GGame 8) with unequal tag counts, updates each player's wins, losses and
 * streak and their best tag counts; then, if the game is still running,
 * starts the game-over spin (GState 1) and clears the second skater's lean.
 *
 * Address:   0x800334E8
 * Game_Over(void)
 */
void Game_Over(void)
{

    Redbook_XABeginFade();

    if (GGame != 8)
        goto end_section;

    {
        if (GSkater[1]->mTags ==
            GSkater[0]->mTags)
            goto end_section;

        if (GSkater[0]->mTags <
            GSkater[1]->mTags)
        {
            // The second player has more tags.
            GWins2 = GWins2 + 1;
            GLosses1 = GLosses1 + 1;
            if (GStreak2 >= 0)
            {
                GStreak2 = GStreak2 + 1;
            }
            else
            {
                GStreak2 = 1;
            }
            GStreak1 = -GStreak2;
        }
        else
        {
            // The first player has more tags.
            GWins1 = GWins1 + 1;
            GLosses2 = GLosses2 + 1;
            if (GStreak1 >= 0)
            {
                GStreak1 = GStreak1 + 1;
            }
            else
            {
                GStreak1 = 1;
            }
            GStreak2 = -GStreak1;
        }

        if (GHighTags1 <
            GSkater[0]->mTags)
        {
            GHighTags1 =
                GSkater[0]->mTags;
        }

        if (GHighTags2 <
            GSkater[1]->mTags)
        {
            GHighTags2 =
                GSkater[1]->mTags;
        }
    }

end_section:
    if (GState == 0)
    {
        GState = 1;
        {
            CBruce *skater =
                GSkater[1];
            GSpin = 80;
            GSpinSpeed = 64;
            if (skater != 0)
            {
                skater->mLeanAngle = 0;
            }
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
 *
 * Address:   0x8003368C
 * Mick_Darken(void)
 */
void Mick_Darken(void)
{
    POLY_F4 *aPoly;
    DR_TPAGE *ptpage;
    unsigned char *newppoly;
    unsigned int *OTPos = pDoubleBuffer->PanelOT;

    if (Mick_Darkness < 40)
        Mick_Darkness += 4;

    aPoly = (POLY_F4 *)pPoly;
    ptpage = (DR_TPAGE *)(aPoly + 1);
    newppoly = (unsigned char *)(aPoly + 1) + sizeof(DR_TPAGE);
    if (newppoly <= PolyBufferEnd)
    {
        pPoly = (unsigned int *)newppoly;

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
 * Address:   0x800337A0
 * DownloadBMP(char *, int, int, int, int)
 *
 * @param pData  BMP file image, starting at its file header.
 * @param x  VRAM X coordinate for the pixel data.
 * @param y  VRAM Y coordinate for the pixel data.
 * @param ClutX  VRAM X coordinate for the uploaded color table.
 * @param ClutY  VRAM Y coordinate for the uploaded color table.
 */
void DownloadBMP(char *pData, int x, int y, int ClutX, int ClutY)
{
    unsigned short colorTab[Bmp8PaletteSize];
    RECT r;

    const unsigned short *header = (const unsigned short *)pData;
    int w, h;
    w = header[Bmp8WidthWord];
    h = header[Bmp8HeightWord];

    int colors = header[Bmp8ColorCountWord];
    if (colors == 0)
        colors = Bmp8PaletteSize;

    char *pColor = pData + Bmp8PaletteOffset;
    int i = 0;
    int transparent_color = 0;
    if (colors != 0)
    {
        int solidBlack = 0x8000;
        unsigned short *cp = colorTab;
        char *pRed = pColor + 2;
        do
        {
            unsigned short r, g, b;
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

    int pad = w % 4;
    if (pad > 0)
        pad = 4 - pad;
    w += pad;

    char *data = (char *)Mem_New((w + 3) * h, 1, 1);
    char *in = pData + Bmp8PaletteOffset + colors * Bmp8PaletteEntryBytes;
    char *out = data + (h - 1) * w;
    for (int row = 0; row < h; row++)
    {
        for (int c = 0; c < w - pad; c++)
            *out++ = *in++;

        for (int f = 0; f < pad; f++)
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
 * Address:   0x800339E4
 * void ReplaceTexture(unsigned int, char *)
 *
 * @param Checksum  Checksum of the loaded texture to replace.
 * @param pFile  Name of the BMP file to load.
 */
void ReplaceTexture(Uint32 Checksum, char *pFile)
{
    Texture *pTexture;
    int X;
    int Y;
    int ClutX;
    int ClutY;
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

/** Reflect one GPU primitive X coordinate across the 512-pixel framebuffer. */
static inline short Main_MirrorPrimitiveX(unsigned short x)
{
    return 512 - x;
}

/**
 * Mirror the horizontal coordinates of polygon primitives linked
 * into the active panel ordering table.  The chain is walked from the
 * table's last entry to the end marker, skipping empty link entries; flat,
 * Gouraud and textured triangles and quads are reflected across the screen
 * width, and other primitives are left alone.  Display calls this when the
 * flip-screen cheat is on.
 *
 * Address:   0x80033AA4
 * FlipPrimitives(void)
 */
void FlipPrimitives(void)
{
    int otSize = Db_OTSize();
    unsigned int *ot = pDoubleBuffer->PanelOT;
    P_TAG *pPrim;

    pPrim = (P_TAG *)ot[otSize - 1];
    while (pPrim != (P_TAG *)0xffffff)
    {
        if (getlen(pPrim) == 0)
        {
            pPrim = (P_TAG *)getaddr(pPrim);
        }
        else
        {
            switch (getcode(pPrim) & 0x7c)
            {
                case 0x20:
                {
                    POLY_F3 *poly = (POLY_F3 *)pPrim;
                    poly->x0 = Main_MirrorPrimitiveX(poly->x0);
                    poly->x1 = Main_MirrorPrimitiveX(poly->x1);
                    poly->x2 = Main_MirrorPrimitiveX(poly->x2);
                    break;
                }
                case 0x24:
                case 0x30:
                {
                    // POLY_G3 has its x coordinates at the same offsets.
                    POLY_FT3 *poly = (POLY_FT3 *)pPrim;
                    poly->x0 = Main_MirrorPrimitiveX(poly->x0);
                    poly->x1 = Main_MirrorPrimitiveX(poly->x1);
                    poly->x2 = Main_MirrorPrimitiveX(poly->x2);
                    break;
                }
                case 0x34:
                {
                    POLY_GT3 *poly = (POLY_GT3 *)pPrim;
                    poly->x0 = Main_MirrorPrimitiveX(poly->x0);
                    poly->x1 = Main_MirrorPrimitiveX(poly->x1);
                    poly->x2 = Main_MirrorPrimitiveX(poly->x2);
                    break;
                }
                case 0x28:
                {
                    POLY_F4 *poly = (POLY_F4 *)pPrim;
                    poly->x0 = Main_MirrorPrimitiveX(poly->x0);
                    poly->x1 = Main_MirrorPrimitiveX(poly->x1);
                    poly->x2 = Main_MirrorPrimitiveX(poly->x2);
                    poly->x3 = Main_MirrorPrimitiveX(poly->x3);
                    break;
                }
                case 0x2c:
                case 0x38:
                {
                    // POLY_G4 has its x coordinates at the same offsets.
                    POLY_FT4 *poly = (POLY_FT4 *)pPrim;
                    poly->x0 = Main_MirrorPrimitiveX(poly->x0);
                    poly->x1 = Main_MirrorPrimitiveX(poly->x1);
                    poly->x2 = Main_MirrorPrimitiveX(poly->x2);
                    poly->x3 = Main_MirrorPrimitiveX(poly->x3);
                    break;
                }
                case 0x3c:
                {
                    POLY_GT4 *poly = (POLY_GT4 *)pPrim;
                    poly->x0 = Main_MirrorPrimitiveX(poly->x0);
                    poly->x1 = Main_MirrorPrimitiveX(poly->x1);
                    poly->x2 = Main_MirrorPrimitiveX(poly->x2);
                    poly->x3 = Main_MirrorPrimitiveX(poly->x3);
                    break;
                }
                case 0x68:
                    // One-pixel tiles have no horizontal span to mirror.
                    break;
            }
            pPrim = (P_TAG *)getaddr(pPrim);
        }
    }
}

/**
 * Render one camera viewport and its environment, skaters,
 * gameplay objects, effects, and background in ordering-table
 * order.
 *
 * Address:   0x80033C7C
 * Display_Viewport(SViewport *, int)
 *
 * Declared to return int but has no return statement.
 *
 * @param pViewport  Projection and screen bounds for this render pass.
 * @param ViewportNumber  Camera and ordering-table slice used by the viewport.
 */
int Display_Viewport(SViewport *pViewport, int ViewportNumber)
{
    Camera_CurrentMikeCamera = ViewportNumber;

    SDoubleBuffer *doubleBuffer =
        pDoubleBuffer;
    unsigned int *viewportOT =
        doubleBuffer->OrderingTable + ViewportNumber * DbViewportEntries;
    doubleBuffer->ViewportOT = viewportOT;
    M3d_RenderSetup(
        &MikeCamera[ViewportNumber], pViewport, viewportOT);

    Mick_MapDoit = Mick_MapMode;
    M3d_Render(EnviroList);
    Mick_MapDoit = 0;
    M3d_Render(EnvironmentalObjectList);

    OldSP = reinterpret_cast<void *>(SetSp(DisplayStackAddress));
    GSkater[0]->TempTransform();
    if (GSkater[1] != 0)
    {
        GSkater[1]->TempTransform();
    }
    SetSp(reinterpret_cast<unsigned long>(OldSP));

    int t1 = M3d_OTPushback;
    CBruce *skater = GSkater[0];
    int t2 = M3d_OTPushback2;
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

    OldSP = reinterpret_cast<void *>(SetSp(DisplayStackAddress));
    GSkater[0]->TempRestore();
    if (GSkater[1] != 0)
    {
        GSkater[1]->TempRestore();
    }
    SetSp(reinterpret_cast<unsigned long>(OldSP));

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
 * Address:   0x80033E6C
 * Draw_Rect(int, int, int, int, int, int, int, int, int)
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
void Draw_Rect(int X0, int Y0, int X1, int Y1, int X2, int Y2, int X3, int Y3, int c)
{
    POLY_F4 *pF4 = (POLY_F4 *)pPoly;
    unsigned char *newppoly = (unsigned char *)(pF4 + 1);
    *(int *)&pF4->r0 = c;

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
    pPoly = (unsigned int *)newppoly;
}

/**
 * Draws a black filled rectangle by calling Draw_Rect with the four corner
 * coordinates computed from (x, y, w, h) and a flag/color of 0x40000000.
 *
 * Address:   0x80033F3C
 * BlackOut(int, int, int, int)
 *
 * @param x  Left screen coordinate.
 * @param y  Top screen coordinate.
 * @param w  Width in pixels.
 * @param h  Height in pixels.
 */
void BlackOut(int x, int y, int w, int h)
{
    int x2 = x + w;
    int y2 = y + h;
    Draw_Rect(x, y, x2, y, x2, y2, x, y2, 0x40000000);
}

/**
 * Updates the active camera and viewport layout, draws the game and panel
 * overlays, and records the primitive-buffer usage for the frame.
 *
 * Address:   0x80033F7C
 * Display(void)
 */
void Display(void)
{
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
                if (GNumberOfPlayers == 2 && GGame != 7)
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

    if (GNumberOfPlayers == 2 && ViewportMode == 0 && GGame != 7)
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
        BlackOut(254, 0, 4, 240);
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
        BlackOut(0, 118, 512, 4);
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

    OldSP = reinterpret_cast<void *>(SetSp(DisplayStackAddress));
    Front_Display();
    Mess_Display();
    SetSp(reinterpret_cast<unsigned long>(OldSP));

    if (GamePaused && Status != STATUS_STARTHORSE)
    {
        Mick_Darken();
    }
    else
    {
        Mick_Darkness = 0;
    }

    Flash_Display();

    int polyBufferStart = (int)pDoubleBuffer->Polys;
    int polyBufferEnd = (int)pPoly;
    PolyBufferBytesUsed =
        (polyBufferEnd & 0x7fffffff) -
        (polyBufferStart & 0x7fffffff);
}

/**
 * Initializes FPS tracking: sets 3 frame counters to 2 and stores
 * current Xblanks - 2 into LastXblanks.
 *
 * Address:   0x800344E0
 * FPS_Init(void)
 *
 * Declared to return int but has no return statement.
 */
int FPS_Init(void)
{
    int i = 0;
    int value = 2;
    int *pFPS = FPS;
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
 * Address:   0x8003451C
 * FPS_Display(void)
 *
 * Declared to return int but has no return statement.
 */
int FPS_Display(void)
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

    int Total = 0;
    int i = 0;
    int *fps = FPS;
    do
    {
        Total += *fps++;
        i++;
    } while (i < 3);

    int averageFPS = 60 * 3 / Total;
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
        static int FPS_Pulse;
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
 * Address:   0x80034740
 * PlayAway_Init(void)
 *
 * @return Nonzero once the XA track has started seeking.
 */
int PlayAway_Init(void)
{
    char tex[2][16];

    GClear1 = 0;
    GClear2 = 0;

    strcpy(tex[0], Stats[SelectedSkater].Boards[GCareer.LastDeck[0]].BoardTexture);
    strcpy(tex[1], Stats[SelectedSkater2].Boards[GCareer.LastDeck[1]].BoardTexture);

    for (int i = 0; i < 2; i++)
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
 * Address:   0x800348DC
 * SetSkater(CBruce *, char *)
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
    int mAnimPartCount = 0;
    char *PSH_ModelHierarchy[32];
    int mModelPartCount = 0;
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
 *
 * Address:   0x800349A4
 * CreateSkatersAndCameras(void)
 */
void CreateSkatersAndCameras(void)
{
    TrickTips_Init();
    int NumberOfOnscreenSkaters = 1;
    CBruce **skaters = GSkater;
    skaters[0] = 0;
    skaters[1] = 0;
    if (GNumberOfPlayers == 2 && GGame != 7)
        NumberOfOnscreenSkaters = 2;
    int i = 0;
    if (NumberOfOnscreenSkaters != 0)
    {
        int oneP = NumberOfOnscreenSkaters < 2;
        SStats *stats = Stats;
        char *multiplayerStats = (char *)&stats[0].PSXName2;
        BoardStats *bs = GBoardStats;
        ECameraMode cameraActive = CAMERAMODE_NORMAL;
        do
        {
            CBruce *pBruce = new CBruce;
            int selectedSkater = SelectedSkater;
            GSkater[i] = pBruce;
            pBruce->mIndex = i;
            pBruce->mSkaterType = selectedSkater;
            if (i > 0 && (GGame != 7 || GHorsePlayer != 0))
                pBruce->mSkaterType = SelectedSkater2;
            CCamera *pCam = new CCamera(pBruce, 0);
            pCam->mCameraMode = cameraActive;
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
 *
 * Address:   0x80034C70
 * Game_Init(void)
 */
void Game_Init(void)
{
    int XStart;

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
            int LoadError;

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
                SetClippingBox(0, 0, 512, 240);
                DrawColoredBox(0, 0, 512, 240, 0, 0, 0);
                Mess_SetTextJustify(0);
                Mess_SetScale(0xFF);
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
                int i;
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
                int i;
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
        int LoadError;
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
            int i;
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
            int i;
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
        int i;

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

/** Total memory reported by the memory report. */
int MemTotal = 0;

/**
 * Reads the controllers for this frame.  The button configuration is undone,
 * the pads are updated, and the configuration is applied again; while the
 * second HORSE player has the turn the two pad records are exchanged around
 * the update so that Pad[0] holds that player's controller.  A pending
 * GClear1 or GClear2 request then clears player one's or player two's input.
 *
 * Address:   0x80035450
 * System_Logic(void)
 */
void System_Logic(void)
{
    SControl TempPad;

    if (GGame == 7 && GHorsePlayer == 1)
    {
        TempPad = Pad[0];
        Pad[0] = Pad[1];
        Pad[1] = TempPad;
    }
    Pad_Restore();
    Pad_Update();
    Pad_Remap();
    if (GGame == 7 && GHorsePlayer == 1)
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
 *
 * Address:   0x800356DC
 * CheckEndGame(void)
 */
void CheckEndGame(void)
{
    CBruce *p0 = GSkater[0];
    CBruce *p1;
    if ((((p0->mPhysicsState == PHYSICS_ON_GROUND && p0->mManual == 0) ||
          p0->mPhysicsState == PHYSICS_STOPPED)
         && (((p1 = GSkater[1]) == 0
              || (p1->mPhysicsState == PHYSICS_ON_GROUND && p1->mManual == 0))
             || p1->mPhysicsState == PHYSICS_STOPPED))
        && (GState == 1 && (GSpin = GSpin - 1, GSpin < 1)))
    {
        if (GGame != 7 && GSkater[0]->mPanelData.mLandedTotal != 0)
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
 *
 * Address:   0x80035920
 * CheckSkatersStop(void)
 */
void CheckSkatersStop(void)
{
    int state = GState;
    if (state != 1)
        return;
    if (GamePaused != 0)
        return;

    CBruce *player0 = GSkater[0];
    if (player0->mPhysicsState == PHYSICS_ON_GROUND)
    {
        if (player0->mManual == 0)
        {
            int t = Pad[0].Circle.Pressed;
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

    int t = Pad[1].Circle.Pressed;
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
 *
 * Address:   0x80035A08
 * Game_Logic(void)
 */
void Game_Logic(void)
{
    CheckEndGame();
    Crowd_Update();
    CalcPolyBufferEnd();
    Video_HandleStepping();
    CheckSkatersStop();

    if ((GNumberOfPlayers == 1 || (GGame == 7 && GHorseClearInput2 != 0)) &&
        Cheat_ScreenShots == 0)
    {
        /* Preserve player 2's Select across the input clear. */
        int t = Pad[1].Select.Pressed;
        Pad_ClearAllOne(1);
        Pad[1].Select.Pressed = t;
    }
    ++TTime;

    Font_Reset();

    int Frozen = GamePaused || GameFrozen;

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
            if (GGame != 7 && GState == 1 && GSpin < 40)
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
    if (GGame == 7 && GHorsePlayer == 1)
    {
        TempPad = Pad[0];
        Pad[0] = Pad[1];
        Pad[1] = TempPad;
    }
    Pad_Restore();
    Front_Update();
    Pad_Remap();
    if (GGame == 7 && GHorsePlayer == 1)
    {
        TempPad = Pad[0];
        Pad[0] = Pad[1];
        Pad[1] = TempPad;
    }

    TrickTips_Update();
    Mess_Update();
    Spool_Continue();
    FileIO_Continue();

    if (GGame == 7)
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
 *
 * Address:   0x80035F9C
 * Game_Display(void)
 */
void Game_Display(void)
{
    FPS_Display();
    Display();
    if (GameFrozen == 0 && Cheat_FPS != 0)
    {
        Panel_DrawFlatShadedPoly(0x1C0, 0xD0, 0x36, 0x12, 0, 0, 0, 0);
    }
    if (DemoTimer == 0)
    {
        Front_PrintDemo();
    }
    int hasVideo = Levels[GLevel].FMV;
    int arg;
    if (hasVideo != 0 && (GNumberOfPlayers == 1 || GGame == 7))
    {
        arg = GModelVideoDisplayed;
    }
    else
    {
        arg = 0;
    }
    GameFMV_SyncFMV(arg);
    Redbook_XAUpdate();
    GModelVideoDisplayed = 0;
}

/**
 * Paces the frame: pauses if no vblank has passed since GStartTime,
 * renders, pauses again if only one has passed, then records the
 * new GStartTime and polls the host.
 *
 * Address:   0x800360A0
 * MainLoop_End(void)
 */
int MainLoop_End(void)
{
    if (Vblanks == GStartTime)
    {
        Pause(1);
    }
    Db_Render();
    if (Vblanks == GStartTime + 1u)
    {
        Pause(1);
    }
    int currentVblank = Vblanks;
    GStartTime = currentVblank;
    PollHost();
}

/**
 * The memory report is absent. Its labels survive in two sections, with
 * the writable arrays in small data and the other strings in read-only data.
 */
static const char memoryRow[] = "%5d,%03d - %s (%d%%)\n";
static const char memoryHeader[] = "\nMEMORY USAGE  (1K = 1000 bytes\n\n";
static char systemArea[] = "System Area";
static char code[] = "Code";
static char polyBuffers[] = "2 Poly Buffers ";
static char orderingTables[] = "2 OTs";
static char tricksFile[] = "Tricks.bin";
static char triggerFile[] = ".TRG file";
static char classUsage[] = "CClass usage";
static const char tablesAndVariables[] = "Tables and Variables";
static const char commandPointUsage[] = "Command Point usage";
static char palettes[] = "Palletes";
static char packRegions[] = "Pack Regions";
static char textureInfo[] = "Texture Info";
static char vabHeaders[] = "VAB Headers";
static const char bitEffects[] = "Bits effects (glows, fringes)";
static const char skater1Decompress[] = "Skater 1 Decompress Buffer";
static const char skater1Replay[] = "Skater 1 Video Replay buffer";
static const char skater2Decompress[] = "Skater 2 Decompress Buffer";
static const char skater2Replay[] = "Skater 2 Video Replay buffer";
static const char otherHeap[] = "Other Heap Usage";
static char divider[] = "---------\n";
static char freeMemory[] = "Free Memory";

/**
 * Plays a level: initializes the game, then runs the system logic, game logic
 * and display each frame until EndCode is set, and finally unloads the trick
 * table, re-enables both pad ports, finishes spooling, resets the display
 * buffers and stops the crowd.
 *
 * Address:   0x80036110
 * PlayAway(void)
 */
void PlayAway(void)
{
    Game_Init();
    int vb = Vblanks;
    int ec = EndCode;
    MemDumpLoop = 0;
    GStartTime = vb;
    if (ec != ENDCODE_NONE) goto done;
loop:
    System_Logic();
    Game_Logic();
    if (EndCode != ENDCODE_NONE) goto done;
    Db_WaitRender();
    Game_Display();
    MainLoop_End();
    if (EndCode == ENDCODE_NONE) goto loop;
done:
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
int DemoDiskMode = 0;

#include "FRONTSPLASH.h"

/**
 * Initializes the game systems, plays the startup movies, and enters the
 * front end before displaying the high-resolution title screen.
 *
 * Address: 0x800361D8
 *
 * @return 0 after the title-screen flow finishes
 */
int main(void)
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
        GameFMV_PlayMovie(-1);
    }

    Pad_Update();
    if (!Pad[0].Start.Pressed &&
        (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-2);
    }

    Pad_Update();
    if (!Pad[0].Start.Pressed &&
        (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-25);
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
        GameFMV_PlayMovie(-1);
    }

    Pad_Update();
    if (!Pad[0].Start.Pressed &&
        (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-2);
    }

    Pad_Update();
    if (!Pad[0].Start.Pressed &&
        (!Pad[0].LeftOne.Pressed || !Pad[0].LeftTwo.Pressed))
    {
        GameFMV_PlayMovie(-25);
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
 * GGame 8 mode.  The display and game systems are reinitialized with the
 * startup save state preserved, the loading screen runs and the game is
 * loaded; backing out of the load returns to the front end instead.  The
 * level is then played until it ends, being rebuilt and replayed whenever
 * it ends with ENDCODE_TWEAKJUMP.  Any other end code shows the
 * s2market.bmp screen for up to 480 frames or until Start or X is pressed.
 *
 * Address:   0x8003651C
 * LaunchGame(void)
 *
 * @return 0
 */
int LaunchGame(void)
{
    int Result = 0;

    if (Pad[0].RightOne.Pressed)
    {
        GGame = 8;
        GNumberOfPlayers = 2;
    }

    Pack_Init();
    Init_Restart(PACK512x240, 16);

    SSaveGame tmp;
    tmp = StartupGameState;
    Init_ForGame();
    StartupGameState = tmp;
    Front_SetPreferences(StartupGameState.Preferences);

    switch (Result)
    {
    case 0:
        LoadingScreen_Main();
        if (GAutoTest)
        {
            DumpAutoTest();
        }
        Front_LoadGame(&StartupGameState);
        break;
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

    if (GGame == 7)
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
    if (GNumberOfPlayers == 2 && GGame != 7)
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
        Init_Cleanup(GenerateLevel ? 2 : 1);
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

    /** Sixteen letters used as the digits of the encoded check string. */
    char HexDigits[17] =
        "ABCFHJKLMNPSTVXY";

    /** Short controller scripts used by the attract-mode demo. */
    SDemo pLittleDemo[4] =
    {
        {5, 5, 10, 1},
        {5, 5, 0, 1},
        {5, 5, 2, 1},
        {10, 0xffff, 0, 0},
    };

    /** Full-screen viewport used by the single-screen mode (ViewportMode 0). */
    SViewport ApocalypseViewport =
        {512, 240, 0, 0, 10, 30000, 0, 0, 0, 0};

    /** Left half of the two-player horizontal layout. */
    SViewport LeftViewport =
        {254, 240, 0, 0, 10, 30000, 0, 0, 0, 0};

    /** Right half of the two-player horizontal layout. */
    SViewport RightViewport =
        {512, 240, 258, 0, 10, 30000, 0, 0, 0, 0};

    /** Top half of the two-player vertical layout. */
    SViewport TopViewport =
        {512, 118, 0, 0, 10, 30000, 0, 0, 0, 0};

    /** Bottom half of the two-player vertical layout. */
    SViewport BottomViewport =
        {512, 240, 0, 122, 10, 30000, 0, 0, 0, 0};

    /** Top-left quadrant of the four-way layout. */
    SViewport TopLeftViewport =
        {256, 120, 0, 0, 10, 30000, 0, 0, 0, 0};

    /** Bottom-right quadrant of the four-way layout. */
    SViewport BottomRightViewport =
        {0x200, 0xf0, 0x100, 0x78, 10, 30000, 0, 0, 0, 0};

    /** Enlarged top-left viewport used by asymmetric layouts. */
    SViewport TopLeftBigViewport =
        {304, 152, 0, 0, 10, 30000, 3413, 0, 0, 0};

    /** Small bottom-right viewport paired with TopLeftBigViewport. */
    SViewport BottomRightBigViewport =
        {0x200, 0xf0, 0xd0, 0x58, 10, 30000, 0, 0, 0, 0};

    /** Persistent career/save state, zeroed at startup. */
    SCareer GCareer = {};

    /** Temporary controller state used while remapping or restoring input. */
    SControl TempPad = {};
