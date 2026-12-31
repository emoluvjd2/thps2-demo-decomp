// The skaters made by the player: their parts, textures and colors.

#include "CREATE.h"
#include "CUSTOMSKATER.h"
#include "CREATETEXTURESETDATABASE.h"
#include "CAREER.h"
#include "CBRUCE.h"
#include "CSUPER.h"
#include "FILEIO.h"
#include "FRONTEND2.h"
#include "COLORMENUITEM.h"
#include "GAMEPREFERENCES.h"
#include "IMAGE.h"
#include "M3D.h"
#include "M3DFACE.h"
#include "FRONTEND2STATE.h"
#include "MAIN.h"
#include "MECH.h"
#include "MEM.h"
#include "PACK.h"
#include "PAL.h"
#include "PHYSICS.h"
#include "PLAYERS.h"
#include "PSXFILE.h"
#include "PSXREGION.h"
#include "SMODEL.h"
#include "SPOOL.h"
#include "SPOOLER.h"
#include "STRIPPEDMODEL.h"
#include "STATS.h"
#include "STRLIB.h"
#include "TEXTURE.h"
#include "TRICKDATABASE.h"
#include "UTILS.h"
#include <LIMITS.H>
#include <STDIO.H>
#include <STRINGS.H>

/** Least and greatest weight in percent that the body of a skater can show. */
enum { MinimumWeight = 90, MaximumWeight = 125 };

/** Age of a new skater. */
enum { StartingAge = 18 };

/** CustomSkater::mBoardChecksum before the texture under the board has been found. */
#define NoBoardChecksum 0xFFFFFFFF

/** Place of the letter for long or short pants in the name of a texture of shoes. */
enum { PantsLetter = 4 };

/** A texture with more colors than this at each end of the circle of hues counts as red. */
enum { ManyReds = 32 };

/** The colors to choose from. The first leaves the clothes as they are. */
SSwatchColor Swatches[NUM_SWATCHES] = {
    {0, 127, 127},
    {0, 0, 255},
    {80, 33, 127},
    {0, 0, 102},
    {0, 25, 25},
    {30, 127, 255},
    {20, 127, 127},
    {10, 229, 229},
    {340, 127, 127},
    {340, 127, 102},
    {290, 102, 153},
    {290, 127, 127},
    {290, 153, 102},
    {260, 127, 127},
    {230, 102, 191},
    {230, 127, 127},
    {230, 153, 127},
    {200, 102, 191},
    {200, 127, 127},
    {200, 153, 102},
    {210, 102, 191},
    {210, 127, 127},
    {210, 153, 102},
    {160, 127, 127},
    {90, 102, 191},
    {90, 127, 127},
    {90, 153, 102},
    {60, 191, 255},
    {70, 191, 255},
    {50, 165, 216},
    {25, 165, 216},
    {25, 102, 216},
    {25, 153, 102},
    {110, 127, 127},
    {120, 127, 127},
    {130, 127, 102},
};

// clang-format off
/** The parts of each body group. A null ends a group. */
char *BodyGroups[] = {
    "head", 0,
    "stomach", "chest", "right_bicep", "right_forearm", "right_hand",
    "left_bicep", "left_forearm", "left_hand", 0,
    "pelvis", "left_thigh", "left_shin", "left_shoe",
    "right_thigh", "right_shin", "right_shoe", 0,
    "board", "front_wheel", "back_wheel", 0,
};
// clang-format on

/** A texture whose average hue is set by hand. */
struct SFixedHue
{
    char mName[16];
    Sint32 mHue;
};

/** The textures with a hue set by hand. An empty name ends the list. */
SFixedHue overrideTable[] = {
    {"crpants0.bmp", 235},
    {"kneepad0.bmp", 220},
    {"kneepdb0.bmp", 220},
    {"campant0.bmp", 50},
    {"camshot0.bmp", 50},
    {"sshirta0.bmp", 225},
    {"ssleeve0.bmp", 225},
    {"slngslv0.bmp", 225},
    {"plbshrt0.bmp", 0},
    {"plsslve0.bmp", 0},
    {"", 0},
};

CustomSkaterSpooler CustomSkater::mSpooler;

/**
 * Look up a color. Color 0 gives NoColorChange for all three numbers.
 */
void G_getModifierHSV(Sint32 color, Sint32 *pHue, Sint32 *pSaturation, Sint32 *pValue)
{
    if (color == 0)
    {
        *pHue = NoColorChange;
        *pSaturation = NoColorChange;
        *pValue = NoColorChange;
        return;
    }
    *pHue = Swatches[color].h;
    *pSaturation = Swatches[color].s;
    *pValue = Swatches[color].v;
}

/**
 * List the models of the loaded parts file, with their names, places in the
 * animations and textures. The small models are numbered like the full-size ones.
 */
CustomSkaterPartDatabase::CustomSkaterPartDatabase(Sint32 checksumOffset, Sint32 smallModel)
{
    char name[32];

    for (Sint32 i = 0; i < MaxParts; i++)
        mPartInfoList[i].ChecksumCount = 0;
    mPartCount = 0;
    for (Sint32 i = 0; i < NUM_BODY_GROUPS; i++)
        mGroupCount[i] = 0;

    sprintf(name, "sk2def%d", checksumOffset);
    mSourceRegion = Spool_FindRegion(name);
    BuildPartNameTable("sk2def");
    if (smallModel)
    {
        Mem_Copy(mFullGroupName, mGroupInfoList, sizeof(mGroupInfoList));
        Mem_Copy(mNumFullGroups, mGroupCount, sizeof(mGroupCount));
        BuildPartNameTable("sk2def_L");
        use_full_group_indices();
    }
    BuildAnimOrderTable("anims_fe");
    BuildTextureUsageTable(&PSXRegion[mSourceRegion]);
}

/**
 * Let the parts file go.
 */
CustomSkaterPartDatabase::~CustomSkaterPartDatabase()
{
    ClearRegion(mSourceRegion, 1, 0);
    Pack_DefragmentFully();
}

/**
 * Return the group a part of the body belongs to, or -1.
 */
Sint32 CustomSkaterPartDatabase::get_body_group(char *pPartName)
{
    Sint32 group = 0;

    for (char **ppPart = BodyGroups;; ppPart++)
    {
        if (*ppPart == 0)
        {
            group++;
            if (group >= NUM_BODY_GROUPS) return NotFound;
        }
        else if (strcmp(*ppPart, pPartName) == 0)
        {
            return group;
        }
    }
}

/**
 * Read which part of the body and which model each entry of the parts file is.
 * Models are numbered within their body group in the order they are first named.
 */
void CustomSkaterPartDatabase::BuildPartNameTable(char *pPSHName)
{
    char *partName[MaxParts];
    char *groupName[MaxParts];

    mPartCount = 0;
    for (Sint32 i = 0; i < NUM_BODY_GROUPS; i++)
        mGroupCount[i] = 0;

    char *pBuffer = Spool_LoadPSH(pPSHName, partName, groupName, &mPartCount, MaxParts);
    for (Sint32 i = 0; i < mPartCount; i++)
    {
        strcpy(mPartInfoList[i].PartName, partName[i]);
        Sint32 bodyGroup = get_body_group(mPartInfoList[i].PartName);
        Sint32 index = GetGroupIndex(groupName[i], bodyGroup);
        if (index == NotFound)
        {
            index = mGroupCount[bodyGroup]++;
            strcpy(mGroupInfoList[index][bodyGroup], groupName[i]);
        }
        mPartInfoList[i].BodyGroup = bodyGroup;
        mPartInfoList[i].GroupIndex = index;
    }
    Mem_Delete(pBuffer);
}

