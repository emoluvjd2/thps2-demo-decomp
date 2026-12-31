// SKATERDATACACHE.cpp -- The models of the skaters, loaded in the background for the skater
// selection

#include "PLAYERSELECTPANES.h"
#include "CSUPER.h"
#include "PACK.h"
#include "PAL.h"
#include "PLAYERSELECT_DATA.h"
#include "PSXREGION.h"
#include "RFRONT.h"
#include "SPOOLER.h"
#include <STDIO.H>
#include <STRINGS.H>

/** Bytes to make room for when the model of a skater is loaded. */
static const Sint32 SkaterSize = 0xF400;

/**
 * Start without models.
 */
SkaterDataCache::SkaterDataCache()
{
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        mpModelFile[i] = 0;
    }
    mpElement = 0;
    Reset();
}

/**
 * Delete the models.
 */
SkaterDataCache::~SkaterDataCache()
{
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (mpModelFile[i])
        {
            Mem_Delete(mpModelFile[i]);
            mpModelFile[i] = 0;
        }
    }
    Reset();
}

/**
 * Keep a model for a skater in place of the one before.
 */
void SkaterDataCache::SetSkaterData(Sint32 skaterNum, Uint32 *skaterData)
{
    if (mpModelFile[skaterNum]) Mem_Delete(mpModelFile[skaterNum]);
    mpModelFile[skaterNum] = skaterData;
}

/**
 * Test whether the model of a skater is there. Those built by the player do not
 * come from here.
 */
bool SkaterDataCache::IsSkaterLoaded(Sint32 skaterNum)
{
    return mpModelFile[skaterNum] != 0 || skaterNum == SKATER_CUSTOM;
}

/**
 * Copy the model of a skater into a region, in place of the one there.
 */
void SkaterDataCache::SetPSXRegion(Sint32 regionNum, Sint32 skaterNum)
{
    if (IsSkaterLoaded(skaterNum))
    {
        if (PSXRegion[regionNum].pPSX)
        {
            DecrementTextureUsage(regionNum);
            Spool_RemoveUnusedTextures();
            Pal_RemoveUnusedPalettes();
            Pack_DefragmentFully();
            Mem_Delete(PSXRegion[regionNum].pPSX);
            PSXRegion[regionNum].pPSX = 0;
        }

        Sint32 size = Mem_GetBlockSize(mpModelFile[skaterNum]);
        PSXRegion[regionNum].pPSX = (Uint32 *)Mem_New(size, SMALLHEAP, 1);
        Mem_Copy(PSXRegion[regionNum].pPSX, mpModelFile[skaterNum], size);
        ProcessNewPSX(regionNum);
    }
}

/**
 * Find the place of each part of a skater's model among the parts of the
 * animations, by name.
 */
void SkaterDataCache::CalculateAnimOrder(Sint32 skaterNum, char **ppAnimHierarchy, Sint32 animPartCount, char **ppModelHierarchy, Sint32 modelPartCount)
{
    for (Sint32 i = 0; i < modelPartCount; i++)
    {
        for (Sint32 j = 0; j < animPartCount; j++)
        {
            if (strcmp(ppModelHierarchy[i], ppAnimHierarchy[j]) == 0)
            {
                mAnimOrder[i][skaterNum] = j;
                break;
            }
        }
    }
}

/**
 * Give a body the order of the parts of a skater.
 */
void SkaterDataCache::PatchAnimOrder(CSuper *pSuper, Sint32 skater)
{
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
        pSuper->SetAnimOrder(i, mAnimOrder[i][skater]);
}

/**
 * Forget the files on their way, take no skater for loaded, and put every skater back
 * in his first costume.
 */
void SkaterDataCache::Reset()
{
    Spooler::SpoolMgr->Reset();
    mPSXSpoolID = NotRequested;
    mPSHSpoolID = NotRequested;
    mBMPSpoolID = NotRequested;

    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        mSkaterLoaded[i] = 0;
        mBMPLoaded[i] = 0;
        mAlternateCostume[i] = 0;
    }
}

/**
 * Take in what has arrived and send for the next files, those of the skater on
 * show first.
 */
void SkaterDataCache::Update(Sint32 skaterNum)
{
    Spooler::SpoolMgr->Update();
    if (still_spooling()) continue_spooling();
    if (!still_spooling()) calculate_next_spool_item(skaterNum);
}

/**
 * Take in the files that have arrived: portrait, model and part names. The body
 * gets the model when it is for the skater on show.
 */
