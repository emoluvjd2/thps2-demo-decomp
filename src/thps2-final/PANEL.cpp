// PANEL.cpp -- In-game HUD panel: score, time, balance and trick displays,
// letter/tape/goal messages, and per-skater trick message state

#include "TYPES.h"
#include "globals.h"
#include "CTRICK.h"
#include "EDITORGLOBAL.h"
#include "MAIN.h"
#include "DB.h"
#include "DBAPI.h"
#include "GPUCODES.h"
#include "FRONT.h"
#include "STATS.h"
#include "MECHLIST.h"
#include "CAREER.h"
#include "FONTTOOLS.h"
#include "MESS.h"
#include "TEXTEFFECTS.h"
#include "SHELLUTILS.h"
#include "TEXTURE.h"
#include "SVIDEOINFO.h"
#include "VIDEOINFO.h"
#include "GLEVEL.h"
#include "DEMOTIMER.h"
#include "SANIMFRAME.h"
#include "IMAGE.h"
#include "CPANELDATA.h"
#include "CBRUCE.h"
#include "PDOUBLEBUFFER.h"
#include "FRONTSTATUS.h"
#include "VIDEO.h"
#include "SFX.h"
#include "TRICKTIPS.h"
#include "LOCALTXT.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "PANEL.h"
#include "PHYSICS.h"
#include "EPHYSICSSTATE.h"
#include "TAG.h"
#include <STDIO.H>
#include <STRINGS.H>
#include "STRLIB.h"

/** Signs for the ways to ride, and for a drop that is too high. */
Sprite2 *CPanelData::mpSwitchSprite = 0;
Sprite2 *CPanelData::mpNollieSprite = 0;
Sprite2 *CPanelData::mpFakieSprite = 0;
Sprite2 *CPanelData::mpWarningSprite = 0;

/** Nothing uses it. */
Sint32 LowMemoryIndicatorTimer = 0;

/** Values a trick goes through as it is repeated. */
enum { MAX_DEP = 5 };

/** Percentage retained as repeated tricks depreciate through a combo. */
Sint32 Depreciation_Values[MAX_DEP] = {100, 75, 50, 25, 10};

/** Sizes of the tables below. */
enum { MAX_SPIN_VALUES = 6, MAX_NUM_VALUES = 15 };

/** What a trick's half turns add to its worth, in halves of the plain trick. */
Sint32 Spin_Mult_Values[MAX_SPIN_VALUES] = {0, 1, 2, 4, 6, 10};

/** The same for any number of half turns: four halves for each one after the fifth. */
#define SPINMULT(n) ((n) < MAX_SPIN_VALUES ? Spin_Mult_Values[n] : Spin_Mult_Values[MAX_SPIN_VALUES - 1] - 20 + (n) * 4)

/** Twice the combo multiplier for a chain of 0 to 14 tricks. */
Sint32 Num_Mult_Values[MAX_NUM_VALUES] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28};

/** The same for a chain of any length: one more for each trick after the fourteenth. */
#define NUMMULT(n) ((n) < MAX_NUM_VALUES ? Num_Mult_Values[n] : Num_Mult_Values[MAX_NUM_VALUES - 1] - 14 + (n))

/**
 * Adds a flat-shaded line between two screen points to the panel ordering
 * table.
 *
 * @param x0     Screen X of the first endpoint.
 * @param y0     Screen Y of the first endpoint.
 * @param x1     Screen X of the second endpoint.
 * @param y1     Screen Y of the second endpoint.
 * @param Color  Line color packed as 0x00BBGGRR.
 */