/**
 * Return the place of a named model among the full-size ones of its body group, or -1.
 */
Sint32 CustomSkaterPartDatabase::get_full_group_index(char *name, Sint32 bodyGroup)
{
    for (Sint32 i = 0; i < mNumFullGroups[bodyGroup]; i++)
    {
        if (strcmp(mFullGroupName[i][bodyGroup], name) == 0) return i;
    }
    return NotFound;
}

/**
 * Number the small models like the full-size ones of the same name.
 */
void CustomSkaterPartDatabase::use_full_group_indices()
{
    for (Sint32 i = 0; i < mPartCount; i++)
    {
        mPartInfoList[i].GroupIndex = get_full_group_index(mGroupInfoList[mPartInfoList[i].GroupIndex][mPartInfoList[i].BodyGroup], mPartInfoList[i].BodyGroup);
    }
    Mem_Copy(mGroupInfoList, mFullGroupName, sizeof(mGroupInfoList));
}

/**
 * Find the place of each part in the animations.
 */
void CustomSkaterPartDatabase::BuildAnimOrderTable(char *pPSHName)
{
    char *animPart[MaxParts];
    Sint32 numAnimParts = 0;

    char *pBuffer = Spool_LoadPSH(pPSHName, animPart, 0, &numAnimParts, MaxParts);
    for (Sint32 i = 0; i < mPartCount; i++)
    {
        mPartInfoList[i].AnimOrder = NotFound;
        for (Sint32 j = 0; j < numAnimParts; j++)
        {
            if (strstr(animPart[j], mPartInfoList[i].PartName)) mPartInfoList[i].AnimOrder = j;
        }
    }
    Mem_Delete(pBuffer);
}

/**
 * Add the checksum of the texture on each face of a model to a list, once.
 *
 * A texture is the one of a face when it is on the same page, and either has the
 * same texture window or holds the first corner of the face.
 */
void CustomSkaterPartDatabase::build_checksum_list(SPSXRegion *pRegion, SModel *pModel, Uint32 *pChecksumList, Sint32 *pChecksumCount)
{
    Uint32 numModels = PSXFile_ModelCount(pRegion->ppModels);
    Uint32 *pTable = Spool_SkipPackets(pRegion->pPSX);
    pTable += numModels + 1;
    Uint32 numTextures = pTable[-1];
    STexture *const *ppTexture = (STexture *const *)pTable;

    SVECTOR *pNormals = &pModel->Vertices[pModel->NumVertices];
    Uint32 *pFace = M3dFace_First(pNormals, pModel->NumNormals);
    for (Sint32 i = 0; i < pModel->NumFaces; i++, pFace += FACELEN(*pFace))
    {
        Uint16 tpage = M3dFace_TexturedPacket(pFace).texture.Abs.tpage;
        Uint8 v = M3dFace_TexturedPacket(pFace).texture.Abs.v0;
        Uint8 u = M3dFace_TexturedPacket(pFace).texture.Abs.u0;

        for (Sint32 j = 0; j < numTextures; j++)
        {
            bool match;

            if (*pFace & FACEFLAGS_TILED)
            {
                match = tpage == ppTexture[j]->tpage && ppTexture[j]->TexWin == pFace[CFACE_TEXWIN];
            }
            else
            {
                STexture *pTexture = ppTexture[j];
                Uint16 left = pTexture->u0;
                Uint16 right = pTexture->u3;
                Uint16 top = pTexture->v0;
                Uint16 bottom = pTexture->v3;

                match = tpage == pTexture->tpage && u >= left && u <= right && v >= top && v <= bottom;
            }
            if (match)
            {
                bool found = false;

                for (Sint32 k = 0; k < *pChecksumCount; k++)
                {
                    if (pChecksumList[k] == ppTexture[j]->Checksum) found = true;
                }
                if (!found)
                {
                    pChecksumList[*pChecksumCount] = ppTexture[j]->Checksum;
                    (*pChecksumCount)++;
                }
                break;
            }
        }
    }
}

/**
 * List the textures on each model.
 */
void CustomSkaterPartDatabase::BuildTextureUsageTable(SPSXRegion *pRegion)
{
    SModel **ppModel = pRegion->ppModels;

    for (Sint32 i = 0; i < mPartCount; i++)
    {
        Uint32 checksum[32];
        SModel *pModel = *ppModel++;
        Sint32 numChecksums = 0;

        build_checksum_list(pRegion, pModel, checksum, &numChecksums);
        for (Sint32 j = 0; j < numChecksums; j++)
            mPartInfoList[i].Checksums[j] = checksum[j];
        mPartInfoList[i].ChecksumCount = numChecksums;
    }
}

/**
 * Return the place of a named model among those of its body group, or -1.
 */
Sint32 CustomSkaterPartDatabase::GetGroupIndex(char *pGroupName, Sint32 bodyGroup)
{
    for (Sint32 i = 0; i < mGroupCount[bodyGroup]; i++)
    {
        if (strcmp(pGroupName, mGroupInfoList[i][bodyGroup]) == 0) return i;
    }
    return NotFound;
}

/**
 * Prepare a skater whose parts come from an already loaded parts file. The colors
 * can be kept in memory of the caller.
 */
CustomSkater::CustomSkater(Sint32 checksumOffset, Sint32 smallModel, Uint32 *pPalettes)
{
    mCompositeRegion = NoRegion;
    mSkinTone = 0;
    mChanged = 0;
    mChecksumOffset = checksumOffset;
    mpCustomSkaterPartDatabase = new CustomSkaterPartDatabase(checksumOffset, smallModel);
    for (Sint32 i = 0; i < NUM_BODY_GROUPS; i++)
        mSelectedGroup[i] = 0;

    if (pPalettes)
        mpPalettes = (HSV_VALUE *)pPalettes;
    else
        mpPalettes = (HSV_VALUE *)Mem_New(MAX_TEXPART * Palette256ColorCount * sizeof(HSV_VALUE), BIGHEAP, 1);

    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        mpSelectedPal[i] = 0;
        mDesiredHSV[i].h = 0;
        mDesiredHSV[i].s = SATURATION_FULL;
        mDesiredHSV[i].v = SATURATION_FULL;
        mpSelectedPalettes[i] = mpPalettes + i * Palette256ColorCount;
        strcpy(mpTextureNames[i], "NONE");
    }
    mpPelvisPal = 0;
    mUsageCount = 0;
    mForEditor = 0;
    mBoardChecksum = NoBoardChecksum;
    mBuild = OrdinaryBuild;
}

/**
 * Delete the skater's model and let its textures go.
 */
