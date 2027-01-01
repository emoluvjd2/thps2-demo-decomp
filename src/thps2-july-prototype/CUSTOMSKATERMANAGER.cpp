// CUSTOMSKATERMANAGER.cpp -- Loads the parts file of the built skaters, for one of them or for all.

#include "TYPES.h"
#include "CUSTOMSKATER.h"
#include "CREATE.h"
#include "CREATETEXTURESETDATABASE.h"
#include "CAREER.h"
#include "MAIN.h"
#include "FILEIO.h"
#include "FRONTEND2STATE.h"
#include "MEM.h"
#include "PAL.h"
#include "PSXREGION.h"
#include "SPOOL.h"
#include <STDIO.H>

/** Start without skaters and regions. */
CustomSkaterManager::CustomSkaterManager()
{
    mpFile = 0;
    for (Sint32 i = 0; i < CustomSkaterCount; i++)
    {
        mpSkater[i] = 0;
        mRegion[i] = NoRegion;
    }
    mNumSkaters = 0;
}

/** Free the skaters and the parts file; the regions stay. */
CustomSkaterManager::~CustomSkaterManager()
{
    for (Sint32 i = 0; i < CustomSkaterCount; i++)
    {
        if (mpSkater[i]) Create_FreeCustomSkater(mpSkater[i]);
        mpSkater[i] = 0;
    }
    if (mpFile) Mem_Delete(mpFile);
}

/**
 * Load the parts of one built skater into a region of its own.
 *
 * @param slot Which of the player's skaters it is.
 */
void CustomSkaterManager::LoadForEditor(Sint32 slot)
{
    Uint32 *pPSX;
    if (FrontEnd2_SkaterParts)
        pPSX = (Uint32 *)FrontEnd2_SkaterParts;
    else
        pPSX = (Uint32 *)FileIO_OpenLoad("sk2def.psx", BIGHEAP);
    // The automatic test takes every skater as built.
    if (GAutoTest) GCareer.CustomSkaterInfo[slot].IsBuilt = 1;
    printf("Processing psx file %d\n", slot);
    Spool_ModifyChecksums(pPSX, slot);
    mRegion[slot] = Spool_InitRegion();
    PSXRegion[mRegion[slot]].pPSX = pPSX;
    ProcessNewPSX(mRegion[slot]);
    sprintf(PSXRegion[mRegion[slot]].Filename, "sk2def%d", slot);
    FrontEnd2_SkaterParts = 0;
}

/**
 * Build every skater the player has made, each with a copy of the parts.
 *
 * @param unused Never read.
 */
void CustomSkaterManager::LoadForSelection(Sint32 unused)
{
    Uint32 *pPalettes[CustomSkaterCount];

    if (FrontEnd2_SkaterParts)
        mpFile = FrontEnd2_SkaterParts;
    else
        mpFile = FileIO_OpenLoad("sk2def.psx", BIGHEAP);
    for (Sint32 i = 0; i < CustomSkaterCount; i++)
    {
        if (GCareer.CustomSkaterInfo[i].IsBuilt)
            pPalettes[i] = (Uint32 *)Mem_New(MAX_TEXPART * Palette256ColorCount * sizeof(HSV_VALUE), BIGHEAP, 1);
        else
            pPalettes[i] = 0;
    }

    CreateTextureSetDatabase *pDatabase;
    if (FrontEnd2_TextureSetDatabase)
        pDatabase = FrontEnd2_TextureSetDatabase;
    else
        pDatabase = new CreateTextureSetDatabase;

    for (Sint32 i = 0; i < CustomSkaterCount; i++)
    {
        if (GCareer.CustomSkaterInfo[i].IsBuilt)
        {
            Uint32 *pPSX = (Uint32 *)Mem_New(Mem_GetBlockSize(mpFile), BIGHEAP, 1);
            Mem_Copy(pPSX, mpFile, Mem_GetBlockSize(mpFile));
            Spool_ModifyChecksums(pPSX, i);
            mRegion[i] = Spool_InitRegion();
            PSXRegion[mRegion[i]].pPSX = pPSX;
            ProcessNewPSX(mRegion[i]);
            sprintf(PSXRegion[mRegion[i]].Filename, "sk2def%d", i);
            mpSkater[i] = Create_InitCustomSkater(i, 1, pPalettes[i], pDatabase);
        }
    }

    Mem_Delete(mpFile);
    mpFile = 0;
    FrontEnd2_SkaterParts = 0;
    if (!FrontEnd2_TextureSetDatabase) delete pDatabase;
}
