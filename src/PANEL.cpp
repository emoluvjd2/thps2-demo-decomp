// PANEL.cpp -- In-game HUD panel: score, time, balance and trick displays,
// letter/tape/goal messages, and per-skater trick message state
// Object: PANEL.CPP, text 0x80064400-0x800674B0

#include "globals.h"
#include "CTRICK.h"
#include "MAIN.h"
#include "DB.h"
#include "FRONT.h"
#include "STATS.h"
#include "CHEATPANELON.h"
#include "MECHLIST.h"
#include "CAREER.h"
#include "FONTTOOLS.h"
#include "MESS.h"
#include "TEXTEFFECTS.h"
#include "SPRITE.h"
#include "TEXTURE.h"
#include "SVIDEOINFO.h"
#include "SANIMFRAME.h"
#include "IMAGE.h"
#include "CPANELDATA.h"
#include "CBRUCE.h"
#include "PDOUBLEBUFFER.h"
#include "FRONTSTATUS.h"
#include "OTENTRY.h"
#include "SPOOL.h"
#include "VIDEO.h"
#include "SFX.h"
#include "TRICKTIPS.h"
#include "LOCALTXT.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "PANEL.h"
#include <STDIO.H>
#include <STRINGS.H>
#include "PLACEMENT.h"

struct CBody;
struct CSuper;
struct EditorOutModel;
struct EditorInModel;
struct LevelGenerator;
struct CBruce;
struct CBaddy;
struct SModel;
struct SHook;
struct CPowerUp;
struct SCareer;
struct SVideoInfo;
struct SDoubleBuffer;

struct FontCharacter;
struct Item;

/** The "Font" animation, looked up by Panel_Init. */
static SAnimFrame *PanelAnim = 0;
/** Sprite drawn while a skater is riding switch. */
Sprite2 *CPanelData::mpSwitchSprite = 0;
/** Countdown for the low-memory indicator; the panel code does not use it. */
int LowMemoryIndicatorTimer = 0;

/** Percentage retained as repeated tricks depreciate through a combo. */
int Depreciation_Values[5] = {
    100, 75, 50, 25, 10,
};

/** Multiplier contribution selected by a trick's spin bucket. */
int Spin_Mult_Values[6] = {
    0, 1, 2, 4, 8, 16,
};

/** Twice the combo multiplier for a chain of 0 to 14 tricks. */
int Num_Mult_Values[15] = {
    0, 2, 4, 6, 8, 10, 12, 14,
    16, 18, 20, 22, 24, 26, 28,
};

/** Returns the top edge of the balance meter's one-pixel shadow. */
static inline int PanelShadowTop(int y, int length)
{
    int offset = length - 1;
    return y - offset;
}

/** Returns the bottom edge of the balance meter's one-pixel shadow. */
static inline int PanelShadowBottom(int y, int length)
{
    int offset = length + 1;
    return y + offset;
}

// Functions

/**
 * Adds a flat-shaded line between two screen points to the panel ordering
 * table.
 *
 * Address:   0x80064400
 * Panel_Line(int, int, int, int, int)
 *
 * @param x0     Screen X of the first endpoint.
 * @param y0     Screen Y of the first endpoint.
 * @param x1     Screen X of the second endpoint.
 * @param y1     Screen Y of the second endpoint.
 * @param Color  Line colour packed as 0x00BBGGRR.
 */
void Panel_Line(int x0, int y0, int x1, int y1, int Color)
{
    LINE_F2 *aline = (LINE_F2 *)pPoly;
    unsigned char *newppoly =
        (unsigned char *)pPoly + sizeof(LINE_F2);
    pPoly = (unsigned int *)newppoly;
    *(unsigned int *)&aline->r0 =
        Color + 0x40000000;
    aline->tag = 0x03000000;
    aline->x0 = x0;
    aline->y0 = y0;
    aline->x1 = x1;
    aline->y1 = y1;
    addPrim(pDoubleBuffer->PanelOT, aline);
}

/**
 * Draws a vertical balance meter, its current-position marker, and a dimmed
 * one-pixel shadow.
 *
 * The meter is a vertical line with ticks at its top, centre and bottom; the
 * marker is a tick placed Balance * Length / Max pixels from the centre.
 *
 * Address:   0x80064480
 * Panel_BalanceUD(int, int, int, int, int, int, int)
 *
 * @param Balance      Current signed balance value.
 * @param Max          Maximum balance magnitude used to scale the marker.
 * @param Length       Half-height of the meter.
 * @param x            Screen X of the meter's vertical line.
 * @param y            Screen Y of the meter's centre.
 * @param LineColor    Meter colour packed as 0x00BBGGRR; the shadow is a
 *                     darkened copy.
 * @param MarkerColor  Current-position marker colour packed as 0x00BBGGRR.
 */
void Panel_BalanceUD(int Balance, int Max, int Length, int x, int y,
                     int LineColor, int MarkerColor)
{
    int ShadowColor;

    Panel_Line(x, y + Balance * Length / Max,
               x + 6, y + Balance * Length / Max, MarkerColor);

    ShadowColor = (LineColor >> 3) & 0x001F1F1F;
    Panel_Line(x, y - Length, x, y + Length, LineColor);
    Panel_Line(x, y - Length, x + 6, y - Length, LineColor);
    Panel_Line(x, y, x + 6, y, LineColor);
    Panel_Line(x, y + Length, x + 6, y + Length, LineColor);

    Panel_Line(x + 1, PanelShadowTop(y, Length),
               x + 1, PanelShadowBottom(y, Length), ShadowColor);
    Panel_Line(x + 1, PanelShadowTop(y, Length),
               x + 7, PanelShadowTop(y, Length), ShadowColor);
    Panel_Line(x + 1, y + 1, x + 7, y + 1, ShadowColor);
    Panel_Line(x + 1, PanelShadowBottom(y, Length),
               x + 7, PanelShadowBottom(y, Length), ShadowColor);
}

/**
 * Adds a primitive to the current panel ordering table and sets prim_added.
 *
 * Address:   0x80064614
 * Panel_addPrim(void *)
 *
 * @param prim  Primitive to prepend to the panel ordering table.
 */
void Panel_addPrim(void *prim)
{
    SDoubleBuffer *buffer = pDoubleBuffer;
    addPrim(buffer->PanelOT, prim);
    prim_added = true;
}

/**
 * Loads the panel's resources: looks up the panel animation, loads the timer,
 * score and trick fonts and the in-game message font, creates the
 * switch-stance sprite, and sets up the falling-text sprite.
 *
 * Address:   0x80064668
 * Panel_Init(void)
 */