CustomSkater::~CustomSkater()
{
    if (mCompositeRegion != NoRegion)
    {
        SModel **ppModel = PSXRegion[mCompositeRegion].ppModels;

        for (Sint32 i = 0; i < CREATE_PARTS; i++)
        {
            Mem_Delete(*ppModel);
            *ppModel++ = 0;
        }
        Mem_Delete(PSXRegion[mCompositeRegion].ppModels - 1);
        PSXRegion[mCompositeRegion].pHierarchy = 0;
        PSXRegion[mCompositeRegion].pAnimFile = 0;
        PSXRegion[mCompositeRegion].pPSX = 0;
        PSXRegion[mCompositeRegion].Filename[0] = 0;

        for (Sint32 i = 0; i < mUsageCount; i++)
            Spool_FindTextureEntry(mTextureUsage[i])->Usage--;
        delete mpCustomSkaterPartDatabase;
        ClearPalettes();
        Spool_RemoveUnusedTextures();
        Pal_RemoveUnusedPalettes();
        Pack_DefragmentFully();
    }
}

/**
 * Return the region that holds the skater's model.
 */
Sint32 CustomSkater::GetRegion()
{
    return mCompositeRegion;
}

/**
 * List the textures on the skater's models. The texture of the board with the most
 * colors is taken as the picture under the board.
 */
void CustomSkater::CalcBoardChecksum(Uint32 *pChecksum, Sint32 *pNumChecksums)
{
    SModel **ppModel = PSXRegion[mCompositeRegion].ppModels;

    for (Sint32 i = 0; i < CREATE_PARTS; i++)
    {
        SModel *pModel = *ppModel++;
        SPSXRegion *pRegion = &PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion];

        mpCustomSkaterPartDatabase->build_checksum_list(pRegion, pModel, pChecksum, pNumChecksums);
        if (mAnimOrder[i] == BOARD_ANIM_ORDER)
        {
            Uint32 checksum[32];
            Sint32 numChecksums = 0;

            mpCustomSkaterPartDatabase->build_checksum_list(pRegion, pModel, checksum, &numChecksums);

            Sint32 mostColors = 0;
            for (Sint32 j = 0; j < numChecksums; j++)
            {
                Sint32 numColors = Spool_CountColors(checksum[j]);

                if (numColors > mostColors)
                {
                    mostColors = numColors;
                    mBoardChecksum = checksum[j];
                }
            }
        }
    }
}

/**
 * Keep the textures on the skater's models, then let the parts file go.
 */
void CustomSkater::PrepareForGame()
{
    CalcBoardChecksum(mTextureUsage, &mUsageCount);
    for (Sint32 i = 0; i < mUsageCount; i++)
        Spool_FindTextureEntry(mTextureUsage[i])->Usage++;
    delete mpCustomSkaterPartDatabase;
    mpCustomSkaterPartDatabase = 0;
}

/**
 * Delete the colors kept for changing the palettes.
 */
void CustomSkater::ClearPalettes()
{
    if (mpPalettes)
    {
        Mem_Delete(mpPalettes);
        mpPalettes = 0;
    }
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
        mpSelectedPalettes[i] = 0;
}

/**
 * Put a texture set on the skater. A head, torso or pair of legs of another model
 * also changes the model. The files are read from the folder "skatedit", which would stay
 * chosen after a set that does not exist.
 */
void CustomSkater::SetTextures(Sint32 newBodyGroupIndex, Sint32 newBodyGroupVal, Sint32 skinTone)
{
    char subDir[16];

    strcpy(subDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");

    SCreateTextureSet *pSet = GCreateTextureSetDatabase->GetTextureSet(newBodyGroupVal);
    if (pSet)
    {
        SCreateTexture *pTexture;
        Uint32 checksum;

        switch (newBodyGroupIndex)
        {
        case HEAD_BODY_GROUP:
            if (mSelectedGroup[BODYGROUP_HEAD] != mpCustomSkaterPartDatabase->GetGroupIndex(pSet->mpGeomName, BODYGROUP_HEAD))
            {
                mSelectedGroup[BODYGROUP_HEAD] = mpCustomSkaterPartDatabase->GetGroupIndex(pSet->mpGeomName, BODYGROUP_HEAD);
                update_model();
            }
            pTexture = pSet->mpTexture[0];
            replace_texture(get_checksum_to_replace(TEXPART_FACE, 0), pTexture->mpFilename, skinTone, TEXPART_FACE, newBodyGroupVal, 0);
            if (pSet->mHasExtraPart)
            {
                pTexture = pSet->mpTexture[1];
                replace_texture(get_checksum_to_replace(TEXPART_CAP, 0), pTexture->mpFilename, skinTone, TEXPART_CAP, newBodyGroupVal, 0);
            }
            else
            {
                mpSelectedPal[TEXPART_CAP] = 0;
            }
            break;

        case TORSO_BODY_GROUP:
            if (mSelectedGroup[BODYGROUP_TORSO] != mpCustomSkaterPartDatabase->GetGroupIndex(pSet->mpGeomName, BODYGROUP_TORSO))
            {
                mSelectedGroup[BODYGROUP_TORSO] = mpCustomSkaterPartDatabase->GetGroupIndex(pSet->mpGeomName, BODYGROUP_TORSO);
                update_model();
            }
            checksum = get_checksum_to_replace(TEXPART_CHEST, 0);
            if (pSet->mpTexture[0]->mHasLogo)
            {
                replace_texture(checksum, pSet->mpTexture[0]->mpFilename, skinTone, TEXPART_CHEST, newBodyGroupVal, 1);
            }
            else
            {
                replace_texture(checksum, pSet->mpTexture[0]->mpFilename, skinTone, TEXPART_CHEST, newBodyGroupVal, 0);
            }
            replace_texture(get_checksum_to_replace(TEXPART_BICEP, pSet->mHasExtraPart), pSet->mpTexture[1]->mpFilename, skinTone, TEXPART_BICEP, newBodyGroupVal, 0);
            if (pSet->mHasExtraPart)
            {
                replace_texture(get_checksum_to_replace(TEXPART_FOREARM, 0), pSet->mpTexture[2]->mpFilename, skinTone, TEXPART_FOREARM, newBodyGroupVal, 0);
            }
            else
            {
                mpSelectedPal[TEXPART_FOREARM] = 0;
            }
            replace_texture(get_checksum_to_replace(TEXPART_HAND, 0), pSet->mpTexture[3]->mpFilename, skinTone, TEXPART_HAND, newBodyGroupVal, 0);
            break;

        case LOWER_BODY_GROUP:
            if (mSelectedGroup[BODYGROUP_LEGS] != mpCustomSkaterPartDatabase->GetGroupIndex(pSet->mpGeomName, BODYGROUP_LEGS))
            {
                mSelectedGroup[BODYGROUP_LEGS] = mpCustomSkaterPartDatabase->GetGroupIndex(pSet->mpGeomName, BODYGROUP_LEGS);
                update_model();
            }
            pTexture = pSet->mpTexture[0];
            replace_texture(get_checksum_to_replace(TEXPART_THIGH, 0), pTexture->mpFilename, skinTone, TEXPART_THIGH, newBodyGroupVal, 0);
            mShoeType = !pSet->mHasExtraPart;
            break;

        case SHIN_BODY_GROUP:
            pTexture = pSet->mpTexture[0];
            replace_texture(get_checksum_to_replace(TEXPART_SHIN, 0), pTexture->mpFilename, skinTone, TEXPART_SHIN, newBodyGroupVal, 0);
            break;

        case SHOE_BODY_GROUP:
            pTexture = pSet->mpTexture[0];
            replace_shoe_texture(get_checksum_to_replace(TEXPART_SHOE, 0), pTexture->mpFilename, mShoeType, newBodyGroupVal);
            break;
        }
        FileIO_SetSubDir(subDir);
    }
}

/**
 * Give the skater a region of its own, like the one of the parts file but with no
 * models yet, and fill it with the chosen parts.
 */
void CustomSkater::Init(Sint32 slot)
{
    char name[32];

    mSlot = slot;
    mCompositeRegion = Spool_InitRegion();
    sprintf(name, "CUSTOM%d", mChecksumOffset);
    strcpy(PSXRegion[mCompositeRegion].Filename, name);
    // The copy brings the name of the parts file along, so the name is set again.
    PSXRegion[mCompositeRegion] = PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion];
    sprintf(name, "CUSTOM%d", mChecksumOffset);
    strcpy(PSXRegion[mCompositeRegion].Filename, name);
    PSXRegion[mCompositeRegion].pHierarchy = 0;
    PSXRegion[mCompositeRegion].pAnimFile = 0;
    PSXRegion[mCompositeRegion].pPSX = 0;
    clear_models();
    update_model();
}

