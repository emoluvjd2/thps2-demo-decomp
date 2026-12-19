// Front-end PRE archive loading and fade presentation.

#include "DB.h"
#include "FRONTPRE.h"
#include "PRE.h"
#include <STDIO.H>
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

#include "SPOOLER.h"

// pDoubleBuffer: the display buffer whose panel ordering table receives the fade.
#include "PDOUBLEBUFFER.h"
#include "PREMGR.h"

enum {
    FrontPreInitialTimeout = 3,
    FrontPreFadeStep = 8,
    FrontPreMaximumFade = 255,
    FrontPreRedFadeDivisor = 8,
    FrontPreGreenFadeDivisor = 4,
    FrontPreScreenWidth = 512,
    FrontPreScreenHeight = 240,
};

/** Front-end screen to PRE archive table, terminated by an empty record. */
_FrontPreInfo preInfo[FrontPreInfoCount] = {
    {1, "player.pre"},
    {0, 0},
};

/** Return the front-end screen to PRE archive table. */
static inline _FrontPreInfo *GetFrontPreInfoTable()
{
    return preInfo;
}

/**
 * Initialize an inactive loader with its short front-end timeout.
 */
FrontPreLoader::FrontPreLoader()
{
    mActive = 0;
    mTimeout = FrontPreInitialTimeout;
    mFade = 0;
}

/**
 * Destroy the loader.
 */
FrontPreLoader::~FrontPreLoader()
{
}

/**
 * Queue the PRE archive associated with a front-end screen.
 *
 * @param whichScreen Front-end screen whose PRE archive should be loaded.
 * @return 1 when a request is already active or was queued; 0 when the
 *         selected table record has no filename.
 */
int FrontPreLoader::BeginLoad(int whichScreen)
{
    if (mActive != 0)
    {
        return 1;
    }

    _FrontPreInfo *pInfo = GetFrontPreInfoTable();
    while (*pInfo->pFileName != '\0')
    {
        if (whichScreen == pInfo->whichScreen)
            break;
        pInfo++;
    }

    if (pInfo->pFileName == 0)
    {
        return 0;
    }

    {
        mActive = 1;
        sprintf(mFileName, "%s", pInfo->pFileName);

        Spooler::SpoolMgr->Reset();
        mSpoolID = Spooler::SpoolMgr->AddFile(mFileName, 0);
        Spooler::SpoolMgr->Spooool();
    }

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
int FrontPreLoader::DoneLoading()
{
    POLY_F4 *Poly;
    DR_MODE *dr;

    Spooler::SpoolMgr->Update();

    if (mActive == 0)
    {
        if (mTimeout > 0)
            mTimeout--;
        return mTimeout == 0;
    }

    Poly = (POLY_F4 *)pPoly;
    pPoly = (unsigned int *)(Poly + 1);
    setPolyF4(Poly);

    mFade += FrontPreFadeStep;
    if (mFade > FrontPreMaximumFade)
        mFade = FrontPreMaximumFade;

    setRGB0(Poly, mFade / FrontPreRedFadeDivisor,
            mFade / FrontPreGreenFadeDivisor, mFade);
    setXYWH(Poly, 0, 0, FrontPreScreenWidth, FrontPreScreenHeight);

    setSemiTrans(Poly, 1);
    addPrim(pDoubleBuffer->PanelOT, Poly);

    int tpage = GetTPage(2, 2, 0, 0);
    dr = (DR_MODE *)pPoly;
    pPoly = (unsigned int *)(dr + 1);
    SetDrawMode(dr, 0, 1, tpage, 0);

    addPrim(pDoubleBuffer->PanelOT, dr);

    if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID))
    {
        PREMgr->spoolPREData(
            (char *)Spooler::SpoolMgr->GetFile(mSpoolID),
            mFileName);
        return 1;
    }
    return 0;
}