void Panel_Init(void)
{
    PanelAnim = Spool_FindAnim("Font");
    printf("Panel_Init()\n");
    FontManager::LoadFont("time.fnt");
    FontManager::LoadFont("score.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    GGameFont = Mess_LoadFont("ingame1.fnt", 2, 2, -1);
    Sprite2 *ptr = new Sprite2("s2switch.bmp", 1, 0, 0);
    CPanelData::mpSwitchSprite = ptr;
    FallingTextEffect::InitSprite();
}

/**
 * Releases the panel's resources: unloads its fonts and the in-game message
 * font, deletes the switch-stance sprite, and frees the falling-text sprite.
 *
 * Address:   0x80064710
 * Panel_Uninit(void)
 */
void Panel_Uninit(void)
{
    printf("Panel_Uninit()\n");
    FontManager::UnloadFont("time.fnt");
    FontManager::UnloadFont("score.fnt");
    FontManager::UnloadFont("s2tricks.fnt");
    Mess_SetCurrentFont(GGameFont);
    Mess_UnloadFont();
    Sprite2 *sprite = CPanelData::mpSwitchSprite;
    if (sprite != 0)
    {
        delete sprite;
    }
    CPanelData::mpSwitchSprite = 0;
    FallingTextEffect::FreeSprite();
}

/**
 * Per-frame panel update hook; does nothing.
 *
 * Address:   0x800647A0
 * Panel_Update(void)
 */
void Panel_Update(void)
{
}

/**
 * Allocates a textured quad for one animation frame and adds it to the panel
 * ordering table.
 *
 * The quad takes the frame texture's UV coordinates and a neutral colour; its
 * screen position is left for the caller to set.
 *
 * Address:   0x800647A8
 * Panel_DrawTexturedPoly(SAnimFrame *)
 *
 * @param pFrame  Animation frame whose texture coordinates the quad uses.
 * @return The new primitive, or null when the primitive buffer is full.
 */
POLY_FT4 *Panel_DrawTexturedPoly(SAnimFrame *pFrame)
{
    POLY_FT4 *apoly = (POLY_FT4 *)pPoly;
    unsigned char *newppoly =
        (unsigned char *)pPoly + sizeof(POLY_FT4);
    if (newppoly > PolyBufferEnd)
    {
        return 0;
    }

    pPoly = (unsigned int *)newppoly;
    apoly->tag = 0x09000000;
    *(unsigned int *)&apoly->r0 = 0x2C808080;

    Texture *stored = pFrame->pTexture;
    unsigned int foo1 = *(unsigned int *)&stored->u0;
    unsigned int foo2 = *(unsigned int *)&stored->u1;
    unsigned int foo3 = *(unsigned int *)&stored->u2;
    unsigned short lastUV =
        *(unsigned short *)&stored->u3;
    *(unsigned int *)&apoly->u0 = foo1;
    *(unsigned int *)&apoly->u1 = foo2;
    *(unsigned int *)&apoly->u2 = foo3;
    *(unsigned short *)&apoly->u3 = lastUV;

    addPrim(pDoubleBuffer->PanelOT, apoly);
    return apoly;
}

/**
 * Writes horizontally stretched screen coordinates for an animation frame.
 *
 * The frame's width and X offset are scaled from 320 to 512 pixels; its
 * height and Y offset are used as they are.
 *
 * Address:   0x8006485C
 * Panel_SetStretchedScreenCoords(int, int, POLY_FT4 *, SAnimFrame *)
 *
 * @param x       Screen X of the frame's origin, before its offset.
 * @param y       Screen Y of the frame's origin, before its offset.
 * @param pPol    Quad whose four vertices are written.
 * @param pFrame  Animation frame supplying the size and offset.
 */
void Panel_SetStretchedScreenCoords(int x, int y, POLY_FT4 *pPol,
                                    SAnimFrame *pFrame)
{
    int Width = pFrame->Width * 512 / 320;
    int Height = pFrame->Height;
    int OffX = pFrame->OffX * 512 / 320;
    int OffY = pFrame->OffY;
    pPol->x0 = x + OffX;
    pPol->y0 = y + OffY;
    pPol->x1 = x + OffX + Width;
    pPol->y1 = y + OffY;
    pPol->x2 = x + OffX;
    pPol->y2 = y + OffY + Height;
    pPol->x3 = x + OffX + Width;
    pPol->y3 = y + OffY + Height;
}

/**
 * Allocates a flat-shaded rectangle and adds it to a panel ordering-table
 * bucket.
 *
 * Address:   0x800648D8
 * Panel_DrawFlatShadedPoly(int, int, int, int, unsigned char, unsigned char, unsigned char, int)
 *
 * @param x  Screen X of the left edge.
 * @param y  Screen Y of the top edge.
 * @param w  Width in pixels.
 * @param h  Height in pixels.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 * @param sort  Panel ordering-table bucket.
 * @return The allocated primitive, or null when the primitive buffer is full.
 */
POLY_F4 *Panel_DrawFlatShadedPoly(int x, int y, int w, int h, unsigned char r, unsigned char g, unsigned char b, int sort)
{
    POLY_F4 *apoly = (POLY_F4 *)pPoly;
    unsigned char *newppoly =
        (unsigned char *)pPoly + sizeof(POLY_F4);

    if (newppoly > PolyBufferEnd)
        return 0;

    pPoly = (unsigned int *)newppoly;
    (setlen(apoly, 5), apoly->code = 40);
    setRGB0(apoly, r, g, b);

    apoly->x0 = x;
    apoly->y0 = y;
    apoly->x1 = x + w;
    apoly->y1 = y;
    apoly->x2 = x;
    apoly->y2 = y + h;
    apoly->x3 = x + w;
    apoly->y3 = y + h;

    addPrim(&pDoubleBuffer->PanelOT[sort], apoly);
    return apoly;
}

/**
 * Allocates a Gouraud-shaded rectangle and adds it to a panel ordering-table
 * bucket.
 *
 * Despite the parameter names, the shading runs from left to right: the
 * "bottom" colour is given to the left-hand vertices and the "top" colour to
 * the right-hand ones.
 *
 * Address:   0x800649B8
 * DrawGouraudPoly(int, int, int, int, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, unsigned char, int)
 *
 * @param x        Screen X of the left edge.
 * @param y        Screen Y of the top edge.
 * @param w        Width in pixels.
 * @param h        Height in pixels.
 * @param rtop     Red component at the right edge.
 * @param gtop     Green component at the right edge.
 * @param btop     Blue component at the right edge.
 * @param rbottom  Red component at the left edge.
 * @param gbottom  Green component at the left edge.
 * @param bbottom  Blue component at the left edge.
 * @param sort     Panel ordering-table bucket.
 * @return The allocated primitive, or null when the primitive buffer is full.
 */
POLY_G4 *DrawGouraudPoly(int x, int y, int w, int h, unsigned char rtop, unsigned char gtop, unsigned char btop, unsigned char rbottom, unsigned char gbottom, unsigned char bbottom, int sort)
{
    POLY_G4 *apoly = (POLY_G4 *)pPoly;
    unsigned char *newppoly =
        (unsigned char *)pPoly + sizeof(POLY_G4);

    if (newppoly > PolyBufferEnd)
        return 0;

    pPoly = (unsigned int *)newppoly;
    (setlen(apoly, 8), apoly->code = 56);

    apoly->r0 = rbottom;
    apoly->r1 = rtop;
    apoly->g0 = gbottom;
    apoly->g1 = gtop;
    apoly->b0 = bbottom;
    apoly->b1 = btop;
    apoly->r2 = rbottom;
    apoly->r3 = rtop;
    apoly->g2 = gbottom;
    apoly->g3 = gtop;
    apoly->b2 = bbottom;
    apoly->b3 = btop;

    apoly->x0 = x;
    apoly->x1 = x + w;
    apoly->y0 = y;
    apoly->y1 = y;
    apoly->x2 = x;
    apoly->x3 = x + w;
    apoly->y2 = y + h;
    apoly->y3 = y + h;

    addPrim(&pDoubleBuffer->PanelOT[sort], apoly);
    return apoly;
}

/** Frames left to show the tape counter, and its sliding screen X. */
int TAPES_Display = 0;
int TAPES_Pos = 532;
/** Frames left to show the S-K-A-T-E letters, and their sliding screen X. */
int SKATE_Display = 0;
int SKATE_Pos = 532;

/**
 * Updates and draws the collected S-K-A-T-E letters, then advances the tape
 * counter's slide animation.
 *
 * Only runs with a single skater.  While a display countdown is running, the
 * letters (or the tape counter) slide in from the right edge and slide back
 * out as the countdown ends; the letters are drawn in a flashing colour down
 * the right of the screen.
 *
 * Address:   0x80064AC8
 * DisplayTapesSkate(void)
 */
void DisplayTapesSkate(void)
{
    CBruce *player = (CBruce *)MechList;
    if (player->mNextItem == 0)
    {
        int skateDisp = SKATE_Display;
        if (skateDisp != 0)
        {
            int skatePos = SKATE_Pos;
            if (skatePos >= 483)
            {
                if (skateDisp >= 11)
                {
                    SKATE_Pos = skatePos - 4;
                }
            }
            if (skateDisp < 10)
            {
                SKATE_Pos = 522 - (skateDisp << 2);
            }
            SKATE_Display = skateDisp - 1;
            unsigned int xb = Xblanks;
            unsigned int rem = xb - (xb / 20u) * 20u;
            int color = (rem * 12u) & 0xfcu;
            Mess_SetRGB(color, 100, 100, 0);
            Mess_SetTextJustify(1);
            Mess_SetScale(0xff);
            if (player->mPanelData.SKATE[0])
            {
                Mess_DrawPanelText(SKATE_Pos, 80, "S", 0, 0, 256);
            }
            if (player->mPanelData.SKATE[1])
            {
                Mess_DrawPanelText(SKATE_Pos, 105, "K", 0, 0, 256);
            }
            if (player->mPanelData.SKATE[2])
            {
                Mess_DrawPanelText(SKATE_Pos, 130, "A", 0, 0, 256);
            }
            if (player->mPanelData.SKATE[3])
            {
                Mess_DrawPanelText(SKATE_Pos, 155, "T", 0, 0, 256);
            }
            if (player->mPanelData.SKATE[4])
            {
                Mess_DrawPanelText(SKATE_Pos, 180, "E", 0, 0, 256);
            }
        }
        if (TAPES_Display != 0)
        {
            if (TAPES_Pos >= 482)
            {
                if (TAPES_Display >= 11)
                    TAPES_Pos -= 4;
            }
            if (TAPES_Display < 11)
                TAPES_Pos = 511 - (TAPES_Display << 2);
            --TAPES_Display;
        }
    }
}

/**
 * In graffiti (game mode 8), sets the message colour and the skater's trick
 * font to that player's colour: blue for the first skater, red for the other.
 *
 * Address:   0x80064CFC
 * GraffitiColor(CBruce *)
 *
 * @param pBruce  Skater whose player colour is applied.
 */
void GraffitiColor(CBruce *pBruce)
{
    if (GGame == 8)
    {
        if (pBruce->mIndex == 0)
        {
            Mess_SetRGB(80, 80, 128, 0);
            pBruce->mPanelData.mTrickFont.setRGB(
                80, 80, 128);
        }
        else
        {
            Mess_SetRGB(128, 80, 80, 0);
            pBruce->mPanelData.mTrickFont.setRGB(
                128, 80, 80);
        }
    }
}

/**
 * Draws the score and special meter, transfers newly landed points into the
 * total, and awards the level's score tapes.
 *
 * Landed points are counted into the total a step at a time once the holding
 * score has stopped flashing (in graffiti they are dropped).  In game mode 1
 * on a non-competition level, reaching the level's high score or pro score
 * awards tape 0 or tape 4 if it is not already held.  A total of one million
 * or more is shown as a flashing overflow message.  In horse (game mode 7)
 * only the horse letters are drawn and, without the fire cheat, the special
 * meter is switched off; in graffiti (game mode 8) the score graphics take the
 * player's colour and the tag count is shown instead of the score.  Apart from
 * the horse letters, nothing is drawn during replay playback.
 *
 * Address:   0x80064D8C
 * DisplayScore(CBruce *, unsigned short, unsigned short)
 *
 * @param pBruce  Skater whose score and special meter are shown.
 * @param xpos    Screen X of the score panel's left edge.
 * @param ypos    Screen Y of the special meter; the score graphic is drawn
 *                20 pixels above it.
 */
void DisplayScore(CBruce *pBruce, unsigned short xpos, unsigned short ypos)
{
    unsigned int x = xpos;
    unsigned int y = ypos;
    int DoDisplay = GVInfo1.VideoMode != 2;

    if (Cheat_Fire != 0)
    {
        pBruce->mMagicTime = 750;
        pBruce->mMagicPoints = 750;
    }

    if (GGame == 7)
    {
        if (Cheat_Fire == 0)
        {
            pBruce->mMagicTime = 0;
            pBruce->mMagicPoints = -1;
        }
        Horse_DisplayWords(&GHorseLetters[0]);
        return;
    }

    if (DoDisplay != 0)
    {
        int barWidth = pBruce->mMagicPoints;
        if (barWidth != -1)
        {
            if (pBruce->mMagicTime != 0)
            {
                barWidth = pBruce->mMagicTime * 120 / 750;
                DrawGouraudPoly(x - 1, y + 10, barWidth, 3,
                                (Xblanks % 40) * 6,
                                (Xblanks % 40) * 6,
                                50,
                                (Xblanks % 40) * 6,
                                (Xblanks % 40) * 6,
                                50, 0);
            }
            else if (barWidth != 0)
            {
                barWidth /= 25;
                DrawGouraudPoly(x - 1, y + 10, barWidth, 3,
                                0, 150, 0, 0, 150, 50, 0);
            }
        }

        int r = -1;
        int g = -1;
        OT_entry = 1;
        int b = -1;
        if (GGame == 8)
        {
            if (pBruce->mIndex == 0)
            {
                r = 80;
                g = 80;
                b = 128;
            }
            else
            {
                r = 128;
                g = 80;
                b = 80;
            }
        }
        pScoreSprite->draw(x, y - 20, 1, r, g, b);

        if (GGame != 7)
        {
            if (pBruce->mMagicTime == 0)
            {
                pBarSprite->draw(x - 4, y, 1, r, g, b);
            }
            else
            {
                pBarSprite->draw(
                    x - 4, y, 1,
                    (Xblanks % 40) * 6,
                    (Xblanks % 40) * 6,
                    50);
            }
        }
    }

    if (GGame != 7 && pBruce->mPanelData.mLandedTotal != 0 &&
        pBruce->mPanelData.mHoldingTankFlashTimer == 0)
    {
        unsigned int landed = pBruce->mPanelData.mLandedTotal;
        if (GGame == 8)
        {
            pBruce->mPanelData.mLandedTotal = 0;
        }
        else if (landed >= 10001)
        {
            pBruce->mPanelData.mLandedTotal = landed - 250;
            pBruce->mPanelData.mTotalScore += 250;
        }
        else if (landed >= 2001)
        {
            pBruce->mPanelData.mLandedTotal = landed - 100;
            pBruce->mPanelData.mTotalScore += 100;
        }
        else if (landed >= 26)
        {
            pBruce->mPanelData.mLandedTotal = landed - 25;
            pBruce->mPanelData.mTotalScore += 25;
        }
        else
        {
            pBruce->mPanelData.mLandedTotal = 0;
            pBruce->mPanelData.mTotalScore += landed;
        }
    }

    if (DoDisplay != 0)
    {
        if (GGame == 1 && Levels[GLevel].isCompetition == 0)
        {
            if (pBruce->mPanelData.mTotalScore >= Levels[GLevel].HiScore &&
                Career_Got(0) == 0)
            {
                Panel_Tape(0);
            }
            if (pBruce->mPanelData.mTotalScore >= Levels[GLevel].ProScore &&
                Career_Got(4) == 0)
            {
                Panel_Tape(4);
            }
        }
    }

    if (DoDisplay != 0)
    {
        char score[15];
        if (pBruce->mPanelData.mTotalScore >= 1000000)
        {
            // The score is passed, but the overflow message has no format
            // specifier that uses it.
            sprintf(score, "Yowza!", pBruce->mPanelData.mTotalScore);
            pBruce->mPanelData.mScoreFont.setRGB(
                (Xblanks % 20) * 12, 100, 100);
        }
        else
        {
            pBruce->mPanelData.mScoreFont.setRGB(
                128, 128, 128);
            int Value = pBruce->mPanelData.mTotalScore;
            if (GGame == 8)
            {
                Value = pBruce->mTags;
                GraffitiColor(pBruce);
            }
            sprintf(score, "%ld", Value);
        }
        pBruce->mPanelData.mScoreFont.draw(
            x + 125, y - 4, score, 0);
    }

}

/**
 * Draws the switch-stance sprite when the skater is riding opposite to their
 * natural stance.
 *
 * Address:   0x800653B4
 * DisplaySwitchness(CBruce *, unsigned short, unsigned short)
 *
 * @param pBruce  Skater whose stance is checked.
 * @param xpos    Screen X of the switch sprite.
 * @param ypos    Screen Y of the switch sprite.
 */
void DisplaySwitchness(CBruce *pBruce, unsigned short xpos, unsigned short ypos)
{
    int Flipped = (pBruce->mExtraFlags & CSuper::Mirrored) != 0;
    if (Flipped !=
        (Stats[pBruce->mSkaterType].Ability[SkaterStanceSlot] == 0))
    {
        CPanelData::mpSwitchSprite->draw(xpos, ypos, 0);
    }
}

// The HUD shows whole multipliers. TotalScore uses half steps after trick 14.
static char HalfMultiplierFormat[] = " x%d.5";

/** Convert the HUD half-step count to the whole multiplier shown on screen. */
static inline void Panel_FormatMultiplier(char (&buffer)[15], int halfSteps)
{
    sprintf(buffer, " x%d", halfSteps >> 1);
}

/**
 * Draws the score and multiplier for the active trick chain, then refreshes
 * the trick message when the skater's spin count changes.
 *
 * While the skater is bailing, or the falling text effect is attached, the
 * last held score is shown instead.  Nothing is done when the score display
 * option is off, and the text is not drawn during replay playback.
 *
 * Address:   0x80065438
 * DisplayHolding(CBruce *, unsigned short, unsigned short)
 *
 * @param pBruce  Skater whose held trick is displayed.
 * @param xpos    Screen X of the score text.
 * @param ypos    Screen Y of the score text.
 */
void DisplayHolding(CBruce *pBruce, unsigned short xpos, unsigned short ypos)
{
    unsigned int HoldingScore = 0;
    int Mult = 0;
    int bailing;
    int DoDisplay = (GVInfo1.VideoMode != 2);

    if (GCareer.Options.ScoreDisplayEnabled != 0)
    {
        if (pBruce->mPanelData.mTQStack > 0)
        {
            Mult = pBruce->mPanelData.mTQStack << 1;
            HoldingScore = pBruce->mPanelData.TotalTrickScore();
        }
        if (pBruce->mPanelData.mLandedTotal != 0)
        {
            HoldingScore = pBruce->mPanelData.mLandedTotal;
        }

        bailing = 0;
        if (pBruce->mPanelData.mBailFlag != 0)
        {
            bailing = 1;
        }
        else if (pBruce->mPanelData.mpTextEffect ==
                 &pBruce->mPanelData.mFallingTextEffect)
        {
            bailing = 1;
        }

        if (HoldingScore != 0 || bailing != 0)
        {
            char score[15];
            sprintf(score, "%ld",
                    bailing != 0
                        ? LastHoldingScore
                        : HoldingScore);
            pBruce->mPanelData.mTrickFont.setRGB(
                128, 128, 128);
            GraffitiColor(pBruce);
            if (Mult >= 3)
                pBruce->mPanelData.mTrickFont.JustX = 2;
            else
                pBruce->mPanelData.mTrickFont.JustX = 1;
            if (DoDisplay != 0)
            {
                pBruce->mPanelData.mFallingTextEffect.bind(
                    &pBruce->mPanelData.mTrickFont);
                pBruce->mPanelData.mTrickFont.Scale = 0x1000;
                pBruce->mPanelData.mTrickFont.draw(
                    xpos, ypos, score, 0);
                pBruce->mPanelData.mFallingTextEffect.unbind(
                    &pBruce->mPanelData.mTrickFont);
            }
            if (pBruce->mPanelData.mHoldingTankFlashTimer > 0)
            {
                --pBruce->mPanelData.mHoldingTankFlashTimer;
            }
            if (Mult >= 3)
            {
                char mult[15];
                Panel_FormatMultiplier(mult, Mult);
                pBruce->mPanelData.mTrickFont.setRGB(
                    128, 128, 128);
                GraffitiColor(pBruce);
                pBruce->mPanelData.mTrickFont.JustX = 0;
                if (DoDisplay != 0)
                {
                    pBruce->mPanelData.mFallingTextEffect.bind(
                        &pBruce->mPanelData.mTrickFont);
                    pBruce->mPanelData.mTrickFont.Scale = 0x1000;
                    pBruce->mPanelData.mTrickFont.draw(
                        xpos, ypos, mult,
                        0);
                    pBruce->mPanelData.mFallingTextEffect.unbind(
                        &pBruce->mPanelData.mTrickFont);
                }
            }
            if (HoldingScore != 0)
            {
                LastHoldingScore = (HoldingScore * Mult) >> 1;
            }
        }

        if (pBruce->mPanelData.mTQStack != 0)
        {
            if (pBruce->mNum180Spins > pBruce->mPanelData.old_180spins)
            {
                if (pBruce->mPhysicsState != PHYSICS_ON_INVISIBLE ||
                    pBruce->mNum180Spins >= 2)
                {
                    pBruce->mPanelData.TrickMessage();
                    pBruce->mPanelData.old_180spins = pBruce->mNum180Spins;
                }
            }
        }
    }
}

/**
 * Draws the skater's remaining run time as minutes and seconds.
 *
 * The clock is not shown in game mode 2, in game mode 7 while mPlayTime is
 * zero, or during replay playback.  It blinks once fewer than 4 seconds remain
 * in game mode 7 and fewer than 11 seconds otherwise; outside game mode 7 the
 * first skater also hears a countdown beep over the last 10 seconds that
 * repeats more often as time runs out.
 *
 * Address:   0x800656BC
 * DisplayTime(CBruce *, unsigned short, unsigned short)
 *
 * @param pBruce  Skater whose remaining time is shown.
 * @param xpos    Screen X of the clock text.
 * @param ypos    Screen Y of the clock text.
 */
void DisplayTime(CBruce *pBruce, unsigned short xpos, unsigned short ypos)
{
    char time[8];
    int ticks;
    int mins;
    int secs;
    SVideoInfo *VInfo;
    static int Urgent;
    int sub;
    if (GGame != 2 && (GGame != 7 || pBruce->mPlayTime != 0))
    {
        if (pBruce == MechList)
        {
            VInfo = &GVInfo1;
        }
        else
        {
            VInfo = &GVInfo2;
        }
        if (VInfo->VideoMode != 2)
        {
            ticks = pBruce->mPlayTime - XFrames;
            mins = ticks / CBruce::PlayTicksPerMinute;
            secs = (ticks % CBruce::PlayTicksPerMinute) / CBruce::PlayTicksPerSecond;
            if (ticks < 0)
            {
                secs = 0;
                mins = 0;
            }
            {
                sprintf(time, "%ld:%02ld", mins, secs);
                if (GGame == 7)
                {
                    if (mins != 0)
                        goto dt_draw_ot;
                    if (secs >= 4)
                        goto dt_draw_ot;
                    if (Xblanks % 30u < 15u)
                        return;
                dt_draw_ot:
                    pBruce->mPanelData.mTimerFont.draw(
                        xpos, ypos, time,
                        0);
                    return;
                }
                if (mins != 0)
                    goto dt_draw;
                if (secs >= 11)
                    goto dt_draw;
                if (Xblanks % 60u < 30u)
                    goto dt_skip;
            dt_draw:
                pBruce->mPanelData.mTimerFont.draw(
                    xpos, ypos, time, 0);
            dt_skip:
                if (pBruce->mIndex == 0)
                {
                    if (ticks - 1 >= 599u)
                    {
                        Urgent = 600;
                    }
                    else if (ticks < Urgent)
                    {
                        SFX_PlayX(22, 0x2000, 0);
                        sub = Urgent / 10;
                        if (sub < 10)
                            sub = 10;
                        Urgent -= sub;
                    }
                }
            }
        }
    }
}

/**
 * Gives the screen offset of a player's messages for a viewport layout.
 *
 * Layouts 8 and 9, and any unknown value, leave the outputs unchanged.
 *
 * Address:   0x80065944
 * Panel_GetViewportMessOffset(int, short *, short *)
 *
 * @param viewportMode  ViewportMode * 2 plus the player's panel number.
 * @param pOffsetX      Receives the horizontal message offset in pixels.
 * @param pOffsetY      Receives the vertical message offset in pixels.
 */
void Panel_GetViewportMessOffset(int viewportMode, short *pOffsetX, short *pOffsetY)
{
    switch (viewportMode)
    {
    case 0:
    case 1:
        *pOffsetX = 0;
        *pOffsetY = 0;
        break;
    case 4:
        *pOffsetX = 0;
        *pOffsetY = 60;
        break;
    case 6:
        *pOffsetX = 128;
        *pOffsetY = 60;
        break;
    case 2:
        *pOffsetX = 128;
        *pOffsetY = 0;
        break;
    case 5:
        *pOffsetX = 0;
        *pOffsetY = -60;
        break;
    case 7:
        *pOffsetX = -128;
        *pOffsetY = -60;
        break;
    case 3:
        *pOffsetX = -128;
        *pOffsetY = 0;
        break;
    }
}

/**
 * Draws the skater's out-of-bounds message through its text effect, and
 * clears the message once the effect has finished.
 *
 * Nothing is drawn while the game is frozen or paused.  The message is one of
 * four game texts chosen by mOutOfBounds, moved by the offset for the
 * player's viewport.
 *
 * Address:   0x800659CC
 * DisplayOutOfBounds(CBruce *, unsigned short, unsigned short)
 *
 * @param pBruce  Skater whose out-of-bounds message is shown.
 * @param xpos    Screen X of the message before the viewport offset.
 * @param ypos    Screen Y of the message before the viewport offset.
 */
void DisplayOutOfBounds(CBruce *pBruce, unsigned short xpos, unsigned short ypos)
{
    if (GameFrozen == 0 && GamePaused == 0 && pBruce->mPanelData.mOutOfBounds != 0)
    {
        short offsetX;
        short offsetY;
        Panel_GetViewportMessOffset(
            ViewportMode * 2 + pBruce->mPanelData.mPlayerNum,
            &offsetX, &offsetY);
        char *pString;
        switch (pBruce->mPanelData.mOutOfBounds)
        {
        case 1:
            pString = GameText.pOutOfBounds1;
            break;
        case 2:
            pString = GameText.pOutOfBounds2;
            break;
        case 3:
            pString = GameText.pOutOfBounds3;
            break;
        default:
            pString = GameText.pOutOfBounds4;
            break;
        }
        pBruce->mPanelData.mOutOfBoundsText.update();
        pBruce->mPanelData.mOutOfBoundsText.bind(
            &pBruce->mPanelData.mTrickFont);
        pBruce->mPanelData.mTrickFont.Scale = 0x1000;
        pBruce->mPanelData.mTrickFont.draw(
            xpos + offsetX,
            ypos + offsetY, pString, 0);
        pBruce->mPanelData.mOutOfBoundsText.unbind(
            &pBruce->mPanelData.mTrickFont);
        if (pBruce->mPanelData.mOutOfBoundsText.handleComplete() != 0)
        {
            pBruce->mPanelData.mOutOfBounds = 0;
        }
    }
}

/**
 * Draws the replay instructions along the bottom of the screen during a replay
 * the player asked for.
 *
 * They are not shown in the self-running demo (DemoTimer zero) or on the
 * end-of-heat replay, judges or ladder screens.
 * Otherwise they appear for the first 90 frames of the replay while
 * ReplayHighlight is 0, and throughout while it is 1.
 *
 * Address:   0x80065B3C
 * Panel_ReplayInstructions(void)
 */
void Panel_ReplayInstructions(void)
{
    SVideoInfo *info = &GVInfo1;
    if (info->VideoMode == 2 && DemoTimer != 0)
    {
        int status = Status;
        if (status == 20)
            return;
        if (status == 22)
            return;
        if (status == 21)
            return;
        int phase = info->ReplayHighlight;
        if (phase != 0)
            goto check_phase;
        if (info->NumFrames - info->FramesLeft <
            90u)
            goto draw;
    check_phase:
        if (phase != 1)
            return;
    draw:
        Mess_SetRGB(128, 128, 128, 0);
        Mess_SetScale(188);
        Mess_SetTextJustify(0);
        int width = 256;
        int y = 220;
        int width_last = 256;
        Mess_DrawPanelText(width, y, GameText.pReplayInstructions,
                           0, 0, width_last);
    }
}

/**
 * Returns the spin count to show beside a queued trick: the whole run's spins
 * for the trick that begins a spin run, and zero for every other trick.
 *
 * A spin run ends at an entry whose lock state is 1.  An entry with lock state
 * 2 never shows spins.
 *
 * Address:   0x80065C1C
 * CPanelData::TQ_SpinDisplay(int)
 *
 * @param i  Trick-queue index to examine.
 * @return The run's total half-turns, or zero when this entry does not begin
 *         the run.
 */
int CPanelData::TQ_SpinDisplay(int i)
{
    int result;
    if (mTQ[i].locked == 2)
    {
        result = 0;
    }
    else
    {
        int first = i;
        while (first > 0 && mTQ[first - 1].locked != 1)
            --first;

        result = first == i ? TQ_SpinMultiplier(first) : 0;
    }
    return result;
}

/**
 * Totals spin values from the first trick in a run through its locked endpoint.
 *
 * Address:   0x80065CB4
 * CPanelData::TQ_SpinMultiplier(int)
 *
 * @param i  Any trick-queue index within the run.
 * @return The run's total spin, in half-turns.
 */
int CPanelData::TQ_SpinMultiplier(int i)
{
    int first = i;
    while (first > 0 && mTQ[first - 1].locked != 1)
        --first;

    int spins = 0;
    while (first < mTQStack && mTQ[first].locked != 1)
    {
        spins += mTQ[first].spins;
        ++first;
    }

    if (first < mTQStack)
        spins += mTQ[first].spins;

    return spins;
}

/**
 * Applies repeat depreciation and spin multipliers to every queued
 * trick, then applies the active perfect/sloppy score modifier.
 *
 * Address:   0x80065D80
 * CPanelData::TotalTrickScore(void)
 *
 * @return The adjusted score for the current trick queue.
 */
int CPanelData::TotalTrickScore()
{
    int score;
    {
        int i = 0;
        score = 0;

        if (mTQStack > 0)
        {
            do
            {
                int count = mTQ[i].count;
                if (mTQ[i].depreciate == 0)
                    count = 1;
                --count;
                if (count > 4)
                    count = 4;

                int trickScore = mTQ[i].point_value;
                int depreciation = Depreciation_Values[count];
                int updatedScore;
                if (TQ_SpinMultiplier(i) < 6)
                {
                    updatedScore = score +
                                   ((trickScore *
                                     (Spin_Mult_Values[TQ_SpinMultiplier(i)] + 2)) / 2) *
                                       depreciation / 100;
                }
                else
                {
                    updatedScore = score +
                                   ((trickScore *
                                     (TQ_SpinMultiplier(i) * 4 +
                                      Spin_Mult_Values[5] - 18)) / 2) *
                                       depreciation / 100;
                }
                score = updatedScore;

                ++i;
            } while (i < mTQStack);
        }
    }

    if (mpBruce->mPerfectLanding != 0)
    {
        score = score * 150 / 100;
    }
    if (mpBruce->mSloppyLanding != 0)
    {
        score = score * 75 / 100;
    }
    return score;
}

/**
 * Calculates the current trick-chain score including its combo multiplier.
 *
 * The multiplier is the number of queued tricks up to 14; each trick beyond
 * that adds one half.
 *
 * Address:   0x80065FB4
 * CPanelData::TotalScore(void)
 *
 * @return TotalTrickScore() times the combo multiplier.
 */
int CPanelData::TotalScore()
{
    int base = TotalTrickScore();
    int count = mTQStack;
    int result;
    if (count < 15)
    {
        result = base * Num_Mult_Values[count] / 2;
    }
    else
    {
        int extra = count - 14;
        result = base * (Num_Mult_Values[14] + extra) / 2;
    }
    return result;
}

/**
 * Draws the trick-chain message through its active text effect, and hands on
 * from the trick effect to the falling effect, then to none, as each finishes.
 *
 * Nothing is drawn during replay playback, with the score display option off,
 * or when no text effect is active.  The third and second lines, when present,
 * are drawn from ypos upward, and the main line goes above them over the
 * falling effect's bloody frame.
 *
 * Address:   0x80066040
 * CPanelData::DisplayTrick(CBruce *, unsigned short, unsigned short)
 *
 * @param pBruce  Skater the panel belongs to; picks the graffiti colour and
 *                supplies the main trick name.
 * @param xpos    Screen X of the message centre.
 * @param ypos    Screen Y of the lowest line drawn.
 */
void CPanelData::DisplayTrick(CBruce *pBruce, unsigned short xpos,
                              unsigned short ypos)
{
    if ((GVInfo1.VideoMode ^ 2) == 0)
        return;
    if (GCareer.Options.ScoreDisplayEnabled == 0)
        return;
    mTrickFont.setRGB(128, 128, 128);
    GraffitiColor(pBruce);
    mTrickFont.JustX = 1;
    if (mpTextEffect == &mTrickTextEffect)
    {
        mTrickTextEffect.bind(&mTrickFont);
    }
    else
    {
        if (mpTextEffect != &mFallingTextEffect)
            return;
        mFallingTextEffect.bind(&mTrickFont);
    }
    // Draw line 3 if non-empty
    if (mTrickName3[0] != '\0')
    {
        mTrickFont.draw(xpos, ypos, mTrickName3, 0);
        ypos -= mTrickFont.height(mTrickName3) + 5;
    }
    // Draw line 2 if non-empty
    if (mTrickName2[0] != '\0')
    {
        mTrickFont.draw(xpos, ypos, mTrickName2, 0);
        ypos -= mTrickFont.height(mTrickName2) + 5;
    }
    // Main trick text line
    mFallingTextEffect.drawBloodyFrame(
        xpos, ypos, mTrickFont.width(mTrickName));
    mTrickFont.draw(
        xpos, ypos, pBruce->mPanelData.mTrickName, 0);
    // Detach the active effect from the trick font.
    TextEffect *effect = mpTextEffect;
    effect->unbind(&mTrickFont);
    // Check completion
    effect = mpTextEffect;
    if (effect == &mTrickTextEffect)
    {
        int done = mTrickTextEffect.handleComplete();
        if (done != 0)
        {
            mFallingTextEffect.init();
            mBailFlag = 0;
            mFallingTextEffect.setScale(
                mTrickFont.Scale);
            mpTextEffect = &mFallingTextEffect;
        }
    }
    else if (effect == &mFallingTextEffect)
    {
        int done = mFallingTextEffect.handleComplete();
        if (done != 0)
        {
            mpTextEffect = 0;
        }
    }
}

/**
 * Draws the HUD for every active skater using the current viewport
 * layout, with replay, pause, score, timer, and divider handling.
 *
 * Address:   0x80066268
 * Panel_Display(void)
 */
void Panel_Display(void)
{
    if (Cheat_PanelOn != 0)
    {
        CBruce *pBruce = (CBruce *)MechList;
        Panel_ReplayInstructions();
        for (; pBruce != 0; pBruce = (CBruce *)pBruce->mNextItem)
        {
        pBruce->mPanelData.mFallingTextEffect.update();
        pBruce->mPanelData.mTrickTextEffect.update();
        DisplayOutOfBounds(pBruce, 256, 90);
        DisplayTapesSkate();
        if (GamePaused != 0)
        {
            SKATE_Display = 30;
            TAPES_Display = 30;
            return;
        }
        {
            int vm = ViewportMode;
            unsigned short playerNum = pBruce->mPanelData.mPlayerNum;
            unsigned int vpIdx = vm * 2 + playerNum;
            switch (vpIdx)
            {
            case 0:
            case 1:
                pBruce->mPanelData.mTrickFont.SpaceX = 1;
                TrickTips_Display();
                DisplaySwitchness(pBruce, 430, 30);
                DisplayHolding(pBruce, 256, 224);
                pBruce->mPanelData.DisplayTrick(pBruce, 256, 205);
                DisplayScore(pBruce, 25, 45);
                DisplayTime(pBruce, 256, 48);
                break;
            case 2:
                pBruce->mPanelData.mTrickFont.SpaceX = 0;
                DisplaySwitchness(pBruce, 443, 210);
                DisplayHolding(pBruce, 384, 224);
                pBruce->mPanelData.DisplayTrick(pBruce, 384, 205);
                DisplayScore(pBruce, 358, 45);
                break;
            case 4:
                pBruce->mPanelData.mTrickFont.SpaceX = 1;
                DisplaySwitchness(pBruce, 443, 210);
                pBruce->mPanelData.DisplayTrick(pBruce, 256, 205);
                DisplayHolding(pBruce, 256, 224);
                DisplayScore(pBruce, 25, 145);
                DisplayTime(pBruce, 452, 145);
                break;
            case 6:
                pBruce->mPanelData.mTrickFont.SpaceX = 0;
                DisplaySwitchness(pBruce, 55, 150);
                DisplayHolding(pBruce, 128, 234);
                pBruce->mPanelData.DisplayTrick(pBruce, 128, 215);
                DisplayScore(pBruce, 112, 150);
                DisplayTime(pBruce, 55, 145);
                Panel_DrawFlatShadedPoly(256, 0, 256, 120, 30, 30, 30, 1);
                break;
            case 3:
                pBruce->mPanelData.mTrickFont.SpaceX = 0;
                DisplaySwitchness(pBruce, 25, 210);
                DisplayHolding(pBruce, 128, 224);
                pBruce->mPanelData.DisplayTrick(pBruce, 128, 205);
                DisplayScore(pBruce, 25, 45);
                DisplayTime(pBruce, 256, 48);
                break;
            case 5:
                pBruce->mPanelData.mTrickFont.SpaceX = 1;
                DisplaySwitchness(pBruce, 443, 95);
                pBruce->mPanelData.DisplayTrick(pBruce, 256, 85);
                DisplayHolding(pBruce, 256, 104);
                DisplayScore(pBruce, 25, 35);
                DisplayTime(pBruce, 452, 35);
                break;
            case 7:
                pBruce->mPanelData.mTrickFont.SpaceX = 0;
                DisplaySwitchness(pBruce, 457, 35);
                DisplayHolding(pBruce, 384, 119);
                pBruce->mPanelData.DisplayTrick(pBruce, 384, 98);
                DisplayScore(pBruce, 276, 35);
                DisplayTime(pBruce, 457, 30);
                Panel_DrawFlatShadedPoly(0, 120, 257, 2, 30, 30, 30, 1);
                Panel_DrawFlatShadedPoly(0, 120, 257, 120, 20, 20, 20, 1);
                Panel_DrawFlatShadedPoly(256, 119, 512, 2, 30, 30, 30, 1);
                break;
            case 8:
            case 9:
                break;
            }
        }
        }
    }
}

/**
 * Assigns panel slot 0 to the skater at the head of MechList and
 * slot 1 to any other skater.
 *
 * Address:   0x8006665C
 * Panel_PlayerInit(unsigned short, CBruce *)
 *
 * @param PlayerNum  Player number from the caller; unused, since the slot
 *                   follows MechList order.
 * @param pPlayer    Skater whose panel slot is assigned.
 */
void Panel_PlayerInit(unsigned short PlayerNum, CBruce *pPlayer)
{
    if (pPlayer == MechList)
    {
        pPlayer->mPanelData.mPlayerNum = 0;
    }
    else
    {
        pPlayer->mPanelData.mPlayerNum = 1;
    }
}

/**
 * Clears the last shown spin count and starts recording a replay highlight.
 *
 * Address:   0x80066680
 * Panel_TakeOff(CBruce *)
 *
 * @param pPlayer  Skater leaving the ground.
 */
void Panel_TakeOff(CBruce *pPlayer)
{
    pPlayer->mPanelData.old_180spins = 0;
    Video_HighlightStart(pPlayer);
}

/**
 * Adds points to the active trick and refreshes its message.
 *
 * Address:   0x800666A0
 * Panel_HoldTrick(CBruce *, int)
 *
 * @param pPlayer  Skater holding the trick.
 * @param Points   Points to add to the most recent trick.
 */
void Panel_HoldTrick(CBruce *pPlayer, int Points)
{
    if (pPlayer->mPanelData.mTQStack > 0)
    {
        pPlayer->mPanelData.mTQ[pPlayer->mPanelData.mTQStack - 1].point_value +=
            Points;
        pPlayer->mPanelData.TrickMessageRefresh();
    }
}

/**
 * Forwards the landing to the player's panel state.
 *
 * Address:   0x800666F4
 * Panel_Land(CBruce *)
 *
 * @param pPlayer  Skater who landed.
 */
void Panel_Land(CBruce *pPlayer)
{
    pPlayer->mPanelData.Land();
}

/**
 * Forwards the bail to the player's panel state.
 *
 * Address:   0x80066714
 * Panel_Bail(CBruce *)
 *
 * @param pPlayer  Skater who bailed.
 */
void Panel_Bail(CBruce *pPlayer)
{
    pPlayer->mPanelData.Bail();
}

/**
 * Marks one S-K-A-T-E letter as collected by the first skater and shows the
 * letters; once all five are held, awards the S-K-A-T-E tape.
 *
 * Address:   0x80066734
 * Panel_Letter(int)
 *
 * @param Letter  Zero-based S-K-A-T-E letter index; values of 5 or more only
 *                show the letters.
 * @return One once all five letters are collected; otherwise zero.
 */
int Panel_Letter(int Letter)
{
    SKATE_Display = 40;
    if (Letter < 5u)
    {
        CBruce *player = (CBruce *)MechList;
        player->mPanelData.SKATE[Letter] = true;
    }
    CBruce *p = (CBruce *)MechList;
    if (p->mPanelData.SKATE[0] != true)
        return 0;
    if (p->mPanelData.SKATE[1] != true)
        return 0;
    if (p->mPanelData.SKATE[2] != true)
        return 0;
    if (p->mPanelData.SKATE[3] != true)
        return 0;
    if (p->mPanelData.SKATE[4] != true)
        return 0;
    Panel_Tape(2);
    return 1;
}

/**
 * Awards one of the current level's tapes, shows the tape counter, and
 * announces the tape with a goal message (with a sound for every tape but the
 * S-K-A-T-E one).
 *
 * Address:   0x800667E4
 * Panel_Tape(int)
 *
 * @param Tape  Tape index: 0 high score, 1 five goals, 2 S-K-A-T-E letters,
 *              3 hidden tape, 4 pro score.  Other values are given to the
 *              career without a message.
 */
void Panel_Tape(int Tape)
{
    static char buf[32];

    TAPES_Display = 40;
    Career_GiveTape(GLevel, Tape);
    switch (Tape)
    {
    case 2:
        Mess_Message(GameText.pSKATETape, Messprog_Goal, 1, 0, 0);
        return;
    case 0:
        SFX_PlayX(19, 0x2000, 0);
        Mess_Message(GameText.p20000Tape, Messprog_Goal, 1, 0, 0);
        return;
    case 4:
        SFX_PlayX(19, 0x2000, 0);
        Mess_Message(GameText.p40000Tape, Messprog_Goal, 1, 0, 0);
        return;
    case 1:
        SFX_PlayX(19, 0x2000, 0);
        sprintf(buf, GameText.p5GoalsTape, "spank");
        Mess_Message(buf, Messprog_Goal, 1, 0, 0);
        return;
    case 3:
        SFX_PlayX(159, 0x2000, 0);
        Mess_Message(GameText.pHiddenTape, Messprog_Goal, 1, 0, 0);
        return;
    default:
        return;
    }
}

/**
 * In game mode 1, increments the goal counter; the fifth goal awards
 * Panel_Tape(1), otherwise a goal-count message is shown.
 *
 * Address:   0x80066920
 * Panel_GoalCounter(int)
 *
 * @param N  Goal identifier; unused.
 */
void Panel_GoalCounter(int N)
{
    static char Msg[32];

    if (GGame == 1)
    {
        CBruce *player = (CBruce *)MechList;
        ++player->mPanelData.Goals;
        if (player->mPanelData.Goals == 5)
        {
            player->mPanelData.Goals = 99;
            Panel_Tape(1);
        }
        else
        {
            sprintf(Msg, "%d OF 5 %s", player->mPanelData.Goals, "spank");
            Mess_Message(Msg, Messprog_Zoom, 1, 0, 0);
        }
    }
}

/**
 * Fills in a trick-queue entry with its message, name and points, starts its
 * countdown at 18, and clears its spins and lock state.
 *
 * Address:   0x800669C0
 * CTrick::Set(Message *, char *, int)
 *
 * @param m  Message associated with the trick.
 * @param n  Trick display name.
 * @param p  Base point value.
 */
void CTrick::Set(Message *m, char *n, int p)
{
    message = m;
    name = n;
    point_value = p;
    countdown = 18;
    spins = 0;
    locked = 0;
}

/**
 * Constructs a skater's panel state: clears the score, trick queue,
 * S-K-A-T-E letters and goal count, and sets up the panel's own copies of the
 * timer, score and trick fonts.
 *
 * The score and trick fonts get a two-pixel shadow in a one-player game and a
 * one-pixel shadow otherwise.
 *
 * Address:   0x800669E0
 * CPanelData::CPanelData(CBruce *)
 *
 * @param pBruce  Skater whose score and trick state the panel presents.
 */
CPanelData::CPanelData(CBruce *pBruce)
    : mpBruce(pBruce), mTotalScore(0), mFallingEnabled(0), mOutOfBounds(0)
{
    int i = 0;
    mTQStack = 0;
    prev_xblanks = 0;
    mHoldingTankFlashTimer = 0;
    do
    {
        SKATE[i++] = false;
    } while (i < 5);

    printf("CPanelData::CPanelData() called\n");
    Goals = 0;

    mTimerFont = *FontManager::GetFont("time.fnt");
    mTimerFont.JustX = 1;
    mTimerFont.JustY = 3;
    mTimerFont.setRGB(128, 48, 48);
    mTimerFont.Shadow = true;
    mTimerFont.SpaceX = 4;
    mTimerFont.SpaceY = 0;
    mTimerFont.Scale = 0x1000;
    mTimerFont.CharMap = 1;
    mTimerFont.FixedWidth = 1;

    mScoreFont = *FontManager::GetFont("score.fnt");
    mScoreFont.JustX = 2;
    mScoreFont.JustY = 3;
    mScoreFont.setRGB(128, 128, 128);
    mScoreFont.Shadow = true;
    mScoreFont.SpaceX = 4;
    mScoreFont.SpaceY = 0;
    mScoreFont.Scale = 0x1000;
    mScoreFont.CharMap = 1;
    mScoreFont.ShadowDx = GNumberOfPlayers == 1 ? 2 : 1;
    mScoreFont.ShadowDy = GNumberOfPlayers == 1 ? 2 : 1;

    mTrickFont = *FontManager::GetFont("s2tricks.fnt");
    mTrickFont.JustX = 1;
    mTrickFont.JustY = 3;
    mTrickFont.setRGB(128, 128, 128);
    mTrickFont.Shadow = true;
    mTrickFont.SpaceX = 0;
    mTrickFont.SpaceY = 0;
    mTrickFont.Scale = 0x1000;
    mTrickFont.ShadowDx = GNumberOfPlayers == 1 ? 2 : 1;
    mTrickFont.ShadowDy = GNumberOfPlayers == 1 ? 2 : 1;
    mpTextEffect = 0;
}

/**
 * Rebuilds the three-line trick-chain message from the queued tricks.
 *
 * The newest trick's spins are first brought up to date from the skater if it
 * is still open.  The first line starts with PERFECT or SLOPPY for such a
 * landing, and each trick shows its run's spin in degrees where it begins a
 * spin run.  Lines wrap at 240 or 480 pixels depending on the viewport; a
 * chain that needs more than three lines ends the third with " + ...".
 *
 * Address:   0x80066CA8
 * CPanelData::TrickMessageRefresh(void)
 */
void CPanelData::TrickMessageRefresh()
{
    char *p = this->mTrickName;
    char tbuf[96];
    int lineWidth;
    int steadyScale;
    int currLine;

    currLine = 0;

    this->mTrickName2[0] = 0;
    this->mTrickName3[0] = 0;

    int viewport = ViewportMode * 2 +
                   this->mpBruce->mPanelData.mPlayerNum;
    if (viewport < 2)
    {
        goto width_480;
    }

    lineWidth = 240;
    if (viewport < 4)
        goto width_done;
    if (viewport >= 8)
        goto width_480;

    lineWidth = 480;
    if (viewport < 6)
        goto width_done;
    lineWidth = 240;
    goto width_done;

width_480:
    lineWidth = 480;
width_done:
    steadyScale = 3008;
    if (GNumberOfPlayers >= 2)
        steadyScale = 2368;

    if (this->mTQStack == 0)
    {
        this->mTrickName[0] = 0;
        return;
    }

    int last = this->mTQStack - 1;
    if (this->mTQ[last].locked == 0)
    {
        if (this->mTQ[last].spins !=
            this->mpBruce->mNum180Spins)
        {
            this->mTQ[last].spins =
                this->mpBruce->mNum180Spins;
        }
    }

    if (this->mpBruce->mPerfectLanding != 0)
    {
        if (this->TQ_SpinDisplay(0) != 0)
        {
            sprintf(p, "~PERFECT& %d %s",
                    this->TQ_SpinDisplay(0) * 180,
                    this->mTQ[0].name);
        }
        else
        {
            sprintf(p, "~PERFECT& %s", this->mTQ[0].name);
        }
    }
    else if (this->mpBruce->mSloppyLanding != 0)
    {
        if (this->TQ_SpinDisplay(0) != 0)
        {
            sprintf(p, "|SLOPPY` %d %s",
                    this->TQ_SpinDisplay(0) * 180,
                    this->mTQ[0].name);
        }
        else
        {
            sprintf(p, "|SLOPPY` %s", this->mTQ[0].name);
        }
    }
    else
    {
        if (this->TQ_SpinDisplay(0) != 0)
        {
            sprintf(p, "%d %s",
                    this->TQ_SpinDisplay(0) * 180,
                    this->mTQ[0].name);
        }
        else
        {
            sprintf(p, "%s", this->mTQ[0].name);
        }
    }

    {
        int i = 1;
        this->mTrickFont.Scale = steadyScale;
        if (i < this->mTQStack)
        {
            do
            {
                if (this->TQ_SpinDisplay(i) != 0)
                {
                    sprintf(tbuf, "%s + %d %s", p,
                            this->TQ_SpinDisplay(i) * 180,
                            this->mTQ[i].name);
                }
                else
                {
                    sprintf(tbuf, "%s + %s", p, this->mTQ[i].name);
                }

                if (lineWidth < this->mTrickFont.width(tbuf))
                {
                    ++currLine;
                    if (currLine == 1)
                        p = this->mTrickName2;
                    else if (currLine == 2)
                        p = this->mTrickName3;

                    if (currLine == 3)
                    {
                        sprintf(p, "%s + ...", p);
                        return;
                    }

                    if (this->TQ_SpinDisplay(i) != 0)
                    {
                        sprintf(p, "+ %d %s",
                                this->TQ_SpinDisplay(i) * 180,
                                this->mTQ[i].name);
                    }
                    else
                    {
                        sprintf(p, "+ %s", this->mTQ[i].name);
                    }
                }
                else
                {
                    sprintf(p, tbuf);
                }

                ++i;
            } while (i < this->mTQStack);
        }
    }
}

/**
 * Restarts the trick message: sets mFallingEnabled so a bail can drop the
 * message, stops the falling effect and, when tricks are queued, restarts the
 * trick text effect and rebuilds the message.
 *
 * Address:   0x80067050
 * CPanelData::TrickMessage(void)
 */
void CPanelData::TrickMessage()
{
    mFallingEnabled = 1;
    mFallingTextEffect.disable();
    if (mTQStack != 0)
    {
        mTrickTextEffect.init();
        mpTextEffect = &mTrickTextEffect;
        TrickMessageRefresh();
    }
}

/**
 * Queues a trick, captures spin and stance history, and refreshes
 * the on-screen trick message.
 *
 * The first trick of a chain banks any landed points into the total score.
 * If the previous trick is still open (lock state 0) it takes the skater's
 * spins so far.  The trick's spins and switch stance are added to the
 * skater's history, whose repeat count drives depreciation.  The big-score
 * cheat multiplies the points by ten, and once the queue is full the last
 * entry is reused.
 *
 * Address:   0x800670AC
 * CPanelData::Trick(char *, int, int, int)
 *
 * @param pName   Display name for the queued trick.
 * @param Points  Base point value for the trick.
 * @param Lock    Spin lock state: 0 leaves the spins to be filled in by the
 *                next trick, 1 takes the skater's spins now and ends a spin
 *                run, 2 records a trick that shows no spins.
 * @param Dep     Whether repeat-score depreciation applies.
 */
void CPanelData::Trick(char *pName, int Points, int Lock, int Dep)
{
    if (Cheat_BigScore != 0)
        Points *= 10;

    if (mTQStack == 0)
    {
        mTotalScore += mLandedTotal;
        mLandedTotal = 0;
        mLandedMultiplier = 0;
        mHoldingTankFlashTimer = 0;
    }

    mTQ[mTQStack].Set(0, pName, Points);
    if (mTQStack > 0 && mTQ[mTQStack - 1].locked == 0)
    {
        mTQ[mTQStack - 1].spins = mpBruce->Get180s();
        mpBruce->mNum180Spins = 0;
    }
    else if (Lock != 2)
    {
        if (Lock == 1)
            mpBruce->mNum180Spins = mpBruce->Get180s();
        mTQ[mTQStack].spins = mpBruce->mNum180Spins;
    }

    const int Flipped = (mpBruce->mExtraFlags & CSuper::Mirrored) != 0;
    const bool startsMirrored =
        Stats[mpBruce->mSkaterType].Ability[SkaterStanceSlot] == 0;
    if (Flipped != startsMirrored)
        mTQ[mTQStack].switched = 1;
    else
        mTQ[mTQStack].switched = 0;

    const int spinAndStance =
        mTQ[mTQStack].spins * 2 + mTQ[mTQStack].switched;
    mTQ[mTQStack].count = mpBruce->History_Add(
        mTQ[mTQStack].name, spinAndStance);
    mTQ[mTQStack].locked = Lock;
    mTQ[mTQStack].depreciate = Dep;

    // Once the count reaches 19, the final slot still receives new tricks.
    const int capacity = sizeof(mTQ) / sizeof(mTQ[0]);
    if (mTQStack < capacity - 1)
        ++mTQStack;

    TrickMessage();
}

/**
 * Lands the queued trick chain and ends the replay highlight.
 *
 * A non-empty chain adds its tricks to the landed-trick count and its score to
 * the landed total, replaces the best combo (score, trick count and message
 * lines) if it beats it, empties the queue, and starts the holding-score
 * flash when the score display is on.  In game mode 2 a scoring landing
 * resets the total score to zero.
 *
 * Address:   0x8006733C
 * CPanelData::Land(void)
 */
void CPanelData::Land()
{
    mFallingEnabled = 0;
    if (mTQStack > 0)
    {
        mNumTricksLanded =
            mNumTricksLanded + mTQStack;
        mLandedScore = TotalScore();
        mLandedTotal += mLandedScore;
        if (mBestComboScore < mLandedScore)
        {
            mBestComboScore = mLandedScore;
            mNumTricksInCombo = mTQStack;
            strcpy(mBestComboName, mTrickName);
            strcpy(mBestComboName2, mTrickName2);
            strcpy(mBestComboName3, mTrickName3);
        }
        mTQStack = 0;
        mHoldingTankFlashTimer = 40;
        if (GCareer.Options.ScoreDisplayEnabled == 0)
        {
            mHoldingTankFlashTimer = 0;
        }

        if (GGame == 2 && mLandedScore != 0)
        {
            mTotalScore = 0;
        }
    }
    Video_HighlightEnd(mpBruce, mLandedTotal);
}

/**
 * Counts a bail, ends the replay highlight with the lost chain score, and
 * empties the trick queue.
 *
 * If the trick message could still fall and its effect has not finished, the
 * effect switches to its bail animation and mBailFlag is set.
 *
 * Address:   0x80067430
 * CPanelData::Bail(void)
 */
void CPanelData::Bail()
{
    ++mNumBails;
    Video_HighlightEnd(mpBruce, -TotalScore());
    if (mFallingEnabled != 0)
    {
        mFallingEnabled = 0;
        if (mTrickTextEffect.handleComplete() == 0)
        {
            mTrickTextEffect.Bail();
            mBailFlag = 1;
        }
    }
    mTQStack = 0;
}

/**
 * Picks one of the four out-of-bounds messages at random and restarts its
 * text effect without blood.
 *
 * Address:   0x800674B0
 * CPanelData::OutOfBounds(void)
 */
void CPanelData::OutOfBounds()
{
    mOutOfBounds = Rnd(4) + 1;
    mOutOfBoundsText.init();
    mOutOfBoundsText.SetBloodiness(0);
}

/** Nonzero while the big-score cheat multiplies trick points by ten. */
int Cheat_BigScore = 0;
/** Handle of the in-game message font loaded by Panel_Init. */
int GGameFont = 0;
/** Last held-trick score times its multiplier, shown while the skater bails. */
unsigned int LastHoldingScore = 0;
/** Set once Panel_addPrim has added a primitive. */
bool prim_added = false;