/**
 * Give the skater's region a list of models without any models.
 */
void CustomSkater::clear_models()
{
    PSXRegion[mCompositeRegion].ppModels = (SModel **)Mem_New(sizeof(Uint32) + CREATE_PARTS * sizeof(SModel *), SMALLHEAP, 1);
    Mem_NoCheck(PSXRegion[mCompositeRegion].ppModels);
    PSXRegion[mCompositeRegion].ppModels++;
    ((Uint32 *)PSXRegion[mCompositeRegion].ppModels)[-1] = CREATE_PARTS;

    SModel **ppModel = PSXRegion[mCompositeRegion].ppModels;
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
        *ppModel++ = 0;
}

/**
 * Choose which model of the skater a part becomes. The pelvis, stomach, chest and
 * head come first; the others follow in the order of the parts file.
 */
Sint32 CustomSkater::get_next_model_index(Sint32 part, Sint32 *pNextModel)
{
    if (strcmp(mpCustomSkaterPartDatabase->mPartInfoList[part].PartName, "pelvis") == 0) return MANUAL_PART_PELVIS;
    if (strcmp(mpCustomSkaterPartDatabase->mPartInfoList[part].PartName, "stomach") == 0) return MANUAL_PART_STOMACH;
    if (strcmp(mpCustomSkaterPartDatabase->mPartInfoList[part].PartName, "chest") == 0) return MANUAL_PART_CHEST;
    if (strcmp(mpCustomSkaterPartDatabase->mPartInfoList[part].PartName, "head") == 0) return MANUAL_PART_HEAD;
    return (*pNextModel)++;
}

/**
 * Pair the parts in use with the skater's models, and note the place of each in the
 * animations.
 */
void CustomSkater::set_up_part_map(PART_MAP *partMap)
{
    Sint32 nextModel = FIRST_LIMB_MODEL;

    for (Sint32 i = 0; i < PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion].NumParts; i++)
    {
        partMap[i].buildIndex = NoSkaterModel;
        partMap[i].sourceIndex = i;
        if (!(PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion].ppModels[i]->Flags & MODELFLAGS_INVISIBLE))
        {
            Sint32 animOrder = mpCustomSkaterPartDatabase->mPartInfoList[i].AnimOrder;

            partMap[i].buildIndex = get_next_model_index(i, &nextModel);
            mAnimOrder[partMap[i].buildIndex] = animOrder;
        }
    }
}

/**
 * Put the chosen parts together again; every texture has to be set anew.
 */
void CustomSkater::update_model()
{
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
        strcpy(mpTextureNames[i], "NONE");
    set_selected_parts();
    mChanged = 1;
}

/**
 * Give a body the places of the skater's models in the animations.
 */
void CustomSkater::PatchAnimationOrder(CSuper *pSuper)
{
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
        pSuper->SetAnimOrder(i, mAnimOrder[i]);
}

/**
 * Return the name of the skater's model.
 */
char *CustomSkater::GetRegionName()
{
    return PSXRegion[mCompositeRegion].Filename;
}

/**
 * Recolor a texture. Only the textures made for it, with a 0 at the end of their name,
 * change; one with a logo keeps the second half of its colors.
 */
void CustomSkater::UpdateColor(Sint32 texPart, Sint32 logoFlag)
{
    char *name = mpTextureNames[texPart];

    if (name[SKIN_TONE_DIGIT] == '0')
    {
        Sint32 numColors = Palette256ColorCount;

        if (logoFlag) numColors = Palette256ColorCount / 2;
        if (mpSelectedPal[texPart])
        {
            mDesiredHSV[texPart].h %= HUE_CIRCLE;
            Create_UpdatePalette(mpSelectedPal[texPart], mpSelectedPalettes[texPart], mDesiredHSV[texPart].h, mDesiredHSV[texPart].s, mDesiredHSV[texPart].v, numColors);
            if (texPart == TEXPART_CHEST)
            {
                Create_UpdatePalette(
                    mpPelvisPal, mpSelectedPalettes[TEXPART_CHEST], mDesiredHSV[TEXPART_CHEST].h, mDesiredHSV[TEXPART_CHEST].s, mDesiredHSV[TEXPART_CHEST].v, numColors);
            }
        }
    }
}

/**
 * Show the chosen parts of the parts file, hide the others, and make the skater's
 * models from the ones shown.
 */
void CustomSkater::set_selected_parts()
{
    PART_MAP partMap[CustomSkaterPartDatabase::MaxParts];
    SPSXRegion *pRegion = &PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion];
    SModel **ppModel = pRegion->ppModels;

    for (Sint32 i = 0; i < pRegion->NumParts; i++)
    {
        SModel *pModel = *ppModel++;
        bool selected = false;

        for (Sint32 j = 0; j < NUM_BODY_GROUPS; j++)
        {
            if (j == mpCustomSkaterPartDatabase->mPartInfoList[i].BodyGroup && mSelectedGroup[j] == mpCustomSkaterPartDatabase->mPartInfoList[i].GroupIndex) selected = true;
        }
        if (selected)
            pModel->Flags &= ~MODELFLAGS_INVISIBLE;
        else
            pModel->Flags |= MODELFLAGS_INVISIBLE;
    }
    set_up_part_map(partMap);

    StrippedModel *pStripped = new StrippedModel(&PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion], &PSXRegion[mCompositeRegion], partMap);
    pStripped->CreateManualStitches(
        PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion].Filename, &PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion], &PSXRegion[mCompositeRegion], partMap);
    delete pStripped;
}

/**
 * Return the checksum of the largest or the smallest texture on a part of the body, or 0
 * when it has none.
 */
