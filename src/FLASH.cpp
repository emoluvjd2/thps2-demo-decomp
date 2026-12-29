// FLASH.cpp -- Full-screen color flashes and fades.

#include "TYPES.h"
#include "FLASH.h"
#include "DB.h"
#include "FADEPAGE.h"
#include "MAIN.h"
#include "PDOUBLEBUFFER.h"

/** Fixed-point scale of the colors, and the importance a fade has. */
enum FlashConstants {
    FlashFractionBits = 16,
    FlashMaximumImportance = 255,
    FlashFullIntensity = FlashMaximumImportance << FlashFractionBits
};

/** One in the fixed-point colors. */
static const Uint32 FlashIntensityUnit = 1 << FlashFractionBits;

/** Importance of the present flash; only one at least as important replaces it. */
static Uint8 CurrentImportance = 0;
/** Place of the flash or fade in the panel's ordering table. */
static Sint32 FlashSort = 0;
/** Frames the flash still lasts. */
static Sint32 FlashCountdown = 0;
/** Whether the screen is fading or has faded. */
static Sint32 Fading = 0;
/** Frames until the fade is complete. */
static Sint32 FadeCountdown = 0;

/** Color of the flash or fade and its change per frame, in 16.16 fixed point. */
static Uint32 CurrentR;
static Uint32 CurrentG;
static Uint32 CurrentB;
static Uint32 dR;
static Uint32 dG;
static Uint32 dB;

/**
 * End any flash or fade.
 */
void Flash_Reset(void)
{
    FlashCountdown = 0;
    FadeCountdown = 0;
    Fading = 0;
    CurrentImportance = 0;
}

/**
 * Test whether the fade has finished.
 *
 * @return Nonzero when no fade is under way.
 */
Sint32 Flash_FadeFinished(void)
{
    return FadeCountdown == 0;
}

/**
 * Start a colored flash, unless a more important one is on the screen.
 *
 * @param StartR  Initial red intensity.
 * @param StartG  Initial green intensity.
 * @param StartB  Initial blue intensity.
 * @param Frames  Number of frames over which the flash decays.
 * @param Importance  Priority used to arbitrate overlapping flashes.
 * @param Sort  Panel ordering-table slot used to draw the flash.
 */
void Flash_Screen(
    Uint8 StartR, Uint8 StartG, Uint8 StartB,
    Sint32 Frames, Uint8 Importance, Sint32 Sort)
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
 * Start to fade the screen to black.
 *
 * @param Frames  Number of frames over which the fade grows.
 * @param Sort  Panel ordering-table slot used to draw the fade.
 */
void Flash_Fade(Sint32 Frames, Sint32 Sort)
{
    Fading = 1;
    FadeCountdown = Frames;
    CurrentImportance = FlashMaximumImportance;
    CurrentB = 0;
    CurrentG = 0;
    CurrentR = 0;
    FlashSort = Sort;
    dR = FlashFullIntensity / Frames;
}

/**
 * Advance the flash or fade by one frame.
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
 * Draw the flash or fade over the whole screen: a flash adds its color to the
 * picture, a fade subtracts it.
 */
void Flash_Display(void)
{

    if (FlashCountdown != 0 || Fading != 0)
    {
        Uint32 *OTPos;
        POLY_F4 *aPoly;
        DR_TPAGE *ptpage;
        Uint8 *newppoly;
        aPoly = (POLY_F4 *)pPoly;
        OTPos = &pDoubleBuffer->PanelOT[FlashSort];
        ptpage = (DR_TPAGE *)(aPoly + 1);
        newppoly = (Uint8 *)(ptpage + 1);

        if (newppoly <= PolyBufferEnd)
        {
            pPoly = (Uint32 *)newppoly;
            setPolyF4(aPoly);
            setSemiTrans(aPoly, 1);
            setRGB0(aPoly,
                    CurrentR >> FlashFractionBits,
                    CurrentG >> FlashFractionBits,
                    CurrentB >> FlashFractionBits);
            aPoly->x0 = 0;   aPoly->x1 = SCREENWIDTH;
            aPoly->y0 = 0;   aPoly->y1 = 0;
            aPoly->x2 = 0;   aPoly->x3 = SCREENWIDTH;
            aPoly->y2 = SCREENHEIGHT;
            aPoly->y3 = SCREENHEIGHT;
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
