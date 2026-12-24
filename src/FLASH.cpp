// FLASH.cpp -- Full-screen colour flashes and fades.

#include "TYPES.h"
#include "FLASH.h"
#include "DB.h"
#include "FADEPAGE.h"
#include "MAIN.h"
#include "PLACEMENT.h"

// Display buffer being built.
#include "PDOUBLEBUFFER.h"

/** Fixed-point color scale and flash priority. */
enum FlashConstants {
    FlashFractionBits = 16,
    FlashMaximumImportance = 255,
    FlashFullIntensity = FlashMaximumImportance << FlashFractionBits
};

/** Colour steps use unsigned division even though the frame count is signed. */
static const u32 FlashIntensityUnit = 1 << FlashFractionBits;

/** Current flash priority, panel slot and countdowns. */
static u8 CurrentImportance = 0;
static s32 FlashSort = 0;
static s32 FlashCountdown = 0;
static s32 Fading = 0;
static s32 FadeCountdown = 0;

/** Current flash colour and its per-frame colour steps, in 16.16 fixed point. */
static u32 CurrentR;
static u32 CurrentG;
static u32 CurrentB;
static u32 dR;
static u32 dG;
static u32 dB;

// Functions

/**
 * Clears all active screen-flash and fade state.
 */
void Flash_Reset(void)
{
    FlashCountdown = 0;
    FadeCountdown = 0;
    Fading = 0;
    CurrentImportance = 0;
}

/**
 * Reports whether the active fade has finished.
 *
 * @return Nonzero once the fade countdown reaches zero.
 */
s32 Flash_FadeFinished(void)
{
    return FadeCountdown == 0;
}

/**
 * Starts a colored screen flash when its importance is high enough.
 *
 * @param StartR  Initial red intensity.
 * @param StartG  Initial green intensity.
 * @param StartB  Initial blue intensity.
 * @param Frames  Number of frames over which the flash decays.
 * @param Importance  Priority used to arbitrate overlapping flashes.
 * @param Sort  Panel ordering-table slot used to draw the flash.
 */
void Flash_Screen(
    u8 StartR, u8 StartG, u8 StartB,
    s32 Frames, u8 Importance, s32 Sort)
{
    if (Importance >= CurrentImportance && Frames != 0)
    {
        dR = StartR * FlashIntensityUnit / Frames;
        dG = StartG * FlashIntensityUnit / Frames;
        dB = StartB * FlashIntensityUnit / Frames;
        CurrentB = StartB * FlashIntensityUnit;
        CurrentR = StartR * FlashIntensityUnit;
        CurrentG = StartG * FlashIntensityUnit;
        FlashCountdown = Frames;
        CurrentImportance = Importance;
        FlashSort = Sort;
    }
}

/**
 * Starts a full-intensity screen fade.
 *
 * @param Frames  Number of frames over which the fade grows.
 * @param Sort  Panel ordering-table slot used to draw the fade.
 */
void Flash_Fade(s32 Frames, s32 Sort)
{
    s32 step = FlashFullIntensity / Frames;
    Fading = 1;
    FadeCountdown = Frames;
    CurrentImportance = FlashMaximumImportance;
    CurrentB = 0;
    CurrentG = 0;
    CurrentR = 0;
    FlashSort = Sort;
    dR = step;
}

/**
 * Advances the active flash or fade by one frame.
 */
void Flash_Update(void)
{
    if (Fading != 0)
    {
        if (FadeCountdown != 0)
        {
            FadeCountdown--;
            if (FadeCountdown == 0)
            {
                CurrentB = FlashFullIntensity;
                CurrentG = FlashFullIntensity;
                CurrentR = FlashFullIntensity;
            }
            else
            {
                CurrentR += dR;
                CurrentG += dR;
                CurrentB += dR;
            }
        }

        return;
    }

    if (FlashCountdown != 0)
    {
        FlashCountdown--;
        if (FlashCountdown == 0)
        {
            CurrentImportance = 0;
        }
        else
        {
            CurrentR -= dR;
            CurrentG -= dG;
            CurrentB -= dB;
        }
    }
}

/**
 * Draws the current full-screen flash or fade into the panel ordering table.
 *
 * The primitive buffer stores a semi-transparent flat quad immediately
 * followed by the draw-mode command that selects the blend mode: subtractive
 * for a fade, additive for a flash.
 */
void Flash_Display(void)
{
    u32 *OTPos;
    POLY_F4 *aPoly;
    DR_TPAGE *ptpage;
    u8 *newppoly;

    if (FlashCountdown != 0 || Fading != 0)
    {
        aPoly = (POLY_F4 *)pPoly;
        OTPos = &pDoubleBuffer->PanelOT[FlashSort];
        ptpage = (DR_TPAGE *)(aPoly + 1);
        newppoly = (u8 *)(ptpage + 1);

        if (newppoly <= PolyBufferEnd)
        {
            pPoly = (u32 *)newppoly;
            new (aPoly) POLY_F4;
            new (ptpage) DR_TPAGE;

            setPolyF4(aPoly);
            setSemiTrans(aPoly, 1);
            setRGB0(aPoly,
                    CurrentR >> FlashFractionBits,
                    CurrentG >> FlashFractionBits,
                    CurrentB >> FlashFractionBits);
            aPoly->x0 = 0;   aPoly->x1 = DbScreenWidth;
            aPoly->y0 = 0;   aPoly->y1 = 0;
            aPoly->x2 = 0;   aPoly->x3 = DbScreenWidth;
            aPoly->y2 = DbScreenHeight;
            aPoly->y3 = DbScreenHeight;
            addPrim(OTPos, aPoly);

            ptpage->tag = FadePageTag;
            if (Fading != 0)
                ptpage->code[0] = FadeSubtractiveMode;
            else
                ptpage->code[0] = FlashAdditiveMode;
            addPrim(OTPos, ptpage);
        }
    }
}