Uint32 CustomSkater::find_texture_by_size(char *inPart, bool findLargestTexture)
{
    Uint32 checksum[6];
    Sint32 numChecksums = 0;
    SPSXRegion *pRegion = &PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion];
    SModel **ppModel = pRegion->ppModels;

    for (Sint32 i = 0; i < pRegion->NumParts; i++)
    {
        SModel *pModel = *ppModel++;

        if (!(pModel->Flags & MODELFLAGS_INVISIBLE) && strcmp(inPart, mpCustomSkaterPartDatabase->mPartInfoList[i].PartName) == 0)
            mpCustomSkaterPartDatabase->build_checksum_list(pRegion, pModel, checksum, &numChecksums);
    }

    Uint32 largestChecksum = 0;
    Uint32 largestSize = 0;
    Uint32 smallestChecksum = 0;
    Uint32 smallestSize = UINT_MAX;

    for (Sint32 i = 0; i < numChecksums; i++)
    {
        Texture *pTexture = Spool_FindTextureEntry(checksum[i]);
        Uint8 width = pTexture->u3 - pTexture->u0 + 1;
        Uint8 height = pTexture->v3 - pTexture->v0 + 1;
        Uint32 size = width * height;

        if (size > largestSize)
        {
            largestChecksum = checksum[i];
            largestSize = size;
        }
        if (size < smallestSize)
        {
            smallestChecksum = checksum[i];
            smallestSize = size;
        }
    }
    if (findLargestTexture) return largestChecksum;
    return smallestChecksum;
}

/**
 * Return the checksum of the last texture that is on one part of the body but on neither of
 * two others, or 0. The second of them can be left out. When the part has a single texture,
 * it is returned without a look at the others.
 */
Uint32 CustomSkater::find_unique_texture(char *inPart, char *notInPart, char *notInPart2)
{
    Uint32 checksum[6];
    Uint32 otherChecksum[6];
    Uint32 otherChecksum2[6];
    Sint32 numChecksums = 0;
    Sint32 numOther = 0;
    Sint32 numOther2 = 0;
    SPSXRegion *pRegion = &PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion];
    SModel **ppModel = pRegion->ppModels;

    for (Sint32 i = 0; i < pRegion->NumParts; i++)
    {
        SModel *pModel = *ppModel++;

        if (!(pModel->Flags & MODELFLAGS_INVISIBLE) && strcmp(inPart, mpCustomSkaterPartDatabase->mPartInfoList[i].PartName) == 0)
            mpCustomSkaterPartDatabase->build_checksum_list(pRegion, pModel, checksum, &numChecksums);
    }
    if (numChecksums == 1) return checksum[0];

    ppModel = pRegion->ppModels;
    for (Sint32 i = 0; i < pRegion->NumParts; i++)
    {
        SModel *pModel = *ppModel++;

        if (!(pModel->Flags & MODELFLAGS_INVISIBLE) && strcmp(notInPart, mpCustomSkaterPartDatabase->mPartInfoList[i].PartName) == 0)
            mpCustomSkaterPartDatabase->build_checksum_list(pRegion, pModel, otherChecksum, &numOther);
    }
    if (notInPart2)
    {
        ppModel = pRegion->ppModels;
        for (Sint32 i = 0; i < pRegion->NumParts; i++)
        {
            SModel *pModel = *ppModel++;

            if (!(pModel->Flags & MODELFLAGS_INVISIBLE) && strcmp(notInPart2, mpCustomSkaterPartDatabase->mPartInfoList[i].PartName) == 0)
                mpCustomSkaterPartDatabase->build_checksum_list(pRegion, pModel, otherChecksum2, &numOther2);
        }
    }

    Uint32 unique = 0;
    for (Sint32 i = 0; i < numChecksums; i++)
    {
        Uint32 candidate = checksum[i];

        for (Sint32 j = 0; j < numOther; j++)
        {
            if (checksum[i] == otherChecksum[j]) candidate = 0;
        }
        for (Sint32 j = 0; j < numOther2; j++)
        {
            if (checksum[i] == otherChecksum2[j]) candidate = 0;
        }
        if (candidate) unique = candidate;
    }
    return unique;
}

/**
 * Return the checksum of the texture in the parts file that one of the skater's
 * textures takes the place of. With forceCheck the texture of the upper arm must
 * also differ from those of the forearm, which has one of its own then.
 */
Uint32 CustomSkater::get_checksum_to_replace(Sint32 texPart, Sint32 forceCheck)
{
    switch (texPart)
    {
    case TEXPART_FACE: return find_texture_by_size("head", true);
    case TEXPART_CAP: return find_texture_by_size("head", false);
    case TEXPART_CHEST: return find_unique_texture("chest", "left_bicep", 0);
    case TEXPART_BICEP:
        if (forceCheck)
            return find_unique_texture("left_bicep", "chest", "left_forearm");
        else
            return find_unique_texture("left_bicep", "chest", 0);
    case TEXPART_FOREARM: return find_unique_texture("left_forearm", "left_hand", 0);
    case TEXPART_HAND: return find_unique_texture("left_hand", "left_forearm", 0);
    case TEXPART_THIGH: return find_unique_texture("left_thigh", "pelvis", 0);
    case TEXPART_SHIN: return find_unique_texture("left_shin", "left_thigh", 0);
    case TEXPART_SHOE: return find_unique_texture("left_shoe", "left_shin", 0);
    }
    return 0;
}

/** Nothing uses these numbers. */
static Sint32 UnusedTextureSteps[3] = {0, 2, 4};

/**
 * Put a texture on the skater, now or, in the editor, once it is loaded. The number at the
 * end of the name is the skin tone, unless it is 0.
 */
void CustomSkater::replace_texture(Uint32 checksum, char *filename, Sint32 skinTone, Sint32 texPart, Sint32 setID, Sint32 logoFlag)
{
    char skinFilename[32];

    strcpy(skinFilename, filename);
    if (skinFilename[SKIN_TONE_DIGIT] != '0') skinFilename[SKIN_TONE_DIGIT] = skinTone + '1';
    // A mistake of the original: no part is called "thigh", so the pelvis may give a texture
    // that the thighs have as well.
    if (texPart == TEXPART_CHEST) mPelvisChecksum = find_unique_texture("pelvis", "thigh", 0);
    if (strcmp(mpTextureNames[texPart], skinFilename) != 0)
    {
        if (mForEditor)
        {
            mSpooler.Add(checksum, skinFilename, texPart, setID, logoFlag, this);
        }
        else
        {
            ReplaceTexture(checksum, skinFilename);
            if (texPart == TEXPART_CHEST) ReplaceTexture(mPelvisChecksum, skinFilename);
            strcpy(mpTextureNames[texPart], skinFilename);
            set_selected_palette(texPart, checksum);
            HandleNextHSV(texPart, logoFlag);
            UpdateColor(texPart, logoFlag);
        }
    }
}

/**
 * Put a texture on the shoes. The fifth letter of its name says whether it is the one for
 * long pants or the one for short pants.
 */
void CustomSkater::replace_shoe_texture(Uint32 checksum, char *filename, Sint32 shoeType, Sint32 setID)
{
    char shoeFilename[32];

    strcpy(shoeFilename, filename);
    shoeFilename[PantsLetter] = shoeType == 1 ? 'l' : 's';
    if (strcmp(mpTextureNames[TEXPART_SHOE], shoeFilename) != 0)
    {
        if (mForEditor)
        {
            mSpooler.Add(checksum, shoeFilename, TEXPART_SHOE, setID, 0, this);
        }
        else
        {
            ReplaceTexture(checksum, shoeFilename);
            set_selected_palette(TEXPART_SHOE, checksum);
            UpdateColor(TEXPART_SHOE, 0);
        }
    }
}

/**
 * Remember the palette of a texture and its colors, for changing them.
 */
