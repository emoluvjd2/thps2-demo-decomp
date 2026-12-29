// FRONTPRE.cpp -- Front-end PRE archive loading and fade presentation.

#include "TYPES.h"
#include "DB.h"
#include "FRONTPRE.h"
#include "FRONTSCREENS.h"
#include "PRE.h"
#include <STDIO.H>
#include "SPOOLER.h"
#include "PDOUBLEBUFFER.h"
#include "PREMGR.h"
#include "IMAGEBASE.h"

/** Frames to wait when there is nothing to load, and the fade: its step, its end and its color. */
enum {
    FrontPreInitialTimeout = 3,
    FrontPreFadeStep = 8,
    FrontPreMaximumFade = 255,
    FrontPreRedFadeDivisor = 8,
    FrontPreGreenFadeDivisor = 4,
};

/** A screen, one of EWhichScreen, and the PRE archive it needs. */
typedef struct _FrontPreInfo {
    Sint32 whichScreen;
    char *pFileName;
} FrontPreInfo;

/** The screens that need a PRE archive, terminated by an empty record. */
FrontPreInfo preInfo[] = {
    {SKATER_SELECT, "player.pre"},
    {0, 0},
};

/** Make a loader that has nothing to load and is done after a few frames. */
FrontPreLoader::FrontPreLoader()
{
    mActive = 0;
    mTimeout = FrontPreInitialTimeout;
    mFade = 0;
}

/** Nothing to free. */
FrontPreLoader::~FrontPreLoader()
{
}

/**
 * Queue the PRE archive associated with a front-end screen.
 *
 * @param whichScreen Front-end screen whose PRE archive should be loaded.
 * @return 1 when a request is already active or was queued; 0 is meant for a
 *         screen without an archive.
 */
Sint32 FrontPreLoader::BeginLoad(Sint32 whichScreen)
{
    if (mActive != 0)
        return 1;

    // The loop looks for an empty name, but the table ends with none at all, so a
    // screen that is not in the table runs past the end: a mistake of the original.
    // Only SKATER_SELECT is ever asked for.
    FrontPreInfo *pInfo = preInfo;
    while (*pInfo->pFileName != '\0')
    {
        if (whichScreen == pInfo->whichScreen)
            break;
        pInfo++;
    }

    if (pInfo->pFileName == 0)
        return 0;

    mActive = 1;
    sprintf(mFileName, "%s", pInfo->pFileName);

    Spooler::SpoolMgr->Reset();
    mSpoolID = Spooler::SpoolMgr->AddFile(mFileName, 0);
    Spooler::SpoolMgr->Spooool();

    return 1;
}

/**
 * Advances the front-end PRE spooler.
 *
 * While a load is active, draws the full-screen fade primitive and installs
 * the PRE data once spooling finishes.
 *
 * @return 1 when the inactive timeout expires or the PRE is installed;
 *         otherwise 0.
 */
Sint32 FrontPreLoader::DoneLoading()
{
    Spooler::SpoolMgr->Update();

    if (mActive == 0)
    {
        if (mTimeout > 0)
            mTimeout--;
        return mTimeout == 0;
    }

    POLY_F4 *Poly = (POLY_F4 *)pPoly;
    pPoly += sizeof(*Poly) / sizeof(*pPoly);
    setPolyF4(Poly);

    mFade += FrontPreFadeStep;
    if (mFade > FrontPreMaximumFade)
        mFade = FrontPreMaximumFade;

    setRGB0(Poly, mFade / FrontPreRedFadeDivisor,
            mFade / FrontPreGreenFadeDivisor, mFade);
    setXYWH(Poly, 0, 0, SCREENWIDTH, SCREENHEIGHT);

    setSemiTrans(Poly, 1);
    addPrim(pDoubleBuffer->PanelOT, Poly);

    Sint32 tpage = GetTPage(Texture16Bit, TransSubtract, 0, 0);
    DR_MODE *dr = (DR_MODE *)pPoly;
    pPoly += sizeof(*dr) / sizeof(*pPoly);
    SetDrawMode(dr, 0, 1, tpage, 0);

    addPrim(pDoubleBuffer->PanelOT, dr);

    if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID))
    {
        PREMgr->spoolPREData((char *)Spooler::SpoolMgr->GetFile(mSpoolID), mFileName);
        return 1;
    }
    return 0;
}