void Panel_Line(Sint32 x0, Sint32 y0, Sint32 x1, Sint32 y1, Sint32 Color)
{
    LINE_F2 *aline = (LINE_F2 *)pPoly;
    Uint8 *newppoly = (Uint8 *)pPoly + sizeof(LINE_F2);
    if (newppoly > PolyBufferEnd) return;

    pPoly = (Uint32 *)newppoly;

    *(Uint32 *)&aline->r0 = (LineF2Code << 24) + Color;
    aline->tag = (sizeof(*aline) / sizeof(Uint32) - 1) << 24;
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
 * The meter is a vertical line with ticks at its top, center and bottom; the
 * marker is a tick placed Balance * Length / Max pixels from the center.
 *
 * @param Balance      Current signed balance value.
 * @param Max          Maximum balance magnitude used to scale the marker.
 * @param Length       Half-height of the meter.
 * @param x            Screen X of the meter's vertical line.
 * @param y            Screen Y of the meter's center.
 * @param LineColor    Meter color packed as 0x00BBGGRR; the shadow is a
 *                     darkened copy.
 * @param MarkerColor  Current-position marker color packed as 0x00BBGGRR.
 */
void Panel_BalanceUD(Sint32 Balance, Sint32 Max, Sint32 Length, Sint32 x, Sint32 y, Sint32 LineColor, Sint32 MarkerColor)
{
    Sint32 ShadowColor;

    Panel_Line(x, y + Balance * Length / Max, x + 6, y + Balance * Length / Max, MarkerColor);

    // An eighth of each part of the color.
    ShadowColor = (LineColor >> 3) & 0x001F1F1F;
    Panel_Line(x, y - Length, x, y + Length, LineColor);
    Panel_Line(x, y - Length, x + 6, y - Length, LineColor);
    Panel_Line(x, y, x + 6, y, LineColor);
    Panel_Line(x, y + Length, x + 6, y + Length, LineColor);

    Panel_Line(x + 1, y + 1 - Length, x + 1, y + 1 + Length, ShadowColor);
    Panel_Line(x + 1, y + 1 - Length, x + 7, y + 1 - Length, ShadowColor);
    Panel_Line(x + 1, y + 1, x + 7, y + 1, ShadowColor);
    Panel_Line(x + 1, y + 1 + Length, x + 7, y + 1 + Length, ShadowColor);
}

/**
 * Loads the panel's resources: the timer, score and trick fonts, a copy of the
 * trick font for the sign of the self-running demo, the in-game message font,
 * and the sprites.
 */
void Panel_Init(void)
{
    if (GAutoTest)
    {
        DumpAutoTest();
    }
    FontManager::LoadFont("time.fnt");
    FontManager::LoadFont("score.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    GGameFont = Mess_LoadFont("ingame1.fnt", 2, 2, -1);

    Front_DemoFont = *FontManager::GetFont("s2tricks.fnt");
    Front_DemoFont.JustX = JUST_CENTER;
    Front_DemoFont.JustY = JUST_TOP;
    Front_DemoFont.Shadow = true;
    Front_DemoFont.SpaceX = 3;
    Front_DemoFont.SpaceY = 1;
    Front_DemoFont.Scale = NormalTextScale;
    Front_DemoFont.ShadowDx = 2;
    Front_DemoFont.ShadowDy = 2;

    CPanelData::mpSwitchSprite = new Sprite2("s2switch.bmp", 64, 64, 0);
    CPanelData::mpSwitchSprite->removeFromMemory();
    CPanelData::mpNollieSprite = new Sprite2("s2icon8.bmp", 64, 64, 0);
    CPanelData::mpNollieSprite->removeFromMemory();
    CPanelData::mpFakieSprite = new Sprite2("s2icon9.bmp", 64, 64, 0);
    CPanelData::mpFakieSprite->removeFromMemory();
    CPanelData::mpWarningSprite = new Sprite2("s2icon10.bmp", 64, 64, 0);
    CPanelData::mpWarningSprite->removeFromMemory();
    FallingTextEffect::InitSprite();
}

/**
 * Releases the panel's resources: unloads its fonts and the in-game message
 * font, deletes the sprites, and frees the falling-text sprite.
 */
void Panel_Uninit(void)
{
    FontManager::UnloadFont("time.fnt");
    FontManager::UnloadFont("score.fnt");
    FontManager::UnloadFont("s2tricks.fnt");
    Mess_SetCurrentFont(GGameFont);
    Mess_UnloadFont();
    delete CPanelData::mpSwitchSprite;
    CPanelData::mpSwitchSprite = 0;
    delete CPanelData::mpNollieSprite;
    CPanelData::mpNollieSprite = 0;
    delete CPanelData::mpFakieSprite;
    CPanelData::mpFakieSprite = 0;
    delete CPanelData::mpWarningSprite;
    CPanelData::mpWarningSprite = 0;
    FallingTextEffect::FreeSprite();
}

/**
 * Called for the panel once a frame of the game. It is empty: the panel is
 * updated as it is drawn.
 */
void Panel_Update(void)
{
}

/**
 * Allocates a textured quad for one animation frame and adds it to the panel
 * ordering table.
 *
 * The quad takes the frame texture's UV coordinates and a neutral color; its
 * screen position is left for the caller to set.
 *
 * @param pFrame  Animation frame whose texture coordinates the quad uses.
 * @return The new primitive, or null when the primitive buffer is full.
 */
POLY_FT4 *Panel_DrawTexturedPoly(SAnimFrame *pFrame)
{
    POLY_FT4 *apoly = (POLY_FT4 *)pPoly;
    Uint8 *newppoly = (Uint8 *)pPoly + sizeof(POLY_FT4);
    if (newppoly > PolyBufferEnd) return 0;

    pPoly = (Uint32 *)newppoly;

    apoly->tag = (sizeof(*apoly) / sizeof(Uint32) - 1) << 24;
    *(Uint32 *)&apoly->r0 = (PolyFT4Code << 24) | NeutralColor;

    // Copy the texture coordinates, the palette and the texture page.
    Texture *stored = pFrame->pTexture;
    Uint32 foo1 = *(Uint32 *)&stored->u0;
    Uint32 foo2 = *(Uint32 *)&stored->u1;
    Uint32 foo3 = *(Uint32 *)&stored->u2;
    Uint16 foo4 = *(Uint16 *)&stored->u3;
    *(Uint32 *)&apoly->u0 = foo1;
    *(Uint32 *)&apoly->u1 = foo2;
    *(Uint32 *)&apoly->u2 = foo3;
    *(Uint16 *)&apoly->u3 = foo4;

    addPrim(pDoubleBuffer->PanelOT, apoly);
    return apoly;
}

/**
 * Writes horizontally stretched screen coordinates for an animation frame.
 *
 * The frame's width and X offset are scaled from 320 to 512 pixels; its
 * height and Y offset are used as they are.
 *
 * @param x       Screen X of the frame's origin, before its offset.
 * @param y       Screen Y of the frame's origin, before its offset.
 * @param pPol    Quad whose four vertices are written.
 * @param pFrame  Animation frame supplying the size and offset.
 */
void Panel_SetStretchedScreenCoords(Sint32 x, Sint32 y, POLY_FT4 *pPol, SAnimFrame *pFrame)
{
    Sint32 Width = pFrame->Width * SCREENWIDTH / 320;
    Sint32 Height = pFrame->Height;
    Sint32 OffX = pFrame->OffX * SCREENWIDTH / 320;
    Sint32 OffY = pFrame->OffY;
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
POLY_F4 *Panel_DrawFlatShadedPoly(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Uint8 r, Uint8 g, Uint8 b, Sint32 sort)
{
    POLY_F4 *apoly = (POLY_F4 *)pPoly;
    Uint8 *newppoly = (Uint8 *)pPoly + sizeof(POLY_F4);
    if (newppoly > PolyBufferEnd) return 0;

    pPoly = (Uint32 *)newppoly;

    setPolyF4(apoly);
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
 * The parameter names do not fit: the shading runs from left to right.  The
 * "bottom" color is given to the left-hand vertices and the "top" color to
 * the right-hand ones.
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
POLY_G4 *DrawGouraudPoly(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Uint8 rtop, Uint8 gtop, Uint8 btop, Uint8 rbottom, Uint8 gbottom, Uint8 bbottom, Sint32 sort)
{
    POLY_G4 *apoly = (POLY_G4 *)pPoly;
    Uint8 *newppoly = (Uint8 *)pPoly + sizeof(POLY_G4);
    if (newppoly > PolyBufferEnd) return 0;

    pPoly = (Uint32 *)newppoly;

    setPolyG4(apoly);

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

/**
 * How the letters and the tape counter slide in and out: pixels in a frame, and
 * the frames before they are gone in which they leave.
 */
enum { DisplaySlideStep = 4, SlideOutFrames = 10 };

/** Frames the letters are shown after one is taken, and letters and tape counter after the pause menu. */
enum { LettersShownFrames = 40, PauseShownFrames = 30 };

/** Place right of the screen where the letters and the tape counter wait. */
enum { HiddenDisplayX = 532 };

/** Frames left to show the tape counter, and its sliding screen X. */
Sint32 TAPES_Display = 0;
Sint32 TAPES_Pos = HiddenDisplayX;
/** Frames left to show the S-K-A-T-E letters, and their sliding screen X. */
Sint32 SKATE_Display = 0;
Sint32 SKATE_Pos = HiddenDisplayX;

/** Return whether a second skater plays. */
static inline bool TwoSkaters(void)
{
    return MechList->mNextItem != 0;
}

/**
 * Updates and draws the collected S-K-A-T-E letters, then advances the tape
 * counter's slide animation.
 *
 * Only runs with a single skater.  While a display countdown is running, the
 * letters (or the tape counter) slide in from the right edge and slide back
 * out as the countdown ends; the letters are drawn in a flashing color down
 * the right of the screen.  The tape counter only moves; nothing draws it.
 */
void DisplayTapesSkate(void)
{
    if (TwoSkaters()) return;

    CBruce *player = SKATER_FIRST;
    if (SKATE_Display != 0)
    {
        if (SKATE_Pos >= 483)
        {
            if (SKATE_Display > SlideOutFrames) SKATE_Pos -= DisplaySlideStep;
        }
        if (SKATE_Display < SlideOutFrames) SKATE_Pos = 522 - SKATE_Display * DisplaySlideStep;
        --SKATE_Display;
        Mess_SetRGB((Xblanks % 20 * 12) & 0xfc, 100, 100, 0);
        Mess_SetTextJustify(LEFTJUSTIFY);
        Mess_SetScale(255);
        if (player->mPanelData.SKATE[SKATE_LETTER_S])
        {
            Mess_DrawPanelText(SKATE_Pos, 80, "S", 0);
        }
        if (player->mPanelData.SKATE[SKATE_LETTER_K])
        {
            Mess_DrawPanelText(SKATE_Pos, 105, "K", 0);
        }
        if (player->mPanelData.SKATE[SKATE_LETTER_A])
        {
            Mess_DrawPanelText(SKATE_Pos, 130, "A", 0);
        }
        if (player->mPanelData.SKATE[SKATE_LETTER_T])
        {
            Mess_DrawPanelText(SKATE_Pos, 155, "T", 0);
        }
        if (player->mPanelData.SKATE[SKATE_LETTER_E])
        {
            Mess_DrawPanelText(SKATE_Pos, 180, "E", 0);
        }
    }
    if (TAPES_Display != 0)
    {
        if (TAPES_Pos >= 482)
        {
            if (TAPES_Display > SlideOutFrames) TAPES_Pos -= DisplaySlideStep;
        }
        if (TAPES_Display <= SlideOutFrames) TAPES_Pos = 511 - TAPES_Display * DisplaySlideStep;
        --TAPES_Display;
    }
}
/**
 * In graffiti, sets the message color and the skater's trick
 * font to that player's color: blue for the first skater, red for the other.
 *
 * @param pBruce  Skater whose player color is applied.
 */
void GraffitiColor(CBruce *pBruce)
{
    if (GGame == GAME_GRAFFITI)
    {
        if (pBruce->mIndex == 0)
        {
            Mess_SetRGB(80, 80, 128, 0);
            pBruce->mPanelData.mTrickFont.setRGB(80, 80, 128);
        }
        else
        {
            Mess_SetRGB(128, 80, 80, 0);
            pBruce->mPanelData.mTrickFont.setRGB(128, 80, 80);
        }
    }
}

/** mMagicPoints in a game without the special meter. */
enum { NoMagicPoints = -1 };

/** What the fire cheat keeps in the special meter: a quarter of what fills it. */
enum { FireCheatMagicPoints = CBruce::MAGIC_POINTS / 4 };

/** Width of the full special meter. */
enum { MAGIC_LENGTH = 120 };

/** Score above which the count starts again from nothing. */
enum { MaxTotalScore = 0x70000000 };

/**
 * Draws one skater's score panel, meters, and any newly landed points.
 *
 * In graffiti the number of tags stands in place of the score, and landed
 * points are dropped. In Horse only the letters are drawn. During a replay
 * nothing but the letters is drawn, but landed points still go to the total.
 *
 * @param pBruce  Skater whose score state is displayed.
 * @param xpos    Screen X position of the panel.
 * @param ypos    Screen Y position of the panel.
 */
void DisplayScore(CBruce *pBruce, Uint16 xpos, Uint16 ypos)
{
    Sint32 DoDisplay = !Video_Playing();

    if (Career_GetCheat(CHEAT_ALWAYS_SPECIAL))
    {
        pBruce->mMagicTime = CBruce::MAGIC_TIME;
        pBruce->mMagicPoints = FireCheatMagicPoints;
    }

    if (GGame == GAME_HORSE)
    {
        if (!Career_GetCheat(CHEAT_ALWAYS_SPECIAL))
        {
            pBruce->mMagicTime = 0;
            pBruce->mMagicPoints = NoMagicPoints;
        }
        Horse_DisplayWords(&GHorseLetters[0]);
        return;
    }

    if (DoDisplay != 0)
    {
        if (pBruce->mMagicPoints != NoMagicPoints)
        {
            if (pBruce->mMagicTime != 0)
            {
                DrawGouraudPoly(xpos - 1,
                                ypos + 10,
                                pBruce->mMagicTime * MAGIC_LENGTH / CBruce::MAGIC_TIME,
                                3,
                                (Xblanks % 40) * 6,
                                (Xblanks % 40) * 6,
                                50,
                                (Xblanks % 40) * 6,
                                (Xblanks % 40) * 6,
                                50,
                                0);
            }
            else if (pBruce->mMagicPoints != 0)
            {
                DrawGouraudPoly(xpos - 1, ypos + 10, pBruce->mMagicPoints / (CBruce::MAGIC_POINTS / MAGIC_LENGTH), 3, 0, 150, 0, 0, 150, 50, 0);
            }
        }

        Sint32 r = 128;
        Sint32 g = 128;
        Sint32 b = 128;
        OT_entry = 1;
        if (GGame == GAME_GRAFFITI)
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
        pScoreSprite->R = r;
        pScoreSprite->G = g;
        pScoreSprite->B = b;
        pScoreSprite->draw(xpos, ypos - 20, 0);

        if (GGame != GAME_HORSE)
        {
            pBarSprite->R = r;
            pBarSprite->G = g;
            pBarSprite->B = b;
            pBarSprite->draw(xpos - 4, ypos, 0);
        }
    }

    if (GGame != GAME_HORSE && pBruce->mPanelData.mLandedTotal != 0 && pBruce->mPanelData.mHoldingTankFlashTimer == 0)
    {
        Uint32 landed = pBruce->mPanelData.mLandedTotal;
        if (GGame == GAME_GRAFFITI)
        {
            pBruce->mPanelData.mLandedTotal = 0;
        }
        else
        {
            if (landed > 100000)
            {
                pBruce->mPanelData.mLandedTotal = landed - 2500;
                pBruce->mPanelData.mTotalScore += 2500;
            }
            else if (landed > 10000)
            {
                pBruce->mPanelData.mLandedTotal = landed - 1000;
                pBruce->mPanelData.mTotalScore += 1000;
            }
            else if (landed > 1000)
            {
                pBruce->mPanelData.mLandedTotal = landed - 100;
                pBruce->mPanelData.mTotalScore += 100;
            }
            else if (landed > 25)
            {
                pBruce->mPanelData.mLandedTotal = landed - 25;
                pBruce->mPanelData.mTotalScore += 25;
            }
            else
            {
                pBruce->mPanelData.mLandedTotal = 0;
                pBruce->mPanelData.mTotalScore += landed;
            }
            if (pBruce->mPanelData.mTotalScore > MaxTotalScore) pBruce->mPanelData.mTotalScore = 0;
        }
    }

    if (DoDisplay != 0)
    {
        if (GGame == GAME_CAREER && Levels[GLevel].isCompetition == 0) Career_CheckScore();
    }

    if (DoDisplay != 0)
    {
        char score[15];
        pBruce->mPanelData.mScoreFont.setRGB(128, 128, 128);
        Sint32 Value = pBruce->mPanelData.mTotalScore;
        if (GGame == GAME_GRAFFITI)
        {
            Value = pBruce->mTags;
            GraffitiColor(pBruce);
        }
        sprintf(score, "%ld", Value);
        pBruce->mPanelData.mScoreFont.draw(xpos + 125, ypos - 4, score, 0);
    }
}

/**
 * Draws the sign for riding switch, nollie or fakie.
 *
 * The skater rides switch when turned away from the natural stance.  This is
 * not looked at in the air or on an invisible face, nor for StanceDelay after a
 * landing.  Nothing is drawn during a replay.
 *
 * @param pBruce  Skater whose stance is checked.
 * @param xpos    Screen X of the sign.
 * @param ypos    Screen Y of the sign.
 */
void DisplaySwitchness(CBruce *pBruce, Uint16 xpos, Uint16 ypos)
{
    // Time after a landing before the sign shows the new stance, in 60ths of a second.
    enum { StanceDelay = 16 };

    if (Video_Playing()) return;

    Sint32 Flipped = (pBruce->mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0;
    Sint32 Stance = pBruce->mNaturalStance;
    if (pBruce->mPhysicsState != PHYSICS_IN_AIR && pBruce->mPhysicsState != PHYSICS_ON_INVISIBLE && XFrames - pBruce->mLandedTime >= StanceDelay)
    {
        if (Flipped != Stance)
            pBruce->mSwitch = 1;
        else
            pBruce->mSwitch = 0;
    }

    if (pBruce->mNollieState == 0)
    {
        if (pBruce->mSwitch) CPanelData::mpSwitchSprite->draw(xpos, ypos, 0);
    }
    else if (pBruce->mSwitch)
    {
        CPanelData::mpFakieSprite->draw(xpos, ypos, 0);
        // Counts as switch, like 1.
        pBruce->mSwitch = 2;
    }
    else
    {
        CPanelData::mpNollieSprite->draw(xpos, ypos, 0);
    }
}

/**
 * Draws a sign while a skater who jumped from the ground is in the air above a
 * drop higher than he survives, unless a cheat makes gravity weaker.
 *
 * @param pBruce  Skater whose fall is checked.
 * @param xpos    Screen X of the sign.
 * @param ypos    Screen Y of the sign.
 */
void DisplayWarning(CBruce *pBruce, Uint16 xpos, Uint16 ypos)
{
    if (pBruce->mPhysicsState == PHYSICS_IN_AIR && pBruce->mFramePhysicsState == PHYSICS_ON_GROUND && !Career_GetCheat(CHEAT_MOON_PHYSICS) && Cheat_DoubleMoon == 0 &&
        (pBruce->mFallenDist + pBruce->mHeightAboveGround) >> FRACBITS > pBruce->mMaxDrop)
    {
        pDoubleBuffer->PanelOT++;
        CPanelData::mpWarningSprite->draw(xpos, ypos, 0);
        pDoubleBuffer->PanelOT--;
    }
}

/**
 * Draws the score and multiplier for the active trick chain, then refreshes
 * the trick message when the skater's spin count changes.
 *
 * While the skater is bailing, or the falling text effect is attached, the
 * last held score is shown instead.  Nothing is done when the score display
 * option is off, and the text is not drawn during replay playback.
 *
 * By mistake, the multiplier here is too small from the eighth trick on, where
 * it is x7.5 and grows by halves. The points given for the landing are right.
 *
 * @param pBruce  Skater whose held trick is displayed.
 * @param xpos    Screen X of the score text.
 * @param ypos    Screen Y of the score text.
 */
void DisplayHolding(CBruce *pBruce, Uint16 xpos, Uint16 ypos)
{
    Sint32 DoDisplay = !Video_Playing();
    char score[15];
    char mult[15];
    Uint32 HoldingScore = 0;
    Sint32 Mult = 0;

    if (GCareer.Options.ScoreDisplayEnabled != 0)
    {
        if (pBruce->mPanelData.mTQStack > 0)
        {
            Mult = NUMMULT(pBruce->mPanelData.mTQStack * 2) / 2;
            if (pBruce->mPhysicsState == PHYSICS_ON_INVISIBLE && pBruce->mPanelData.TotalSpins() == 1)
            {
                Mult--;
            }
            HoldingScore = pBruce->mPanelData.TotalTrickScore();
        }
        if (pBruce->mPanelData.mLandedTotal != 0)
        {
            HoldingScore = pBruce->mPanelData.mLandedTotal;
        }

        Sint32 bailing = pBruce->mPanelData.mBailFlag != 0 || pBruce->mPanelData.mpTextEffect == &pBruce->mPanelData.mFallingTextEffect;

        if (HoldingScore != 0 || bailing != 0)
        {
            sprintf(score, "%ld", bailing != 0 ? pBruce->mPanelData.mLastHoldingScore : HoldingScore);
            pBruce->mPanelData.mTrickFont.setRGB(128, 128, 128);
            GraffitiColor(pBruce);
            if (Mult >= 3)
                pBruce->mPanelData.mTrickFont.JustX = JUST_RIGHT;
            else
                pBruce->mPanelData.mTrickFont.JustX = JUST_CENTER;
            if (DoDisplay != 0)
            {
                pBruce->mPanelData.mFallingTextEffect.RestoreClipRegion();
                pBruce->mPanelData.mFallingTextEffect.bind(&pBruce->mPanelData.mTrickFont);
                pBruce->mPanelData.mTrickFont.Scale = NormalTextScale;
                pBruce->mPanelData.mTrickFont.draw(xpos, ypos, score, 0);
                pBruce->mPanelData.mFallingTextEffect.unbind(&pBruce->mPanelData.mTrickFont);
                pBruce->mPanelData.mFallingTextEffect.Clip(ViewportMode * 2 + pBruce->mPanelData.mPlayerNum);
            }
            if (pBruce->mPanelData.mHoldingTankFlashTimer > 0)
            {
                --pBruce->mPanelData.mHoldingTankFlashTimer;
            }
            if (Mult >= 3)
            {
                if (Mult & 1)
                    sprintf(mult, " x%d.5", Mult >> 1);
                else
                    sprintf(mult, " x%d", Mult >> 1);
                pBruce->mPanelData.mTrickFont.setRGB(128, 128, 128);
                GraffitiColor(pBruce);
                pBruce->mPanelData.mTrickFont.JustX = JUST_LEFT;
                if (DoDisplay != 0)
                {
                    pBruce->mPanelData.mFallingTextEffect.RestoreClipRegion();
                    pBruce->mPanelData.mFallingTextEffect.bind(&pBruce->mPanelData.mTrickFont);
                    pBruce->mPanelData.mTrickFont.Scale = NormalTextScale;
                    pBruce->mPanelData.mTrickFont.draw(xpos, ypos, mult, 0);
                    pBruce->mPanelData.mFallingTextEffect.unbind(&pBruce->mPanelData.mTrickFont);
                    pBruce->mPanelData.mFallingTextEffect.Clip(ViewportMode * 2 + pBruce->mPanelData.mPlayerNum);
                }
            }
            if (HoldingScore != 0)
            {
                pBruce->mPanelData.mLastHoldingScore = HoldingScore * Mult / 2;
            }
        }

        if (pBruce->mPanelData.mTQStack != 0)
        {
            if (pBruce->mNum180Spins > pBruce->mPanelData.old_180spins)
            {
                pBruce->mPanelData.TrickMessage();
                pBruce->mPanelData.old_180spins = pBruce->mNum180Spins;
            }
        }
    }
}

/** The clock blinks while fewer seconds than these are left. */
enum { HorseBlinkSeconds = 4, BlinkSeconds = 11 };

/** Time left from which the clock is heard. */
enum { BeepTicks = 10 * CBruce::PlayTicksPerSecond };

/**
 * Draws the skater's remaining run time as minutes and seconds.
 *
 * The clock is not shown when skating freely, in Horse while mPlayTime is
 * zero, or during replay playback.  It blinks once fewer than 4 seconds remain
 * in Horse and fewer than 11 seconds otherwise.  In Tag the clock that stands
 * still is smaller and gray.  Outside Horse a beep is heard over the last 10
 * seconds, which repeats more often as time runs out: for the first skater's
 * clock, or in Tag for the clock of the skater who is It.
 *
 * @param pBruce  Skater whose remaining time is shown.
 * @param xpos    Screen X of the clock text.
 * @param ypos    Screen Y of the clock text.
 */
void DisplayTime(CBruce *pBruce, Uint16 xpos, Uint16 ypos)
{
    char time[8];
    static Sint32 Urgent;

    if (GGame == GAME_PRACTICE || GGame == GAME_MULTI_FREE_SKATE) return;
    if (GGame == GAME_HORSE && pBruce->mPlayTime == 0) return;
    if (Video_Playing()) return;

    Sint32 ticks = pBruce->mPlayTime - XFrames;
    Sint32 mins = ticks / CBruce::PlayTicksPerMinute;
    Sint32 secs = (ticks % CBruce::PlayTicksPerMinute) / CBruce::PlayTicksPerSecond;
    if (ticks < 0)
    {
        secs = 0;
        mins = 0;
    }
    sprintf(time, "%ld:%02ld", mins, secs);
    pBruce->mPanelData.mTimerFont.setRGB(128, 48, 48);
    pBruce->mPanelData.mTimerFont.Scale = NormalTextScale;
    if (GGame == GAME_TAG && TagMode == TAG_PLAYING && pBruce != pTag_It)
    {
        pBruce->mPanelData.mTimerFont.setRGB(64, 64, 64);
        pBruce->mPanelData.mTimerFont.Scale = SmallTextScale;
    }

    // The last seconds blink.
    if (GGame == GAME_HORSE)
    {
        if (mins != 0 || secs >= HorseBlinkSeconds || Xblanks % 30 >= 15)
        {
            pBruce->mPanelData.mTimerFont.draw(xpos, ypos, time, 0);
        }
        return;
    }
    if (mins != 0 || secs >= BlinkSeconds || Xblanks % 60 >= 30)
    {
        pBruce->mPanelData.mTimerFont.draw(xpos, ypos, time, 0);
    }

    Sint32 beeps = 0;
    if (GGame == GAME_TAG)
    {
        beeps = pBruce == pTag_It;
    }
    else if (pBruce->mIndex == 0)
    {
        beeps = 1;
    }
    if (beeps)
    {
        if (ticks <= 0 || ticks >= BeepTicks)
        {
            Urgent = BeepTicks;
        }
        else if (ticks < Urgent)
        {
            SFX_PlayX(SND_TIMEOUT, NormalSoundVolume, 0);
            Sint32 sub = Urgent / 10;
            if (sub < 10) sub = 10;
            Urgent -= sub;
        }
    }
}

/**
 * Gives the screen offset of a player's messages for a viewport layout.
 *
 * VIEWPORT_BIG_CORNERS, and any unknown value, leaves the outputs unchanged.
 *
 * @param viewportMode ViewportMode * 2 plus the player's panel number.
 * @param pOffsetX Receives the horizontal message offset in pixels.
 * @param pOffsetY Receives the vertical message offset in pixels.
 */
void Panel_GetViewportMessOffset(Sint32 viewportMode, Sint16 *pOffsetX, Sint16 *pOffsetY)
{
    switch (viewportMode)
    {
    case VIEWPORT_FULL * 2:
    case VIEWPORT_FULL * 2 + 1:
        *pOffsetX = 0;
        *pOffsetY = 0;
        break;
    case VIEWPORT_TOP_BOTTOM * 2:
        *pOffsetX = 0;
        *pOffsetY = 60;
        break;
    case VIEWPORT_CORNERS * 2:
        *pOffsetX = 128;
        *pOffsetY = 60;
        break;
    case VIEWPORT_LEFT_RIGHT * 2:
        *pOffsetX = 128;
        *pOffsetY = 0;
        break;
    case VIEWPORT_TOP_BOTTOM * 2 + 1:
        *pOffsetX = 0;
        *pOffsetY = -60;
        break;
    case VIEWPORT_CORNERS * 2 + 1:
        *pOffsetX = -128;
        *pOffsetY = -60;
        break;
    case VIEWPORT_LEFT_RIGHT * 2 + 1:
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
 * the level's own lines, chosen by mOutOfBounds and moved by the offset for
 * the player's viewport.
 *
 * @param pBruce  Skater whose out-of-bounds message is shown.
 * @param xpos    Screen X of the message before the viewport offset.
 * @param ypos    Screen Y of the message before the viewport offset.
 */
void DisplayOutOfBounds(CBruce *pBruce, Uint16 xpos, Uint16 ypos)
{
    if (GameFrozen == 0 && GamePaused == 0 && pBruce->mPanelData.mOutOfBounds != 0)
    {
        Sint16 offsetX;
        Sint16 offsetY;
        Panel_GetViewportMessOffset(ViewportMode * 2 + pBruce->mPanelData.mPlayerNum, &offsetX, &offsetY);
        Sint32 line = pBruce->mPanelData.mOutOfBounds - 1;
        char *pString = Levels[GLevel].OutOfBoundsText[line];
        pBruce->mPanelData.mOutOfBoundsText.update();
        pBruce->mPanelData.mOutOfBoundsText.RestoreClipRegion();
        pBruce->mPanelData.mOutOfBoundsText.bind(&pBruce->mPanelData.mTrickFont);
        pBruce->mPanelData.mTrickFont.Scale = GNumberOfPlayers > 1 && GGame != GAME_HORSE ? SmallTextScale : NormalTextScale;
        pBruce->mPanelData.mTrickFont.draw(xpos + offsetX, ypos + offsetY, pString, 0);
        pBruce->mPanelData.mOutOfBoundsText.unbind(&pBruce->mPanelData.mTrickFont);
        pBruce->mPanelData.mOutOfBoundsText.Clip(ViewportMode * 2 + pBruce->mPanelData.mPlayerNum);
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
 * They are not shown in the self-running demo, on the video screen or on the
 * screens that end a heat.  Otherwise they appear for the first
 * VIDEO_INSTRUCTIONS_TIME frames of the replay while no highlight is chosen,
 * and throughout the first highlight.
 */
void Panel_ReplayInstructions(void)
{
    enum { VIDEO_INSTRUCTIONS_TIME = 90 };

    if (GVInfo1.VideoMode == VIDEO_PLAYBACK && DemoTimer == 0)
    {
        if (Status == STATUS_ENDHEATREPLAY || Status == STATUS_ENDHEATLADDER || Status == STATUS_ENDHEATJUDGES || Status == STATUS_VIDEOSCREEN) return;
        if ((GVInfo1.ReplayHighlight == 0 && GVInfo1.NumFrames - GVInfo1.FramesLeft < VIDEO_INSTRUCTIONS_TIME) || GVInfo1.ReplayHighlight == ReplayFirstHighlight)
        {
            enum { InstructionScale = 188 };

            Mess_SetRGB(128, 128, 128, 0);
            Mess_SetScale(InstructionScale);
            Mess_SetTextJustify(CENTREJUSTIFY);
            Mess_DrawPanelText(256, 220, GameText.pReplayInstructions2, 0);
            Mess_DrawPanelText(256, 210, GameText.pReplayInstructions1, 0);
        }
    }
}

/**
 * Adds up the half turns of the queued tricks.
 *
 * @return The sum over the whole queue.
 */
Sint32 CPanelData::TotalSpins()
{
    Sint32 Total = 0;
    for (Sint32 i = 0; i < mTQStack; i++)
    {
        Total += mTQ[i].spins;
    }
    return Total;
}

/**
 * Returns the spin count to show beside a queued trick: the whole run's spins
 * for the trick that begins a spin run, and zero for every other trick.
 *
 * A spin run ends at an entry whose lock state is SpinLocked. An entry with
 * SpinNone never shows spins.
 *
 * @param i Trick-queue index to examine.
 * @return The run's total half-turns, or zero when this entry does not begin
 *         the run.
 */
Sint32 CPanelData::TQ_SpinDisplay(Sint32 i)
{
    if (mTQ[i].locked == SpinNone) return 0;

    Sint32 first = i;
    while (first > 0 && mTQ[first - 1].locked != SpinLocked)
        --first;
    return first == i ? TQ_SpinMultiplier(first) : 0;
}

/**
 * Totals spin values from the first trick in a run through its locked endpoint.
 *
 * @param i  Any trick-queue index within the run.
 * @return The run's total spin, in half-turns.
 */
Sint32 CPanelData::TQ_SpinMultiplier(Sint32 i)
{
    Sint32 first = i;
    while (first > 0 && mTQ[first - 1].locked != SpinLocked)
        --first;

    Sint32 spins = 0;
    for (; first < mTQStack && mTQ[first].locked != SpinLocked; ++first)
        spins += mTQ[first].spins;

    if (first < mTQStack) spins += mTQ[first].spins;

    return spins;
}

/**
 * Applies repeat depreciation and spin multipliers to every queued trick. A
 * perfect landing is worth half as much again and a sloppy one a quarter less,
 * if the skater has made a half turn.
 *
 * @return The adjusted score for the current trick queue.
 */
Sint32 CPanelData::TotalTrickScore()
{
    Sint32 score = 0;
    for (Sint32 i = 0; i < mTQStack; i++)
    {
        Sint32 count = mTQ[i].count;
        if (mTQ[i].depreciate == 0) count = 1;
        --count;
        if (count > MAX_DEP - 1) count = MAX_DEP - 1;

        score += mTQ[i].point_value * (SPINMULT(TQ_SpinMultiplier(i)) + 2) / 2 * Depreciation_Values[count] / 100;
    }

    if (mpBruce->mNum180Spins != 0)
    {
        if (mpBruce->mPerfectLanding != 0)
        {
            score = score * 150 / 100;
        }
        if (mpBruce->mSloppyLanding != 0)
        {
            score = score * 75 / 100;
        }
    }
    return score;
}

/**
 * Calculates the current trick-chain score including its combo multiplier.
 *
 * The multiplier is the number of queued tricks up to 14; each trick beyond
 * that adds one half.
 *
 * @return TotalTrickScore() times the combo multiplier.
 */
Sint32 CPanelData::TotalScore()
{
    return TotalTrickScore() * NUMMULT(mTQStack) / 2;
}

/**
 * Draws the trick-chain message through its active text effect, and hands on
 * from the trick effect to the falling effect after a bail, then to none, as
 * each finishes.
 *
 * Nothing is drawn during replay playback, with the score display option off,
 * or when no text effect is active.  The third and second lines, when present,
 * are drawn from ypos upward, and the main line goes above them.
 *
 * @param pBruce  Skater the panel belongs to; picks the graffiti color.
 * @param xpos    Screen X of the message center.
 * @param ypos    Screen Y of the lowest line drawn.
 */
void CPanelData::DisplayTrick(CBruce *pBruce, Uint16 xpos, Uint16 ypos)
{
    Sint32 DoDisplay = !Video_Playing();
    if (!DoDisplay || GCareer.Options.ScoreDisplayEnabled == 0) return;
    mTrickFont.setRGB(128, 128, 128);
    GraffitiColor(pBruce);
    mTrickFont.JustX = JUST_CENTER;
    mFallingTextEffect.RestoreClipRegion();
    if (mpTextEffect == &mTrickTextEffect)
    {
        mTrickTextEffect.bind(&mTrickFont);
    }
    else if (mpTextEffect == &mFallingTextEffect)
    {
        mFallingTextEffect.bind(&mTrickFont);
    }
    else
    {
        return;
    }

    Sint32 space = 5;
    if (GNumberOfPlayers > 1 && GGame != GAME_HORSE) space = 3;

    Sint32 i = TrickLines - 1;
    char (*pLines)[MAX_TRICK_NAME] = mTrickName;
    for (; i > 0; i--)
    {
        if (*mTrickName[i] != 0)
        {
            mTrickFont.draw(xpos, ypos, pLines[i], 0);
            ypos -= mTrickFont.height(pLines[i]) + space;
        }
    }
    mFallingTextEffect.CalculateFade();
    mTrickFont.draw(xpos, ypos, mTrickName[0], 0);

    mpTextEffect->unbind(&mTrickFont);
    if (mpTextEffect == &mTrickTextEffect)
    {
        if (mTrickTextEffect.handleComplete() != 0 && mBailFlag != 0)
        {
            mFallingTextEffect.init();
            if (GNumberOfPlayers > 1 && ViewportMode != VIEWPORT_FULL) mFallingTextEffect.SetBloodiness(0);
            mBailFlag = 0;
            mFallingTextEffect.setScale(mTrickFont.Scale);
            mpTextEffect = &mFallingTextEffect;
        }
    }
    else if (mpTextEffect == &mFallingTextEffect)
    {
        if (mFallingTextEffect.handleComplete() != 0)
        {
            mpTextEffect = 0;
        }
        mFallingTextEffect.Clip(ViewportMode * 2 + pBruce->mPanelData.mPlayerNum);
    }
}

/**
 * Draws the HUD for every active skater using the current viewport
 * layout, with replay, pause, score, timer, and divider handling.
 */
void Panel_Display(void)
{
    if (Cheat_PanelOn == 0) return;

    CBruce *pBruce = SKATER_FIRST;
    Panel_ReplayInstructions();
    Tag_WhosIt();
    for (; pBruce != 0; pBruce = SKATER_NEXT(pBruce))
    {
        pBruce->mPanelData.mFallingTextEffect.update();
        pBruce->mPanelData.mTrickTextEffect.update();
        DisplayOutOfBounds(pBruce, 256, 80);
        DisplayTapesSkate();
        if (GamePaused != 0)
        {
            if (Status == STATUS_PAUSEDMENU)
            {
                SKATE_Display = PauseShownFrames;
                TAPES_Display = PauseShownFrames;
            }
            return;
        }

        switch (ViewportMode * 2 + pBruce->mPanelData.mPlayerNum)
        {
        case VIEWPORT_FULL * 2:
        case VIEWPORT_FULL * 2 + 1:
            TrickTips_Display();
            DisplayWarning(pBruce, 200, 80);
            DisplayHolding(pBruce, 256, 224);
            pBruce->mPanelData.DisplayTrick(pBruce, 256, 205);
            if (GGame != GAME_HORSE)
                DisplaySwitchness(pBruce, 430, 30);
            else
                DisplaySwitchness(pBruce, GHorsePlayer == 0 ? 30 : 443, 205);
            DisplayScore(pBruce, 25, 45);
            DisplayTime(pBruce, 256, 48);
            break;
        case VIEWPORT_LEFT_RIGHT * 2:
            DisplayWarning(pBruce, 336, 80);
            DisplayHolding(pBruce, 384, 224);
            pBruce->mPanelData.DisplayTrick(pBruce, 384, 205);
            DisplaySwitchness(pBruce, 443, 66);
            DisplayScore(pBruce, 358, 45);
            if (GGame == GAME_TAG && TagMode == TAG_PLAYING) DisplayTime(pBruce, 306, 48);
            break;
        case VIEWPORT_TOP_BOTTOM * 2:
            pBruce->mPanelData.DisplayTrick(pBruce, 256, 205);
            DisplaySwitchness(pBruce, 443, 205);
            DisplayWarning(pBruce, 200, 160);
            DisplayHolding(pBruce, 256, 224);
            DisplayScore(pBruce, 25, 145);
            DisplayTime(pBruce, 452, 145);
            break;
        case VIEWPORT_CORNERS * 2:
            DisplayHolding(pBruce, 128, 234);
            DisplayWarning(pBruce, 336, 160);
            pBruce->mPanelData.DisplayTrick(pBruce, 128, 215);
            DisplaySwitchness(pBruce, 55, 150);
            DisplayScore(pBruce, 112, 150);
            DisplayTime(pBruce, 55, 145);
            Panel_DrawFlatShadedPoly(256, 0, 256, 120, 30, 30, 30, 1);
            break;
        case VIEWPORT_LEFT_RIGHT * 2 + 1:
            DisplayHolding(pBruce, 128, 224);
            DisplayWarning(pBruce, 80, 80);
            pBruce->mPanelData.DisplayTrick(pBruce, 128, 205);
            DisplaySwitchness(pBruce, 20, 66);
            DisplayScore(pBruce, 25, 45);
            if (GGame != GAME_TAG || TagMode != TAG_PLAYING)
                DisplayTime(pBruce, 256, 48);
            else
                DisplayTime(pBruce, 201, 48);
            break;
        case VIEWPORT_TOP_BOTTOM * 2 + 1:
            pBruce->mPanelData.DisplayTrick(pBruce, 256, 85);
            DisplaySwitchness(pBruce, 443, 95);
            DisplayHolding(pBruce, 256, 104);
            DisplayWarning(pBruce, 200, 40);
            DisplayScore(pBruce, 25, 35);
            DisplayTime(pBruce, 452, 35);
            break;
        case VIEWPORT_CORNERS * 2 + 1:
            DisplayHolding(pBruce, 384, 119);
            DisplayWarning(pBruce, 80, 40);
            pBruce->mPanelData.DisplayTrick(pBruce, 384, 98);
            DisplaySwitchness(pBruce, 457, 35);
            DisplayScore(pBruce, 276, 35);
            DisplayTime(pBruce, 457, 30);
            Panel_DrawFlatShadedPoly(0, 120, 257, 2, 30, 30, 30, 1);
            Panel_DrawFlatShadedPoly(0, 120, 257, 120, 20, 20, 20, 1);
            Panel_DrawFlatShadedPoly(256, 119, 512, 2, 30, 30, 30, 1);
            break;
        }
    }
}

/**
 * Assigns panel slot 0 to the skater at the head of MechList and
 * slot 1 to any other skater.
 *
 * @param PlayerNum  Player number from the caller; unused, since the slot
 *                   follows MechList order.
 * @param pPlayer    Skater whose panel slot is assigned.
 */
void Panel_PlayerInit(Uint16 PlayerNum, CBruce *pPlayer)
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
 * Clears the last shown spin count, forgets the last gap unless the skater
 * comes from a manual, a rail or a wall, and starts recording a replay
 * highlight.
 *
 * @param pPlayer  Skater leaving the ground.
 */
void Panel_TakeOff(CBruce *pPlayer)
{
    pPlayer->mPanelData.old_180spins = 0;
    if (pPlayer->mManual == 0 && pPlayer->mPhysicsState != PHYSICS_ON_RAIL && pPlayer->mPhysicsState != PHYSICS_IN_WALLRIDE)
    {
        pPlayer->mpTrickGap = 0;
        pPlayer->mpGoalGap = 0;
    }
    Video_HighlightStart(pPlayer);
}

/**
 * Adds points to the active trick and refreshes its message.
 *
 * @param pPlayer  Skater holding the trick.
 * @param Points   Points to add to the most recent trick.
 */
void Panel_HoldTrick(CBruce *pPlayer, Sint32 Points)
{
    if (pPlayer->mPanelData.mTQStack > 0)
    {
        pPlayer->mPanelData.mTQ[pPlayer->mPanelData.mTQStack - 1].point_value += Points;
        pPlayer->mPanelData.TrickMessageRefresh();
    }
}

/**
 * Forwards the landing to the player's panel state.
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
 * @param Letter  Zero-based S-K-A-T-E letter index; values of 5 or more only
 *                show the letters.
 * @return One once all five letters are collected; otherwise zero.
 */
Sint32 Panel_Letter(Sint32 Letter)
{
    SKATE_Display = LettersShownFrames;
    if (Letter >= 0 && Letter < CPanelData::LetterCount) SKATER_FIRST->mPanelData.SKATE[Letter] = true;

    if (SKATER_FIRST->mPanelData.SKATE[SKATE_LETTER_S] == true && SKATER_FIRST->mPanelData.SKATE[SKATE_LETTER_K] == true &&
        SKATER_FIRST->mPanelData.SKATE[SKATE_LETTER_A] == true && SKATER_FIRST->mPanelData.SKATE[SKATE_LETTER_T] == true && SKATER_FIRST->mPanelData.SKATE[SKATE_LETTER_E] == true)
    {
        Career_GiveGoalType(GOAL_LETTERS);
        return 1;
    }
    return 0;
}

/** Number of targets once the goal is given, which no level asks for. */
enum { AllTargetsFound = 99 };

/**
 * In a career, counts one more of the level's targets.  The last one gives the
 * goal; the others are announced.
 *
 * @param N  Goal identifier; unused.
 */
void Panel_GoalCounter(Sint32 N)
{
    static char Msg[32];

    if (GGame == GAME_CAREER)
    {
        Sint32 goal = Career_GoalIndex(GOAL_TARGETS);
        if (goal != -1)
        {
            Sint32 Target = Levels[GLevel].Goal[goal].Number;
            char *pItemName = Levels[GLevel].Goal[goal].pString;
            ++SKATER_FIRST->mPanelData.Goals;
            if (SKATER_FIRST->mPanelData.Goals == Target)
            {
                SKATER_FIRST->mPanelData.Goals = AllTargetsFound;
                Career_GiveGoalType(GOAL_TARGETS);
            }
            else
            {
                sprintf(Msg, "%d OF %d %s", SKATER_FIRST->mPanelData.Goals, Target, pItemName);
                Mess_DeleteMessage(Msg);
                Mess_Message(Msg, Messprog_Zoom, 1, 0, 0);
            }
        }
    }
}

/**
 * Fills in a trick-queue entry with its message, name and points, starts its
 * countdown, which nothing reads, and clears its spins and lock state.
 *
 * @param m  Message associated with the trick.
 * @param n  Trick display name.
 * @param p  Base point value.
 */
void CTrick::Set(Message *m, char *n, Sint32 p)
{
    message = m;
    name = n;
    point_value = p;
    countdown = 18;
    spins = 0;
    locked = SpinOpen;
}

/**
 * Constructs a skater's panel state: clears the score, trick queue,
 * S-K-A-T-E letters and goal count, and sets up the panel's own copies of the
 * timer, score and trick fonts.
 *
 * The shadow of the score is two pixels away in a one-player game and in HORSE,
 * and one pixel otherwise.  The tricks have no shadow.
 *
 * @param pBruce  Skater whose score and trick state the panel presents.
 */
CPanelData::CPanelData(CBruce *pBruce) : mpBruce(pBruce), mTotalScore(0), mFallingEnabled(0), mOutOfBounds(0)
{
    mTQStack = 0;
    prev_xblanks = 0;
    mHoldingTankFlashTimer = 0;
    for (Sint32 i = 0; i < LetterCount; i++)
        SKATE[i] = false;

    Goals = 0;

    mTimerFont = *FontManager::GetFont("time.fnt");
    mTimerFont.JustX = JUST_CENTER;
    mTimerFont.JustY = JUST_BASELINE;
    mTimerFont.setRGB(128, 48, 48);
    mTimerFont.Shadow = true;
    mTimerFont.SpaceX = 4;
    mTimerFont.SpaceY = 0;
    mTimerFont.Scale = NormalTextScale;
    mTimerFont.SetCharMap(Font::CHARMAP_NUMERIC);
    mTimerFont.FixedWidth = 1;

    mScoreFont = *FontManager::GetFont("score.fnt");
    mScoreFont.JustX = JUST_RIGHT;
    mScoreFont.JustY = JUST_BASELINE;
    mScoreFont.setRGB(128, 128, 128);
    mScoreFont.Shadow = true;
    mScoreFont.SpaceX = 4;
    mScoreFont.SpaceY = 0;
    mScoreFont.Scale = NormalTextScale;
    mScoreFont.SetCharMap(Font::CHARMAP_NUMERIC);
    mScoreFont.ShadowDx = GNumberOfPlayers == 1 || GGame == GAME_HORSE ? 2 : 1;
    mScoreFont.ShadowDy = GNumberOfPlayers == 1 || GGame == GAME_HORSE ? 2 : 1;

    mTrickFont = *FontManager::GetFont("s2tricks.fnt");
    mTrickFont.JustX = JUST_CENTER;
    mTrickFont.JustY = JUST_BASELINE;
    mTrickFont.setRGB(128, 128, 128);
    mTrickFont.Shadow = false;
    mTrickFont.SpaceX = 0;
    mTrickFont.SpaceY = 0;
    mTrickFont.Scale = NormalTextScale;
    mpTextEffect = 0;
}

/**
 * Rebuilds the three lines of the trick message from the last trick to the
 * first, filling them from the bottom up.  Tricks that do not fit any more
 * are replaced by an ellipsis.
 *
 * A perfect or sloppy landing is written before the first trick, or on a line
 * of its own where the player's part of the screen is narrow.  The spins of
 * the last trick are brought up to date first unless its spin is locked.
 *
 * Two mistakes: the room for the landing is taken off again for each further
 * trick on the first line, and on the narrow screen a full message leaves
 * currLine at -1, so the landing is written before mTrickName.
 */
void CPanelData::TrickMessageRefresh()
{
    char tbuf[192];
    char Landing[192];
    char Start[192];
    Sint32 lineWidth;
    Sint32 LandingOnLine;

    for (Sint32 i = 0; i < TrickLines; i++)
        mTrickName[i][0] = 0;

    switch (ViewportMode * 2 + mpBruce->mPanelData.mPlayerNum)
    {
    case VIEWPORT_LEFT_RIGHT * 2:
    case VIEWPORT_LEFT_RIGHT * 2 + 1:
    case VIEWPORT_CORNERS * 2:
    case VIEWPORT_CORNERS * 2 + 1:
        lineWidth = 220;
        LandingOnLine = 0;
        break;
    default:
        lineWidth = 480;
        LandingOnLine = 1;
        break;
    }

    Sint32 steadyScale = TRICK_DEFAULT_SIZE;
    if (GNumberOfPlayers > 1 && GGame != GAME_HORSE) steadyScale = TRICK_DEFAULT_SIZE_2P;

    if (mTQStack == 0)
    {
        mTrickName[0][0] = 0;
        return;
    }

    if (mTQ[mTQStack - 1].locked == SpinOpen && mTQ[mTQStack - 1].spins != mpBruce->mNum180Spins)
    {
        if ((mpBruce->mPhysicsState != PHYSICS_ON_INVISIBLE && mpBruce->mOldPhysicsState != PHYSICS_ON_INVISIBLE) || mpBruce->mNum180Spins > 1 || TotalSpins() > 0)
        {
            mTQ[mTQStack - 1].spins = mpBruce->mNum180Spins;
        }
    }

    Landing[0] = 0;
    if (mpBruce->mPerfectLanding != 0)
        sprintf(Landing, "~%s]", GameText.pPerfect);
    else if (mpBruce->mSloppyLanding != 0)
        sprintf(Landing, "|%s]", GameText.pSloppy);

    Sint32 currLine = TrickLines - 1;
    char *p = mTrickName[TrickLines - 1];
    mTrickFont.Scale = steadyScale;
    for (Sint32 i = mTQStack - 1; i >= 0; i--)
    {
        if (TQ_SpinDisplay(i) != 0)
            sprintf(tbuf, "%d %s", TQ_SpinDisplay(i) * 180, mTQ[i].name);
        else
            sprintf(tbuf, "%s", mTQ[i].name);
        if (i != mTQStack - 1)
        {
            strcat(tbuf, " + ");
            strcat(tbuf, p);
        }

        if (Landing[0] != 0 && (currLine == 0 || i == 0) && LandingOnLine)
        {
            sprintf(Start, "%s ... + ", Landing);
            lineWidth -= mTrickFont.width(Start);
        }

        if (lineWidth < mTrickFont.width(tbuf))
        {
            currLine--;
            if (currLine < !LandingOnLine)
            {
                sprintf(tbuf, "... + %s", p);
                strcpy(p, tbuf);
                currLine = 0;
                break;
            }
            p = mTrickName[currLine];
            if (TQ_SpinDisplay(i) != 0)
                sprintf(p, "%d %s%s", TQ_SpinDisplay(i) * 180, mTQ[i].name, mTQStack > 1 ? " +" : "");
            else
                sprintf(p, "%s%s", mTQ[i].name, mTQStack > 1 ? " +" : "");
        }
        else
        {
            strcpy(p, tbuf);
        }
    }

    if (LandingOnLine)
    {
        if (Landing[0] != 0)
        {
            sprintf(tbuf, "%s %s", Landing, p);
            strcpy(mTrickName[currLine], tbuf);
        }
    }
    else
    {
        currLine--;
        strcpy(mTrickName[currLine], Landing);
    }
}

/**
 * Restarts the trick message: sets mFallingEnabled so a bail can drop the
 * message, stops the falling effect and, when tricks are queued, restarts the
 * trick text effect and rebuilds the message.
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
 * Adds a trick to the combo and shows the new message.
 *
 * The oldest trick is dropped once the queue is full.  A trick done switch is
 * worth a fifth more.  The first trick of a combo puts the points still
 * waiting from the last one into the total.
 *
 * @param pName   Name of the trick.
 * @param Points  Points the trick is worth.
 * @param Lock    One of ESpinLock: when the trick's half turns are counted.
 * @param Dep     Nonzero when repeats lower the trick's worth.
 * @param GapNum  Place of the gap in GapTricks, or -1 for a trick that is no gap.
 */
void CPanelData::Trick(char *pName, Sint32 Points, Sint32 Lock, Sint32 Dep, Sint32 GapNum)
{
    if (mTQStack >= TrickQueueSize)
    {
        for (Sint32 i = 0; i < TrickQueueSize - 1; i++)
            mTQ[i] = mTQ[i + 1];
        mTQStack--;
    }

    if (Cheat_BigScore != 0) Points *= 10;
    if (mpBruce->mSwitch) Points = Points * 120 / 100;

    if (mTQStack == 0)
    {
        mTotalScore += mLandedTotal;
        mLandedTotal = 0;
        mLandedMultiplier = 0;
        mHoldingTankFlashTimer = 0;
    }

    mTQ[mTQStack].Set(0, pName, Points);
    if (mTQStack > 0 && mTQ[mTQStack - 1].locked == SpinOpen)
    {
        mTQ[mTQStack - 1].spins = mpBruce->Get180s();
        mpBruce->mNum180Spins = 0;
    }
    else if (Lock != SpinNone)
    {
        if (Lock == SpinLocked)
        {
            mpBruce->mNum180Spins = mpBruce->Get180s();
            mTQ[mTQStack].spins = mpBruce->mNum180Spins;
        }
    }

    Sint32 Flipped = (mpBruce->mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0;
    if (Flipped != mpBruce->mNaturalStance)
        mTQ[mTQStack].switched = 1;
    else
        mTQ[mTQStack].switched = 0;

    mTQ[mTQStack].count = mpBruce->History_Add(mTQ[mTQStack].name, mTQ[mTQStack].spins * 2 + mTQ[mTQStack].switched);
    mTQ[mTQStack].locked = Lock;
    mTQ[mTQStack].depreciate = Dep;
    mTQ[mTQStack].item = GapNum;
    mTQStack++;

    TrickMessage();
}

/**
 * Adds the landed combo to the points waiting to be counted, keeps it if it
 * is the best so far, and gives the gaps the combo went over.
 *
 * A gap that needs a trick only counts when the level's trick is part of the
 * combo.  When skating freely, every landing that scores sets the total back to
 * zero.
 */
void CPanelData::Land()
{
    // Frames the points stay on the screen before they are counted.
    enum { SCORE_HOLDING_TIME = 40 };

    mBailFlag = 0;
    mFallingEnabled = 0;
    if (mTQStack > 0)
    {
        mNumTricksLanded += mTQStack;
        mLandedScore = TotalScore();
        mLandedTotal += mLandedScore;
        if (mBestComboScore < mLandedScore)
        {
            mBestComboScore = mLandedScore;
            mNumTricksInCombo = mTQStack;
            for (Sint32 i = 0; i < TrickLines; i++)
                strcpy(mBestComboName[i], mTrickName[i]);
        }

        if (mpBruce->mpTrickGap != 0)
        {
            SGoal *pGoal = Levels[GLevel].Goal;
            for (Sint32 i = 0; i < NUMLEVELGOALS; i++, pGoal++)
            {
                if (pGoal->Type == GOAL_TRICK_GAPS) break;
            }
            char *pName = pGoal->pString;
            for (Sint32 j = 0; j < mTQStack; j++)
            {
                if (strstr(mTQ[j].name, pName) != 0)
                {
                    Career_AwardTrickGap(mpBruce->mpTrickGap);
                    break;
                }
            }
        }
        mpBruce->mpTrickGap = 0;
        if (mpBruce->mpGoalGap != 0)
        {
            Career_AwardGoalGap(mpBruce->mpGoalGap);
            mpBruce->mpGoalGap = 0;
        }

        mTQStack = 0;
        mHoldingTankFlashTimer = SCORE_HOLDING_TIME;
        if (GCareer.Options.ScoreDisplayEnabled == 0)
        {
            mHoldingTankFlashTimer = 0;
        }

        if ((GGame == GAME_PRACTICE || GGame == GAME_MULTI_FREE_SKATE) && mLandedScore != 0)
        {
            mTotalScore = 0;
        }
    }
    Video_HighlightEnd(mpBruce, mLandedTotal);
}

/**
 * Counts a bail, lets the trick message fall, and forgets the combo.  Unless
 * skating freely, its tricks no longer count as repeated.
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
    if (GGame != GAME_PRACTICE && GGame != GAME_MULTI_FREE_SKATE)
    {
        for (Sint32 i = 0; i < mTQStack; i++)
            mpBruce->History_Remove(mTQ[i].name, mTQ[i].spins * 2 + mTQ[i].switched);
    }
    mTQStack = 0;
}

/** Nonzero while the big-score cheat multiplies trick points by ten. */
Sint32 Cheat_BigScore = 0;

/** Handle of the in-game message font loaded by Panel_Init. */
Sint32 GGameFont = 0;

/** The score sign and the frame of the special meter. */
Sprite2 *pScoreSprite = 0;
Sprite2 *pBarSprite = 0;
/** The heading of the pause screens. */
Sprite2 *pPausedSprite = 0;
/** Nothing uses it; each skater's panel keeps its own. */
Uint32 LastHoldingScore = 0;

/**
 * Show which player took an item from the other one, in the middle of the
 * player's part of the screen.
 */
void CPanelData::Steal()
{
    Sint16 OffsetX;
    Sint16 OffsetY;

    Panel_GetViewportMessOffset(ViewportMode * 2 + mpBruce->mPanelData.mPlayerNum, &OffsetX, &OffsetY);
    if (mpBruce->mIndex == 0)
        Mess_Message(GameText.pBlueSteals, Messprog_Goal, 0, OffsetX, OffsetY);
    else
        Mess_Message(GameText.pRedSteals, Messprog_Goal, 0, OffsetX, OffsetY);
}

/**
 * Chooses one of the level's lines for a skater who is out of bounds and
 * starts showing it.  With two players, only the first lines are used in the
 * big levels and in the player's own parks.
 */
void CPanelData::OutOfBounds()
{
    Sint32 Count = 0;
    while (Levels[GLevel].OutOfBoundsText[Count] != 0)
        Count++;

    if (GNumberOfPlayers > 1 && GGame != GAME_HORSE)
    {
        if (GLevel == LEVEL_BULLRING || GLevel == LEVEL_SKATE_HEAVEN) Count = 3;
        if (GEditedPark) Count = 4;
    }
    mOutOfBounds = Rnd(Count) + 1;
    mOutOfBoundsText.init();
    mOutOfBoundsText.SetBloodiness(0);
}