void CustomSkater::set_selected_palette(Sint32 texPart, Uint32 textureChecksum)
{
    if (textureChecksum)
    {
        mpSelectedPal[texPart] = Spool_FindTextureEntry(textureChecksum)->pPalette;
        Create_RememberPalette(mpSelectedPal[texPart], mpSelectedPalettes[texPart]);
    }
    else
    {
        mpSelectedPal[texPart] = 0;
    }
    if (texPart == TEXPART_CHEST)
    {
        if (mPelvisChecksum)
            mpPelvisPal = Spool_FindTextureEntry(mPelvisChecksum)->pPalette;
        else
            mpPelvisPal = 0;
    }
}

/**
 * Copy the chosen colors and the build to the career.
 */
void CustomSkater::SaveColors(Sint32 slot)
{
    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_CAP] = mColor[SKATERCOLOR_CAP];
    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_SHIRT] = mColor[SKATERCOLOR_SHIRT];
    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_SLEEVES] = mColor[SKATERCOLOR_SLEEVES];
    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_PANTS] = mColor[SKATERCOLOR_PANTS];
    GCareer.CustomSkaterInfo[slot].Build = mBuild;
}

/**
 * Take the chosen colors and the build from the career.
 */
void CustomSkater::LoadColors(Sint32 slot)
{
    mColor[SKATERCOLOR_CAP] = GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_CAP];
    mColor[SKATERCOLOR_SHIRT] = GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_SHIRT];
    mColor[SKATERCOLOR_SLEEVES] = GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_SLEEVES];
    mColor[SKATERCOLOR_PANTS] = GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_PANTS];
    mBuild = GCareer.CustomSkaterInfo[slot].Build;
}

/**
 * Look up the hue of a texture whose average hue is set by hand; return whether it is one.
 * The saturation and the value are never set.
 */
bool CustomSkater::get_fixed_hue(char *name, Sint32 *pHue, Sint32 *, Sint32 *)
{
    for (SFixedHue *pFixed = overrideTable; pFixed->mName[0]; pFixed++)
    {
        if (Utils_CompareStrings(pFixed->mName, name, CompareWholeString))
        {
            *pHue = pFixed->mHue;
            return true;
        }
    }
    return false;
}

/**
 * Return the average color of a texture. Where many colors lie on both sides of hue 0, the
 * upper ones count as negative. The logo's half of the palette is left out. The clothes of
 * the career can have a hue that is set by hand.
 *
 * A mistake of the original: Create_GetSourceHSV counts the colors from one, so the first
 * color counts twice here and the last one not at all.
 */
void CustomSkater::GetRepresentativeHSV(Sint32 texPart, Sint32 *pH, Sint32 *pS, Sint32 *pV, Sint32 logoFlag)
{
    Sint32 hueSum = 0;
    Sint32 saturationSum = 0;
    Sint32 valueSum = 0;
    Sint32 numColors = Palette256ColorCount;

    if (texPart == TEXPART_CHEST && logoFlag) numColors = Palette256ColorCount / 2;

    Sint32 numLow = 0;
    Sint32 numHigh = 0;

    for (Sint32 i = 0; i < numColors; i++)
    {
        Sint32 hue;
        Sint32 saturation;
        Sint32 value;

        Create_GetSourceHSV(i, mpSelectedPalettes[texPart], &hue, &saturation, &value);
        if (hue < HUE_CIRCLE / 4)
            numLow++;
        else if (hue >= HUE_CIRCLE * 3 / 4 && hue < HUE_CIRCLE)
            numHigh++;
        hueSum += hue;
        saturationSum += saturation;
        valueSum += value;
    }

    Sint32 hue = hueSum / numColors;
    Sint32 saturation = saturationSum / numColors;
    Sint32 value = valueSum / numColors;
    if (numLow > ManyReds && numHigh > ManyReds)
    {
        hueSum = 0;
        for (Sint32 i = 0; i < numColors; i++)
        {
            Sint32 hue;
            Sint32 saturation;
            Sint32 value;

            Create_GetSourceHSV(i, mpSelectedPalettes[texPart], &hue, &saturation, &value);
            if (hue > HUE_CIRCLE / 2) hue -= HUE_CIRCLE;
            hueSum += hue;
        }
        hue = hueSum / numColors;
        if (hue > HUE_CIRCLE)
            hue -= HUE_CIRCLE;
        else if (hue < 0)
            hue += HUE_CIRCLE;
    }
    *pH = hue;
    *pS = saturation;
    *pV = value;

    if (texPart == TEXPART_THIGH || texPart == TEXPART_CHEST || texPart == TEXPART_BICEP)
    {
        CreateTextureSetDatabase *pDatabase = GCreateTextureSetDatabase;
        if (pDatabase == 0) pDatabase = FrontEnd2_TextureSetDatabase;
        if (pDatabase)
        {
            SCreateTexture *pTexture;

            switch (texPart)
            {
            case TEXPART_THIGH: pTexture = pDatabase->GetTextureSet(GCareer.CustomSkaterInfo[mSlot].Parts[LOWER_BODY_GROUP])->mpTexture[0]; break;
            case TEXPART_CHEST: pTexture = pDatabase->GetTextureSet(GCareer.CustomSkaterInfo[mSlot].Parts[TORSO_BODY_GROUP])->mpTexture[0]; break;
            case TEXPART_BICEP: pTexture = pDatabase->GetTextureSet(GCareer.CustomSkaterInfo[mSlot].Parts[TORSO_BODY_GROUP])->mpTexture[1]; break;
            }
            get_fixed_hue(pTexture->mpFilename, pH, pS, pV);
        }
    }
}

/**
 * Set the color a texture is changed to; a hue of NoColorChange leaves the texture as it is.
 */
void CustomSkater::SetHSV(Sint32 texPart, Sint32 h, Sint32 s, Sint32 v, Sint32 logoFlag)
{
    if (h == NoColorChange)
    {
        mDesiredHSV[texPart].h = 0;
        mDesiredHSV[texPart].s = SATURATION_FULL;
        mDesiredHSV[texPart].v = SATURATION_FULL;
    }
    else
    {
        Sint32 averageHue;
        Sint32 averageSaturation;
        Sint32 averageValue;

        GetRepresentativeHSV(texPart, &averageHue, &averageSaturation, &averageValue, logoFlag);
        mDesiredHSV[texPart].h = h - averageHue;
        mDesiredHSV[texPart].s = s;
        mDesiredHSV[texPart].v = v;
    }
}

/**
 * Load the next texture the skaters wait for; return whether all are loaded.
 */
Sint32 CustomSkater::UpdateSpooling()
{
    return mSpooler.Update();
}

/**
 * Forget the textures the skaters wait for.
 */
void CustomSkater::ResetSpooling()
{
    mSpooler.Reset();
}

/**
 * Put a loaded texture on a part of the skater, in the chosen color.
 */
void CustomSkater::HandleSpooledData(Uint8 *pData, Uint32 checksum, Sint32 texPart, char *filename, Sint32 setID, Sint32 logoFlag)
{
    char *pBitmap = (char *)pData;

    ReplaceTextureData(checksum, pBitmap, filename);
    if (texPart == TEXPART_CHEST) ReplaceTextureData(mPelvisChecksum, pBitmap, filename);
    strcpy(mpTextureNames[texPart], filename);
    set_selected_palette(texPart, checksum);

    Sint32 logo = texPart == TEXPART_CHEST && logoFlag;
    HandleNextHSV(texPart, logo);
    UpdateColor(texPart, logo);
}

