// FLASH.cpp -- Full-screen colour flashes and fades.
// Object: FLASH.CPP, text 0x8002F4EC-0x8002F6A0

#include "FLASH.h"
#include "DB.h"
#include "FADEPAGE.h"
#include "MAIN.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

// Display buffer being built.
#include "PDOUBLEBUFFER.h"

/** Fixed-point color scale and flash priority. */
enum FlashConstants {
    FlashFractionBits = 16,
    FlashMaximumImportance = 255,
    FlashFullIntensity = FlashMaximumImportance << FlashFractionBits
};

// Globals
static unsigned char CurrentImportance = 0;
static int FlashSort = 0;
static int FlashCountdown = 0;
static int Fading = 0;
static int FadeCountdown = 0;

/** Current flash colour and its per-frame colour steps, in 16.16 fixed point. */
static unsigned int CurrentR;
static unsigned int CurrentG;
static unsigned int CurrentB;
static unsigned int dR;
static unsigned int dG;
static unsigned int dB;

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
int Flash_FadeFinished(void)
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
    unsigned char StartR, unsigned char StartG, unsigned char StartB,
    int Frames, unsigned char Importance, int Sort)
{
    if (Importance >= CurrentImportance && Frames != 0)
    {
        dR = ((unsigned int)StartR << FlashFractionBits)
            / Frames;
        dG = ((unsigned int)StartG << FlashFractionBits)
            / Frames;
        dB = ((unsigned int)StartB << FlashFractionBits)
            / Frames;
        CurrentB = StartB << FlashFractionBits;
        CurrentR = StartR << FlashFractionBits;
        CurrentG = StartG << FlashFractionBits;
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
void Flash_Fade(int Frames, int Sort)
{
    int step = FlashFullIntensity / Frames;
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
    unsigned int *OTPos;
    POLY_F4 *aPoly;
    DR_TPAGE *ptpage;
    unsigned char *newppoly;

    if (FlashCountdown != 0 || Fading != 0)
    {
        aPoly = (POLY_F4 *)pPoly;
        OTPos = &pDoubleBuffer->PanelOT[FlashSort];
        newppoly = (unsigned char *)(aPoly + 1)
            + sizeof(DR_TPAGE);
        ptpage = (DR_TPAGE *)(aPoly + 1);

        if (newppoly <= PolyBufferEnd)
        {
            pPoly = (unsigned int *)newppoly;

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