void SkaterDataCache::continue_spooling()
{
    if (mBMPSpoolID != NotRequested && Spooler::SpoolMgr->IsFileLoaded(mBMPSpoolID))
    {
        void *pPicture = Spooler::SpoolMgr->GetFile(mBMPSpoolID);
        mpElement->mpFaceSprite[mSkaterNum] = new Sprite2((Uint8 *)pPicture, 1, 0, 0);
        mpElement->mpFaceSprite[mSkaterNum]->removeFromMemory();
        Mem_Delete(pPicture);
        mBMPSpoolID = NotRequested;
        mBMPLoaded[mSkaterNum] = 1;
    }

    if (mPSXSpoolID != NotRequested && Spooler::SpoolMgr->IsFileLoaded(mPSXSpoolID))
    {
        Uint32 *pModel = (Uint32 *)Spooler::SpoolMgr->GetFile(mPSXSpoolID);
        Spool_StripAnimFile(pModel);
        SetSkaterData(mSkaterNum, pModel);
        if (mSkaterNum == SelectedSkater) mpElement->ShowSkater();
        mPSXSpoolID = NotRequested;
    }

    if (mPSHSpoolID != NotRequested && Spooler::SpoolMgr->IsFileLoaded(mPSHSpoolID))
    {
        char *pHierarchy = (char *)Spooler::SpoolMgr->GetFile(mPSHSpoolID);
        Spool_LoadPSHBuffer(pHierarchy,
                            GetPSXName(mSkaterNum, mAlternateCostume[mSkaterNum]),
                            mpElement->mModelHierInfo[mSkaterNum].PSH_Hierarchy,
                            0,
                            &mpElement->mModelHierInfo[mSkaterNum].mPartCount,
                            MaxPartNames);
        CalculateAnimOrder(mSkaterNum,
                           mpElement->mAnimHierInfo.PSH_Hierarchy,
                           mpElement->mAnimHierInfo.mPartCount,
                           mpElement->mModelHierInfo[mSkaterNum].PSH_Hierarchy,
                           mpElement->mModelHierInfo[mSkaterNum].mPartCount);
        Mem_Delete(pHierarchy);
        mPSHSpoolID = NotRequested;
    }

    if (!still_spooling()) mSkaterLoaded[mSkaterNum] = 1;
}

/**
 * Send for the files of the first skater that is not loaded, starting with the one on
 * show and going on with the nearest to it.
 *
 * A skater built by the player has no model here, only a portrait.
 */
void SkaterDataCache::calculate_next_spool_item(Sint32 skaterNum)
{
    Sint32 order[SkaterStatsCount];
    char filename[32];

    Spooler::OrderHelper(order, SkaterStatsCount, skaterNum);
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        Sint32 nextSkater = order[i];
        if (!mSkaterLoaded[nextSkater])
        {
            if (nextSkater != SKATER_CUSTOM)
            {
                sprintf(filename, "%s.psh", GetPSXName(nextSkater, mAlternateCostume[nextSkater]));
                mPSHSpoolID = Spooler::SpoolMgr->AddFile(filename, 0, SMALLHEAP);
                sprintf(filename, "%s.psx", GetPSXName(nextSkater, mAlternateCostume[nextSkater]));
                mPSXSpoolID = Spooler::SpoolMgr->AddFile(filename, 1, BIGHEAP, SkaterSize);
            }
            mSkaterNum = nextSkater;
            if (!mBMPLoaded[nextSkater]) mBMPSpoolID = Spooler::SpoolMgr->AddFile(Stats[nextSkater].PortraitName, 0, SMALLHEAP);
            break;
        }
    }

    if (still_spooling()) Spooler::SpoolMgr->Spooool();
}

/**
 * Test whether files are on their way.
 */
bool SkaterDataCache::still_spooling()
{
    return mPSXSpoolID != NotRequested || mPSHSpoolID != NotRequested || mBMPSpoolID != NotRequested;
}

/**
 * Set the element that shows what is loaded.
 */
void SkaterDataCache::SetScreenElement(SkaterScreenElement *pScreen)
{
    mpElement = pScreen;
}

/**
 * Give the skater on show the other costume, and throw his model away so that the
 * one of the new costume is loaded.
 */
void SkaterDataCache::UpdateCostume()
{
    mAlternateCostume[SelectedSkater] = !mAlternateCostume[SelectedSkater];
    SetSkaterData(SelectedSkater, 0);

    Spooler::SpoolMgr->Reset();
    mPSXSpoolID = NotRequested;
    mPSHSpoolID = NotRequested;
    mBMPSpoolID = NotRequested;
    mSkaterLoaded[SelectedSkater] = 0;
    SuperMem_CheckForLeaks();
}