/**
 * Take over the color chosen for a cap, a shirt, its sleeves or a pair of pants.
 */
void CustomSkater::HandleNextHSV(Sint32 texPart, Sint32 logoFlag)
{
    Sint32 hue;
    Sint32 saturation;
    Sint32 value;

    switch (texPart)
    {
    case TEXPART_CAP:
        if (mpSelectedPal[TEXPART_CAP])
        {
            G_getModifierHSV(mColor[SKATERCOLOR_CAP], &hue, &saturation, &value);
            SetHSV(TEXPART_CAP, hue, saturation, value, 0);
        }
        break;
    case TEXPART_CHEST:
        if (mpSelectedPal[TEXPART_CHEST])
        {
            G_getModifierHSV(mColor[SKATERCOLOR_SHIRT], &hue, &saturation, &value);
            SetHSV(TEXPART_CHEST, hue, saturation, value, logoFlag);
        }
        break;
    case TEXPART_BICEP:
        if (mpSelectedPal[TEXPART_BICEP])
        {
            G_getModifierHSV(mColor[SKATERCOLOR_SLEEVES], &hue, &saturation, &value);
            SetHSV(TEXPART_BICEP, hue, saturation, value, 0);
        }
        break;
    case TEXPART_THIGH:
        if (mpSelectedPal[TEXPART_THIGH])
        {
            G_getModifierHSV(mColor[SKATERCOLOR_PANTS], &hue, &saturation, &value);
            SetHSV(TEXPART_THIGH, hue, saturation, value, 0);
        }
        break;
    }
}

/**
 * Dress the skater in a torso and legs, and in socks where the legs show them.
 */
void CustomSkater::SynchronizeFace(Sint32 torso, Sint32 legs, Sint32 socks, Sint32 skinTone)
{
    SetTextures(TORSO_BODY_GROUP, torso, skinTone);
    SetTextures(LOWER_BODY_GROUP, legs, skinTone);
    if (GCreateTextureSetDatabase->GetTextureSet(legs)->mHasExtraPart)
        SetTextures(SHIN_BODY_GROUP, socks, skinTone);
    else
        mpSelectedPal[TEXPART_SHIN] = 0;
}

/**
 * Give a body the skater's weight and build, once after each change of the model. The build
 * is applied first, then the weight; with the ordinary build the weight is applied twice.
 */
void CustomSkater::Fatten(CSuper *pSuper)
{
    if (mChanged)
    {
        Sint32 weight = GCareer.CustomSkaterInfo[mSlot].Weight;

        Utils_LimitRange(weight, MinimumWeight, MaximumWeight);
        pSuper->mFlags |= ITEMFLAGS_SCALED;
        switch (mBuild)
        {
        case OrdinaryBuild: pSuper->mScale.Set(ONE, ONE, ONE); break;
        case KidBuild: pSuper->mScale.Set(KidScale, KidScale, KidScale); break;
        }
        PSXRegion[pSuper->mRegion].Build = OrdinaryBuild;
        pSuper->Fatten(weight, 0, mBuild);
        PSXRegion[pSuper->mRegion].Build = OrdinaryBuild;
        pSuper->Fatten(weight, 0, OrdinaryBuild);
        PSXRegion[pSuper->mRegion].Build = mBuild;
        mChanged = 0;
        mOldBuild = mBuild;
    }
}

/**
 * Delete one of the player's skaters.
 */
void Create_FreeCustomSkater(CustomSkater *pCustomSkater)
{
    delete pCustomSkater;
}

/**
 * Fill a slot with a new skater: "Skater A" to "Skater D", 18 years old, with nothing won or
 * spent. Then make up a random look for it, in place of the parts that are chosen here.
 */
void Create_NewSkater(Sint32 slot, CreateTextureSetDatabase *pTextureSets, TrickDatabase *pTricks)
{
    GCreateTextureSetDatabase = pTextureSets;
    sprintf(GCareer.CustomSkaterInfo[slot].Name, "Skater %c", slot + 'A');
    strcpy(GCareer.CustomSkaterInfo[slot].Hometown, "Woodland Hills");
    GCareer.CustomSkaterInfo[slot].Style = STYLE_STREET;
    GCareer.CustomSkaterInfo[slot].Stance = StanceRegular;
    GCareer.CustomSkaterInfo[slot].Age = StartingAge;
    GCareer.CustomSkaterInfo[slot].PointsLeft = FreeSkillPoints;
    for (Sint32 i = 0; i < NUMSTATS; i++)
        GCareer.CustomSkaterInfo[slot].AddedSkill[i] = 0;
    GCareer.CustomSkaterInfo[slot].Weight = CSuper::NormalWeight;
    GCareer.CustomSkaterInfo[slot].HasPoints = 1;
    GCareer.CustomSkaterInfo[slot].IsBuilt = 0;
    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_CAP] = 0;
    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_SHIRT] = 0;
    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_SLEEVES] = 0;
    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_PANTS] = 0;
    for (Sint32 i = 0; i < SCustomInfo::PartCount; i++)
        GCareer.CustomSkaterInfo[slot].Parts[i] = 0;

    Sint32 skater = GetCustomSkaterIndex(slot);
    Career_InitProgress(skater, pTricks);
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        if (GPreferences.Skater[i] == skater)
        {
            GPreferences.Deck[i] = 0;
            GPreferences.DeckOwner[i] = GPreferences.Skater[i];
            GPreferences.Trucks[i] = DefaultTrucks;
        }
    }
    GPreferences.SkaterDeck[skater] = 0;
    GPreferences.SkaterDeckOwner[skater] = skater;
    GPreferences.SkaterTrucks[skater] = DefaultTrucks;

    SCharacterProgress *progress = Career_GetCharacterProgress(skater);
    Uint8 *modifiers = StatModifiers[GCareer.CustomSkaterInfo[slot].Style];
    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        progress->Stats[i] += modifiers[i];
        while (progress->Stats[i] > MaxSkillPoints)
        {
            progress->Stats[i]--;
            GCareer.CustomSkaterInfo[slot].AddedSkill[i]--;
            GCareer.CustomSkaterInfo[slot].PointsLeft++;
        }
    }

    for (Sint32 i = 0; i < SCustomInfo::PartCount; i++)
    {
        GCareer.CustomSkaterInfo[slot].Parts[i] = GCreateTextureSetDatabase->FirstTextureSetID(i);
        if (i == HEAD_BODY_GROUP)
        {
            GCareer.CustomSkaterInfo[slot].Parts[HEAD_BODY_GROUP] =
                GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, GCareer.CustomSkaterInfo[slot].Parts[HEAD_BODY_GROUP], -1);
        }
        // A mistake of the original without effect: the logo belongs to a torso, not to a head.
        if (i == UPPER_LOGO) GCareer.CustomSkaterInfo[slot].Parts[i] = GCareer.CustomSkaterInfo[slot].Parts[HEAD_BODY_GROUP];
    }
    GCreateTextureSetDatabase = 0;
    Create_RandomizeSkater(slot, pTextureSets, pTricks);
}

/**
 * Give the skater in a slot a random look, style and stance. The skater in the first slot
 * always rides regular.
 */
void Create_RandomizeSkater(Sint32 slot, CreateTextureSetDatabase *pTextureSets, TrickDatabase *)
{
    GCreateTextureSetDatabase = pTextureSets;
    if (slot == 0)
        GCareer.CustomSkaterInfo[slot].Stance = StanceRegular;
    else
        GCareer.CustomSkaterInfo[slot].Stance = Rnd(2);
    GCareer.CustomSkaterInfo[slot].Style = Rnd(NUM_STYLES);

    Sint32 skater = GetCustomSkaterIndex(slot);
    SCharacterProgress *progress = Career_GetCharacterProgress(skater);
    Uint8 *modifiers = StatModifiers[GCareer.CustomSkaterInfo[slot].Style];
    for (Sint32 i = 0; i < NUMSTATS; i++)
        progress->Stats[i] = Stats[skater].Ability[i] + modifiers[i];

    for (Sint32 i = 0; i < SCustomInfo::PartCount; i++)
    {
        GCareer.CustomSkaterInfo[slot].Parts[i] = GCreateTextureSetDatabase->FirstTextureSetID(i);
        if (i == UPPER_LOGO) GCareer.CustomSkaterInfo[slot].Parts[i] = GCreateTextureSetDatabase->FirstTextureSetID(TORSO_BODY_GROUP);
    }

    Sint32 step;
    // The heads without a base set are the first head of each skin tone.
    Sint32 skinTone = Rnd(MAX_SKIN_TONE);
    for (step = 0; step < skinTone; step++)
    {
        GCareer.CustomSkaterInfo[slot].Parts[HEAD_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, GCareer.CustomSkaterInfo[slot].Parts[HEAD_BODY_GROUP], 1);
    }

    Sint32 head = GCareer.CustomSkaterInfo[slot].Parts[HEAD_BODY_GROUP];
    Sint32 numVariations = Rnd(10);
    for (step = 0; step < numVariations; step++)
    {
        GCareer.CustomSkaterInfo[slot].Parts[HEAD_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(head, GCareer.CustomSkaterInfo[slot].Parts[HEAD_BODY_GROUP], 1);
    }

    for (Sint32 i = 0; i < SCustomInfo::PartCount; i++)
    {
        Sint32 numSteps = Rnd(10);
        for (step = 0; step < numSteps; step++)
        {
            // No part of the body has the number 3, and the head is chosen above.
            if (i != 3 && i != HEAD_BODY_GROUP)
            {
                GCareer.CustomSkaterInfo[slot].Parts[i] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, GCareer.CustomSkaterInfo[slot].Parts[i], 1);
            }
        }
    }

    GCareer.CustomSkaterInfo[slot].Parts[UPPER_LOGO] = GCareer.CustomSkaterInfo[slot].Parts[TORSO_BODY_GROUP];
    Sint32 numLogos = Rnd(20);
    for (Sint32 i = 0; i < numLogos; i++)
    {
        GCareer.CustomSkaterInfo[slot].Parts[UPPER_LOGO] =
            GCreateTextureSetDatabase->NextTextureSetID(GCareer.CustomSkaterInfo[slot].Parts[TORSO_BODY_GROUP], GCareer.CustomSkaterInfo[slot].Parts[UPPER_LOGO], 1);
    }

    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_CAP] = Rnd(NUM_SWATCHES);
    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_SLEEVES] = GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_SHIRT] = Rnd(NUM_SWATCHES);
    GCareer.CustomSkaterInfo[slot].Colors[SKATERCOLOR_PANTS] = Rnd(NUM_SWATCHES);
    GCreateTextureSetDatabase = 0;
}

/**
 * Fill every slot with a new skater.
 */
void Create_InitSystem(void)
{
    GCustomSkater[0] = 0;
    GCustomSkater[1] = 0;

    TrickDatabase *pTricks = new TrickDatabase;
    Sint32 slot = 0;

    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (Stats[i].Flags & SKATER_CUSTOM)
        {
            Create_NewSkater(slot, FrontEnd2_TextureSetDatabase, pTricks);
            slot++;
        }
    }
    delete pTricks;
}

/**
 * Build one of the player's skaters from an already loaded parts file and return it. Only the
 * textures in use are kept; for the game, the colors for recoloring them are deleted too.
 */
CustomSkater *Create_InitCustomSkater(Sint32 slot, Sint32 checksumOffset, Sint32 forEditor, Uint32 *pPalettes, CreateTextureSetDatabase *pTextureSets, Sint32 smallModel)
{
    if (pTextureSets)
        GCreateTextureSetDatabase = pTextureSets;
    else
        GCreateTextureSetDatabase = new CreateTextureSetDatabase;

    SCreateTextureSet *pHead = GCreateTextureSetDatabase->GetTextureSet(GCareer.CustomSkaterInfo[slot].Parts[HEAD_BODY_GROUP]);
    CustomSkater *pSkater = new CustomSkater(checksumOffset, smallModel, pPalettes);
    pSkater->mSkinTone = pHead->mpTexture[0]->mpFilename[SKIN_TONE_DIGIT] - '1';
    pSkater->LoadColors(slot);
    pSkater->mForEditor = forEditor;
    pSkater->Init(slot);
    pSkater->SetTextures(HEAD_BODY_GROUP, GCareer.CustomSkaterInfo[slot].Parts[HEAD_BODY_GROUP], pSkater->mSkinTone);
    pSkater->SynchronizeFace(GCareer.CustomSkaterInfo[slot].Parts[UPPER_LOGO],
                             GCareer.CustomSkaterInfo[slot].Parts[LOWER_BODY_GROUP],
                             GCareer.CustomSkaterInfo[slot].Parts[SHIN_BODY_GROUP],
                             pSkater->mSkinTone);
    pSkater->SetTextures(SHOE_BODY_GROUP, GCareer.CustomSkaterInfo[slot].Parts[SHOE_BODY_GROUP], pSkater->mSkinTone);
    pSkater->PrepareForGame();
    if (!forEditor) pSkater->ClearPalettes();
    if (!pTextureSets) delete GCreateTextureSetDatabase;
    GCreateTextureSetDatabase = 0;
    return pSkater;
}

/**
 * Load the textures the skaters are waiting for. Once all are loaded, the colors kept for
 * them are deleted. Return whether that is so.
 */
bool Create_UpdateCustomSkaters(Sint32 numSkaters, CustomSkater **ppSkaters)
{
    bool done = CustomSkater::UpdateSpooling();

    if (done)
    {
        for (Sint32 i = 0; i < numSkaters; i++)
        {
            if (ppSkaters[i]) ppSkaters[i]->ClearPalettes();
        }
    }
    return done;
}

/**
 * Forget the textures the skaters are waiting for.
 */
void Create_ResetSpooling(void)
{
    Spooler::SpoolMgr->Reset();
    CustomSkater::ResetSpooling();
}

/**
 * Give a body the model, animation order and build of one of the player's skaters.
 */
void Create_BuildCustomSkater(CustomSkater *pCustomSkater, CSuper *pBuildSkater)
{
    pBuildSkater->InitItem(pCustomSkater->GetRegionName());
    pCustomSkater->PatchAnimationOrder(pBuildSkater);
    pCustomSkater->Fatten(pBuildSkater);
}
