// CREATE.cpp -- The skaters made by the player: their parts, textures and colors

#include "CREATE.h"
#include "CUSTOMSKATER.h"
#include "CREATETEXTURESETDATABASE.h"
#include "CAREER.h"
#include "CHARACTEREDITOR.h"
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
#include "PSXFILE.h"
#include "PSXREGION.h"
#include "SMODEL.h"
#include "SPOOL.h"
#include "SPOOLER.h"
#include "STRIPPEDMODEL.h"
#include "STATS.h"
#include "STRLIB.h"
#include "TEXTURE.h"
#include "UTILS.h"
#include <LIMITS.H>
#include <STDIO.H>
#include <STRINGS.H>
#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "globals.h"
#include "PAL256.h"
#include "PDOUBLEBUFFER.h"
#include "CREATE_COLOR.h"
#include "SVIEWPORT.h"
#include "SLIGHT.h"
#include "CBODY.h"
#include "DECOMP.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "PAD.h"
#include "SCREENTOOLS.h"
#include "FONTTOOLS.h"
#include "M3DINIT.h"
#include "RFRONT.h"
#include "M3DASM.h"
#include "DB.h"
#include "MENU.h"
#include "PROMPTSCREENELEMENT.h"
#include "SCAMERA.h"
#include <ABS.H>
#include "M3DMATHS.h"
#include "DEFAULTANIMATIONS.h"
#include "FRONTSCREENS.h"
#include "DBAPI.h"
#include "DIALOGBOX.h"
#include "LEVELUPWINDOW.h"
#include "PRE.h"
#include "PREMGR.h"
#include "IMAGEBASE.h"

/** Least and greatest weight in percent that the body of a skater can show. */
enum { MinimumWeight = 90, MaximumWeight = 125 };

/** Age and weight in percent of a new skater. */
enum { StartingAge = 20, StartingWeight = 100 };

/** Least and greatest saturation and value that the player can give a color. */
enum { MinimumSaturation = 16, MaximumSaturation = 512, MinimumValue = 64, MaximumValue = 172 };

/** Place of the letter for long or short pants in the name of a texture of shoes. */
enum { PantsLetter = 4 };

/** A texture with more colors than this at each end of the circle of hues counts as red. */
enum { ManyReds = 32 };

/** Items of the menu of who the skater is. */
enum EPersonalInfoItem {
    /** Room for the pictures of the style and the stance. */
    PERSONALINFO_SPACE = -2,
    PERSONALINFO_NAME = 12,
    PERSONALINFO_HOMETOWN = 13,
    PERSONALINFO_AGE = 14,
    PERSONALINFO_STYLE = 15,
    PERSONALINFO_STANCE = 16,
    PERSONALINFO_WEIGHT = 17,
    PERSONALINFO_MUSIC = 18
};

/** Items of the menu of clothes. */
enum EAppearanceItem {
    APPEARANCE_CHEST_TEX = 1,
    APPEARANCE_SHIN_TEX = 2,
    APPEARANCE_SHOE_TEX = 3,
    APPEARANCE_CAP_COLOR = 4,
    APPEARANCE_SHIRT_COLOR = 5,
    APPEARANCE_SLEEVE_COLOR = 6,
    APPEARANCE_PANTS_COLOR = 7,
    APPEARANCE_HEAD_UNIFIED = 8,
    APPEARANCE_TORSO_UNIFIED = 9,
    APPEARANCE_LEGS_UNIFIED = 10,
    APPEARANCE_SKIN = 11
};

/** The last item of every menu. */
static const Sint32 ContinueItem = -1;

/** Places in the list of menu items of who the skater is. */
enum EPersonalInfoSlot {
    SLOT_NAME = 0,
    SLOT_HOMETOWN = 1,
    SLOT_AGE = 2,
    SLOT_STYLE = 3,
    SLOT_STYLE_SPACE = 4,
    SLOT_STANCE = 5,
    SLOT_STANCE_SPACE = 6,
    SLOT_WEIGHT = 7,
    SLOT_MUSIC = 8,
    SLOT_CONTINUE = 9
};

/** Places in the list of menu items of the clothes. */
enum EAppearanceSlot {
    APPEARANCE_SLOT_COMPLEXION = 0,
    APPEARANCE_SLOT_HEAD = 1,
    APPEARANCE_SLOT_CAP_COLOR = 2,
    APPEARANCE_SLOT_TORSO = 3,
    APPEARANCE_SLOT_LOGO = 4,
    APPEARANCE_SLOT_SHIRT_COLOR = 5,
    APPEARANCE_SLOT_SLEEVE_COLOR = 6,
    APPEARANCE_SLOT_LEGS = 7,
    APPEARANCE_SLOT_PANTS_COLOR = 8,
    APPEARANCE_SLOT_SHINS = 9,
    APPEARANCE_SLOT_SHOES = 10,
    APPEARANCE_SLOT_CONTINUE = 11
};

/** Pictures of the styles and stances. */
enum EIcon { CAS_ICON_STREET = 0, CAS_ICON_VERT = 1, CAS_ICON_ALLAROUND = 2, CAS_ICON_REGULAR = 3, CAS_ICON_GOOFY = 4 };

/** Where the values and the names of the choices are centered. */
static const Sint32 ValueX = 160;

/** Youngest and oldest age that can be chosen. */
static const Sint32 MIN_AGE = 5;
static const Sint32 MAX_AGE = 55;

/** Lightest and heaviest weight that can be chosen, and one step between them, in percent. */
static const Sint32 MinChosenWeight = 70;
static const Sint32 MaxChosenWeight = 145;
static const Sint32 WeightStep = 5;

/** How far the skater turns in a frame while a button is held. */
static const Sint32 TurnSpeed = 60;

/** Complexions go from 0 to this one. */
static const Sint32 LastSkinTone = MAX_SKIN_TONE - 1;

/** View of the skater in the editor, which changes its edges and angle with the menu. */
static SViewport CreateViewport1 = {SCREENWIDTH, SCREENHEIGHT, 0, 0, DefaultHither, DefaultYon, FullViewTanHalf / 3, 0, 0, 0};
static SViewport *pViewport = &CreateViewport1;

/** Light on the skater in the editor. */
static SLight Skater_CreateLight = {
    {{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}},
    0,
    {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}},
    0,
    {2176, 2176, 2176},
};

/** After this many skaters of the player their numbers start again at 0, and the number for the next one. */
enum { MaxCustomSkaters = 1 };
static Sint32 NextSkaterNumber = 0;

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

/** Looks of the player's skaters. */
SCustomLook CustomSkaterLook[CustomLookCount];

Sint32 SelectedCustomSkater = 0;
Sint32 SelectedCustomSkater2 = 0;

/** Whether the model of a built skater was made anew, so that the weight has to be applied. */
static Sint32 ModelIsNew = 0;

CreateTextureSetDatabase *GCreateTextureSetDatabase = 0;

CustomSkater *GCustomSkater[MaxSkatersInLevel];

/** Skin tone of the skater whose textures are being loaded. */
Sint32 SpoolingSkinTone;

/** Model that the next part without a fixed place becomes. */
static Sint32 NextModel;

static void Create_Fatten(CSuper *pSuper, CustomSkater *pCustomSkater);

/**
 * Count the textures in use. The name is a best guess.
 */
Sint32 Create_CountTextures(void)
{
    GotoStartOfTextureList();

    Sint32 count = 0;
    while (NextTexture())
        count++;
    return count;
}

/**
 * Load the parts file and list its models, with their names, places in the
 * animations and textures. The textures of each skater have numbers of their own.
 */
CustomSkaterPartDatabase::CustomSkaterPartDatabase(Sint32 slot)
{
    for (Sint32 i = 0; i < MaxParts; i++)
        mPartInfoList[i].ChecksumCount = 0;
    mPartCount = 0;
    for (Sint32 i = 0; i < NUM_BODY_GROUPS; i++)
        mGroupCount[i] = 0;

    GChecksumOffset = slot;
    mSourceRegion = Spool_PSX("sk2def", FILE_PSX, 0, BIGHEAP);
    sprintf(PSXRegion[mSourceRegion].Filename, "sk2def%d", slot);
    Spool_Sync();
    GChecksumOffset = 0;

    BuildPartNameTable("sk2def");
    BuildAnimOrderTable("anims_fe");
    BuildTextureUsageTable(&PSXRegion[mSourceRegion]);
}

/**
 * Let the parts file go.
 */
CustomSkaterPartDatabase::~CustomSkaterPartDatabase()
{
    ClearRegion(mSourceRegion, 1, 0);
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
 * Prepare a skater without parts, with a parts file of its own and plain colors.
 */
CustomSkater::CustomSkater()
{
    mCompositeRegion = NoRegion;
    mpCustomSkaterPartDatabase = new CustomSkaterPartDatabase(NextSkaterNumber);
    sprintf(mName, "My skater %d", NextSkaterNumber);
    NextSkaterNumber++;
    if (NextSkaterNumber >= MaxCustomSkaters) NextSkaterNumber = 0;

    for (Sint32 i = 0; i < NUM_BODY_GROUPS; i++)
        mSelectedGroup[i] = CustomSkaterPartDatabase::NotFound;
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        mpSelectedPal[i] = 0;
        mDesiredHSV[i].h = 0;
        mDesiredHSV[i].s = SATURATION_FULL;
        mDesiredHSV[i].v = SATURATION_FULL;
        mpSelectedPalettes[i] = (HSV_VALUE *)Mem_New(Palette256ColorCount * sizeof(HSV_VALUE), BIGHEAP, 1);
        strcpy(mpTextureNames[i], "NONE");
    }
    mpPelvisPal = 0;
    mUsageCount = 0;
    mForEditor = 0;
    mSpooler.Reset();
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
 * Keep the textures on the skater's models, then let the parts file go.
 */
void CustomSkater::PrepareForGame()
{
    SModel **ppModel = PSXRegion[mCompositeRegion].ppModels;

    for (Sint32 i = 0; i < CREATE_PARTS; i++)
        mpCustomSkaterPartDatabase->build_checksum_list(&PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion], *ppModel++, mTextureUsage, &mUsageCount);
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
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        if (mpSelectedPalettes[i]) Mem_Delete(mpSelectedPalettes[i]);
        mpSelectedPalettes[i] = 0;
    }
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
 * models yet and with the animations of another region, and fill it with the chosen
 * parts.
 */
void CustomSkater::Init(Sint32 animRegion, Sint32 slot, Sint32 unused, char *pPartsName, char *pAnimsName)
{
    char name[32];

    mSlot = slot;
    mCompositeRegion = Spool_InitRegion();
    sprintf(name, "CUSTOM%d", slot);
    strcpy(PSXRegion[mCompositeRegion].Filename, name);
    // The copy brings the name of the parts file along, so the name is set again.
    PSXRegion[mCompositeRegion] = PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion];
    sprintf(name, "CUSTOM%d", slot);
    strcpy(PSXRegion[mCompositeRegion].Filename, name);
    PSXRegion[mCompositeRegion].pHierarchy = PSXRegion[animRegion].pHierarchy;
    PSXRegion[mCompositeRegion].pAnimFile = PSXRegion[animRegion].pAnimFile;
    PSXRegion[mCompositeRegion].pPSX = PSXRegion[animRegion].pPSX;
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
Sint32 CustomSkater::get_next_model_index(Sint32 part)
{
    if (strcmp(mpCustomSkaterPartDatabase->mPartInfoList[part].PartName, "pelvis") == 0) return MANUAL_PART_PELVIS;
    if (strcmp(mpCustomSkaterPartDatabase->mPartInfoList[part].PartName, "stomach") == 0) return MANUAL_PART_STOMACH;
    if (strcmp(mpCustomSkaterPartDatabase->mPartInfoList[part].PartName, "chest") == 0) return MANUAL_PART_CHEST;
    if (strcmp(mpCustomSkaterPartDatabase->mPartInfoList[part].PartName, "head") == 0) return MANUAL_PART_HEAD;
    return NextModel++;
}

/**
 * Pair the parts in use with the skater's models, and note the place of each in the
 * animations and which are the board, its wheels and the head.
 */
void CustomSkater::set_up_part_map(PART_MAP *partMap)
{
    NextModel = FIRST_LIMB_MODEL;

    for (Sint32 i = 0; i < PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion].NumParts; i++)
    {
        partMap[i].buildIndex = NoSkaterModel;
        partMap[i].sourceIndex = i;
        if (!(PSXRegion[mpCustomSkaterPartDatabase->mSourceRegion].ppModels[i]->Flags & MODELFLAGS_INVISIBLE))
        {
            Sint32 animOrder = mpCustomSkaterPartDatabase->mPartInfoList[i].AnimOrder;
            Sint32 model = get_next_model_index(i);

            UpdateStats(mpCustomSkaterPartDatabase->mPartInfoList[i].PartName, model);
            partMap[i].buildIndex = model;
            mAnimOrder[model] = animOrder;
        }
    }
}

/**
 * Records a model index in the created skater's stats (Stats[SKATER_CUSTOM]) when the
 * part is the board, one of its wheels or the head.
 *
 * @param partName Model part name used to identify the stat slot.
 * @param modelIndex Model index stored in the matched slot.
 */
void CustomSkater::UpdateStats(char *partName, Sint32 modelIndex)
{
    if (strstr(partName, "board") != 0) Stats[SKATER_CUSTOM].Board = modelIndex;
    if (strstr(partName, "front_wheel") != 0) Stats[SKATER_CUSTOM].Wheel1 = modelIndex;
    if (strstr(partName, "back_wheel") != 0) Stats[SKATER_CUSTOM].Wheel2 = modelIndex;
    if (strstr(partName, "head") != 0) Stats[SKATER_CUSTOM].Head = modelIndex;
}

/**
 * Put the chosen parts together again; every texture has to be set anew.
 */
void CustomSkater::update_model()
{
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
        strcpy(mpTextureNames[i], "NONE");
    set_selected_parts();
    ModelIsNew = 1;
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
 * Change the color of a texture by steps of hue, saturation and value. Only the textures
 * made for it, with a 0 at the end of their name, change; one with a logo keeps the second
 * half of its colors.
 */
void CustomSkater::UpdateColor(Sint32 texPart, Sint32 h, Sint32 s, Sint32 v, Sint32 logoFlag)
{
    mDesiredHSV[texPart].h += h;
    if (mDesiredHSV[texPart].h < 0) mDesiredHSV[texPart].h += HUE_CIRCLE;
    if (mDesiredHSV[texPart].h >= HUE_CIRCLE) mDesiredHSV[texPart].h -= HUE_CIRCLE;

    mDesiredHSV[texPart].s += s;
    if (mDesiredHSV[texPart].s < MinimumSaturation) mDesiredHSV[texPart].s = MinimumSaturation;
    if (mDesiredHSV[texPart].s > MaximumSaturation) mDesiredHSV[texPart].s = MaximumSaturation;
    mDesiredHSV[texPart].v += v;
    if (mDesiredHSV[texPart].v < MinimumValue) mDesiredHSV[texPart].v = MinimumValue;
    if (mDesiredHSV[texPart].v > MaximumValue) mDesiredHSV[texPart].v = MaximumValue;

    char *pName = mpTextureNames[texPart];
    if (pName[SKIN_TONE_DIGIT] == '0')
    {
        Sint32 numColors = Palette256ColorCount;

        if (logoFlag) numColors = Palette256ColorCount / 2;
        if (mpSelectedPal[texPart])
        {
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
            mSpooler.Add(checksum, skinFilename, texPart, setID, logoFlag);
        }
        else
        {
            ReplaceTexture(checksum, skinFilename);
            if (texPart == TEXPART_CHEST) ReplaceTexture(mPelvisChecksum, skinFilename);
            strcpy(mpTextureNames[texPart], skinFilename);
            set_selected_palette(texPart, checksum);
            UpdateColor(texPart, 0, 0, 0, logoFlag);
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
            mSpooler.Add(checksum, shoeFilename, TEXPART_SHOE, setID, 0);
        }
        else
        {
            ReplaceTexture(checksum, shoeFilename);
            set_selected_palette(TEXPART_SHOE, checksum);
            UpdateColor(TEXPART_SHOE, 0, 0, 0, 0);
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
 * Keep the skater's models and colors. The name is a best guess.
 *
 * @param slot  Which of the player's skaters it is.
 */
void CustomSkater::SaveLook(Sint32 slot)
{
    for (Sint32 i = 0; i < SCustomLook::GroupCount; i++)
        CustomSkaterLook[slot].Group[i] = mSelectedGroup[i];
    for (Sint32 i = 0; i < SCustomLook::PaletteCount; i++)
    {
        CustomSkaterLook[slot].HSV[i].h = mDesiredHSV[i].h;
        CustomSkaterLook[slot].HSV[i].s = mDesiredHSV[i].s;
        CustomSkaterLook[slot].HSV[i].v = mDesiredHSV[i].v;
    }
    CustomSkaterLook[slot].Color[SKATERCOLOR_CAP] = mColor[SKATERCOLOR_CAP];
    CustomSkaterLook[slot].Color[SKATERCOLOR_SHIRT] = mColor[SKATERCOLOR_SHIRT];
    CustomSkaterLook[slot].Color[SKATERCOLOR_SLEEVES] = mColor[SKATERCOLOR_SLEEVES];
    CustomSkaterLook[slot].Color[SKATERCOLOR_PANTS] = mColor[SKATERCOLOR_PANTS];
}

/**
 * Give the skater the models and colors that were kept. The name is a best guess.
 *
 * @param slot  Which of the player's skaters it is.
 */
void CustomSkater::LoadLook(Sint32 slot)
{
    for (Sint32 i = 0; i < SCustomLook::GroupCount; i++)
        mSelectedGroup[i] = CustomSkaterLook[slot].Group[i];
    for (Sint32 i = 0; i < SCustomLook::PaletteCount; i++)
    {
        mDesiredHSV[i].h = CustomSkaterLook[slot].HSV[i].h;
        mDesiredHSV[i].s = CustomSkaterLook[slot].HSV[i].s;
        mDesiredHSV[i].v = CustomSkaterLook[slot].HSV[i].v;
    }
    mColor[SKATERCOLOR_CAP] = CustomSkaterLook[slot].Color[SKATERCOLOR_CAP];
    mColor[SKATERCOLOR_SHIRT] = CustomSkaterLook[slot].Color[SKATERCOLOR_SHIRT];
    mColor[SKATERCOLOR_SLEEVES] = CustomSkaterLook[slot].Color[SKATERCOLOR_SLEEVES];
    mColor[SKATERCOLOR_PANTS] = CustomSkaterLook[slot].Color[SKATERCOLOR_PANTS];
}

/**
 * Return the average color of a texture. Where many colors lie on both sides of hue 0, the
 * upper ones count as negative. The logo's half of the palette is left out.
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
 * Build the screen: the skater as he was saved, the first menu, the title, the prompts and
 * the panel with the cash.
 */
CharacterEditor::CharacterEditor(Sint32 window, Sint32 existing) : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    SelectedSkater = SKATER_CUSTOM;
    mSlot = 0;
    mWindow = window;
    mExisting = existing;
    for (Sint32 i = 0; i < SkaterCount; i++)
    {
        mCustomSkater[i].mForEditor = 1;
        mCustomSkater[i].LoadLook(i);
    }

    LoadParts();
    mSkinTone = GCreateTextureSetDatabase->GetTextureSet(mPart[HEAD_BODY_GROUP])->mpTexture[0]->mpFilename[SKIN_TONE_DIGIT] - '1';
    mSkinParentID = mPart[HEAD_BODY_GROUP];
    mAnimRegion = Spool_GetReducedAnim("anims_fe", 0);

    mpDots = new Sprite2("s2dots.bmp", 1, 0, 0);

    mpLeftArrow = new Sprite2("s2arrow6.bmp", 1, 0, 0);
    mpLeftArrow->JustX = JUST_RIGHT;
    mpLeftArrow->JustY = JUST_CENTER;

    mpRightArrow = new Sprite2("s2arrow7.bmp", 1, 0, 0);
    mpRightArrow->JustX = JUST_LEFT;
    mpRightArrow->JustY = JUST_CENTER;

    set_up_3d();
    set_up_fonts();
    set_up_menu();
    UpdateColors();

    ScreenElement *pElement;
    pElement = new TextScreenElement(GCareer.CustomSkater[0].Name, &mTitleFont, 170, 35, StartAtHome, StartAtHome);
    addItem(pElement);
    mpName = (TextScreenElement *)pElement;

    mpIcon[CAS_ICON_STREET] = new SpriteScreenElement("s2icon3.bmp", 202, 87, StartAtHome, StartAtHome, JUST_LEFT, JUST_CENTER);
    addItem(mpIcon[CAS_ICON_STREET]);
    mpIcon[CAS_ICON_VERT] = new SpriteScreenElement("s2icon4.bmp", 202, 87, StartAtHome, StartAtHome, JUST_LEFT, JUST_CENTER);
    addItem(mpIcon[CAS_ICON_VERT]);
    mpIcon[CAS_ICON_ALLAROUND] = new SpriteScreenElement("s2icon7.bmp", 202, 87, StartAtHome, StartAtHome, JUST_LEFT, JUST_CENTER);
    addItem(mpIcon[CAS_ICON_ALLAROUND]);
    mpIcon[CAS_ICON_REGULAR] = new SpriteScreenElement("s2icon5.bmp", 202, 115, StartAtHome, StartAtHome, JUST_LEFT, JUST_CENTER);
    addItem(mpIcon[CAS_ICON_REGULAR]);
    mpIcon[CAS_ICON_GOOFY] = new SpriteScreenElement("s2icon6.bmp", 202, 115, StartAtHome, StartAtHome, JUST_LEFT, JUST_CENTER);
    addItem(mpIcon[CAS_ICON_GOOFY]);

    pElement = new SpriteScreenElement("s2crskw1.bmp", 32, 42, -256, StartAtHome, JUST_LEFT, JUST_TOP);
    addItem(pElement);
    mpTitle = (SpriteScreenElement *)pElement;

    pElement = new PromptScreenElement("s2prmpt5.bmp", "select", &mPromptFont, 30, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt4.bmp", "change", &mPromptFont, 105, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt3.bmp", "/", &mPromptFont, 203, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt0.bmp", "rotate", &mPromptFont, 244, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt1.bmp", "accept", &mPromptFont, 330, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt2.bmp", "back", &mPromptFont, 416, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);

    mpBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mpBackground->removeFromMemory();

    mpLevelUpWindow = new LevelUpWindow(&mMenuFont, &mPromptFont, 301, 161, StartAtHome, StartAtHome);
    addItem(mpLevelUpWindow);
    mpNameControl = 0;
    mpDialogBox = 0;
    mpLayoutTool = new ScreenLayoutTool(this);
}

/** Save the look and the parts of the skater, then delete him, the menu and the pictures. */
CharacterEditor::~CharacterEditor()
{
    ClearRegion(mAnimRegion, 1, 0);
    for (Sint32 i = 0; i < SkaterCount; i++)
    {
        delete mpSkater[i];
        mCustomSkater[i].SaveLook(i);
    }
    StoreParts();
    delete mpBackground;
    delete mpMenu;
    delete mpProperties;
    delete mpMenuProps;
    delete mpValueProperties;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpMenuItem[i];
    delete mpNameControl;
    delete mpDialogBox;
    delete mpDots;
    delete mpLeftArrow;
    delete mpRightArrow;
    delete mpLayoutTool;
}

/** Take the parts from the skater that is saved. */
void CharacterEditor::LoadParts()
{
    for (Sint32 i = 0; i < SCustomLook::PartCount; i++)
        mPart[i] = CustomSkaterLook[0].Part[i];
}

/** Save the parts that were chosen. */
void CharacterEditor::StoreParts()
{
    for (Sint32 i = 0; i < SCustomLook::PartCount; i++)
        CustomSkaterLook[0].Part[i] = mPart[i];
}

/** Place the camera and dress the skater in the saved parts. He shows his first animation. */
void CharacterEditor::set_up_3d()
{
    TimeScale = NormalTimeScale;

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = -140;
    MikeCamera[0].Position.vz = -130;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    for (Sint32 i = 0; i < SkaterCount; i++)
    {
        mCustomSkater[i].Init(mAnimRegion, i, 0, "sk2def", "anims_fe");
        mCustomSkater[i].SetTextures(HEAD_BODY_GROUP, mPart[HEAD_BODY_GROUP], mSkinTone);
        mCustomSkater[i].SynchronizeFace(mPart[UPPER_LOGO], mPart[LOWER_BODY_GROUP], mPart[SHIN_BODY_GROUP], mSkinTone);
        mCustomSkater[i].SetTextures(SHOE_BODY_GROUP, mPart[SHOE_BODY_GROUP], mSkinTone);

        mpSkater[i] = new CSuper;
        mpSkater[i]->mpLight = &Skater_CreateLight;
        mpSkater[i]->mPos.vx = 0;
        mpSkater[i]->mPos.vy = 0;
        mpSkater[i]->InitItem(mCustomSkater[i].GetRegionName());
        mCustomSkater[i].PatchAnimationOrder(mpSkater[i]);
        mpSkater[i]->SetAnimSpeed(CSuper::AnimationFrameUnit);
        mpSkater[i]->CycleAnim(0, 1);
        Create_Fatten(mpSkater[i], &mCustomSkater[i]);
    }
}

/** Copy the fonts of the title, the values, the prompts and the menu. Nothing draws with the one of the values. */
void CharacterEditor::set_up_fonts()
{
    mTitleFont = *FontManager::GetFont("s2font1.fnt");
    mTitleFont.JustX = JUST_CENTER;
    mTitleFont.JustY = JUST_BASELINE;
    mTitleFont.setRGB(128, 128, 128);
    mTitleFont.Shadow = false;
    mTitleFont.SpaceX = 0;
    mTitleFont.SpaceY = 0;
    mTitleFont.Scale = NormalTextScale;

    mFont = *FontManager::GetFont("s2skata2.fnt");
    mFont.JustX = JUST_LEFT;
    mFont.JustY = JUST_BASELINE;
    mFont.setRGB(128, 128, 128);
    mFont.Shadow = false;
    mFont.SpaceX = 0;
    mFont.SpaceY = 0;
    mFont.Scale = NormalTextScale;

    mPromptFont = *FontManager::GetFont("s2font2.fnt");
    mPromptFont.JustX = JUST_LEFT;
    mPromptFont.JustY = JUST_BASELINE;
    mPromptFont.setRGB(128, 128, 128);
    mPromptFont.Shadow = false;
    mPromptFont.SpaceX = 0;

    mMenuFont = *FontManager::GetFont("s2menu1.fnt");
    mMenuFont.JustX = JUST_LEFT;
    mMenuFont.JustY = JUST_BASELINE;
    mMenuFont.setRGB(128, 128, 128);
    mMenuFont.Shadow = false;
    mMenuFont.SpaceX = 0;
    mMenuFont.SpaceY = 0;
    mMenuFont.Scale = NormalTextScale;
}

/**
 * Build the menu of the present window: who the skater is, his clothes with their colors, or
 * his skills. Each ends with an item to continue.
 */
void CharacterEditor::set_up_menu()
{
    mpMenu = new ScrollingMenu2(42, 47, 239, 150, JUST_LEFT, 3, 6, true);

    // No item is drawn with these.
    mpProperties = new TextMenuProperties;
    mpProperties->TheFont = *FontManager::GetFont("s2font1.fnt");
    mpProperties->TheFont.JustX = JUST_LEFT;
    mpProperties->TheFont.JustY = JUST_BASELINE;
    mpProperties->TheFont.setRGB(128, 128, 128);
    mpProperties->TheFont.Shadow = false;
    mpProperties->TheFont.SpaceX = 0;
    mpProperties->TheFont.SpaceY = 0;
    mpProperties->BigScale = NormalTextScale;
    mpProperties->NormalScale = NormalTextScale;

    mpMenuProps = new TextMenuProperties;
    mpMenuProps->TheFont = *FontManager::GetFont("s2menu1.fnt");
    mpMenuProps->TheFont.JustX = JUST_RIGHT;
    mpMenuProps->TheFont.JustY = JUST_BASELINE;
    mpMenuProps->TheFont.setRGB(255, 96, 32);
    mpMenuProps->TheFont.Shadow = false;
    mpMenuProps->TheFont.SpaceX = 0;
    mpMenuProps->TheFont.SpaceY = 0;
    mpMenuProps->BigScale = LargeTextScale;
    mpMenuProps->NormalScale = NormalTextScale;

    mpValueProperties = new TextMenuProperties;
    mpValueProperties->TheFont = *FontManager::GetFont("s2skata2.fnt");
    mpValueProperties->TheFont.JustX = JUST_CENTER;
    mpValueProperties->TheFont.JustY = JUST_BASELINE;
    mpValueProperties->TheFont.setRGB(255, 96, 32);
    mpValueProperties->TheFont.Shadow = false;
    mpValueProperties->TheFont.SpaceX = 0;
    mpValueProperties->TheFont.SpaceY = 0;
    mpValueProperties->BigScale = LargeTextScale;
    mpValueProperties->NormalScale = NormalTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpMenuItem[i] = 0;

    switch (mWindow)
    {
    case CREATE_EDITPERSONALINFO:
        mpMenuItem[SLOT_NAME] = new ColumnTextMenuItem(PERSONALINFO_NAME, "name", *mpMenuProps, 2, 0, 0);
        mpMenuItem[SLOT_HOMETOWN] = new ColumnTextMenuItem(PERSONALINFO_HOMETOWN, "hometown", *mpMenuProps, 2, 0, 0);
        mpMenuItem[SLOT_AGE] = new NumberMenuItem(
            PERSONALINFO_AGE, "age", GCareer.CustomSkater[SelectedCustomSkater].Age, MIN_AGE, MAX_AGE, ValueX, *mpMenuProps, mpValueProperties, mpLeftArrow, mpRightArrow);
        mpMenuItem[SLOT_STYLE] = new TextMenuItem(PERSONALINFO_STYLE, "style", *mpMenuProps);
        mpMenuItem[SLOT_STYLE_SPACE] = new TextMenuItem(PERSONALINFO_SPACE, "style", *mpMenuProps);
        mpMenuItem[SLOT_STYLE_SPACE]->Selectable = false;
        mpMenuItem[SLOT_STANCE] = new TextMenuItem(PERSONALINFO_STANCE, "stance", *mpMenuProps);
        mpMenuItem[SLOT_STANCE_SPACE] = new TextMenuItem(PERSONALINFO_SPACE, "stance", *mpMenuProps);
        mpMenuItem[SLOT_STANCE_SPACE]->Selectable = false;
        mpMenuItem[SLOT_WEIGHT] = new ColumnTextMenuItem(PERSONALINFO_WEIGHT, "weight", *mpMenuProps, 2, mpLeftArrow, mpRightArrow);
        mpMenuItem[SLOT_MUSIC] = new ColumnTextMenuItem(PERSONALINFO_MUSIC, "music", *mpMenuProps, 2, mpLeftArrow, mpRightArrow);
        mpMenuItem[SLOT_MUSIC]->Selectable = false;
        mpMenuItem[SLOT_CONTINUE] = new TextMenuItem(ContinueItem, "         continue", *mpMenuProps);
        break;

    case CREATE_EDITAPPEARANCE:
        ColorMenuItem *pColor;
        mpMenuItem[APPEARANCE_SLOT_COMPLEXION] = new ColumnTextMenuItem(APPEARANCE_SKIN, "skin", *mpMenuProps, 2, mpLeftArrow, mpRightArrow);
        mpMenuItem[APPEARANCE_SLOT_HEAD] = new ColumnTextMenuItem(APPEARANCE_HEAD_UNIFIED, "head", *mpMenuProps, 2, mpLeftArrow, mpRightArrow);
        pColor = new ColorMenuItem(APPEARANCE_CAP_COLOR, "cap color", *mpMenuProps, Swatches, NUM_SWATCHES, mpLeftArrow, mpRightArrow);
        mpMenuItem[APPEARANCE_SLOT_CAP_COLOR] = pColor;
        pColor->setVal(mCustomSkater[mSlot].mColor[SKATERCOLOR_CAP]);
        mpMenuItem[APPEARANCE_SLOT_TORSO] = new ColumnTextMenuItem(APPEARANCE_TORSO_UNIFIED, "torso", *mpMenuProps, 2, mpLeftArrow, mpRightArrow);
        mpMenuItem[APPEARANCE_SLOT_LOGO] = new ColumnTextMenuItem(APPEARANCE_CHEST_TEX, "logo", *mpMenuProps, 2, mpLeftArrow, mpRightArrow);
        pColor = new ColorMenuItem(APPEARANCE_SHIRT_COLOR, "shirt color", *mpMenuProps, Swatches, NUM_SWATCHES, mpLeftArrow, mpRightArrow);
        mpMenuItem[APPEARANCE_SLOT_SHIRT_COLOR] = pColor;
        pColor->setVal(mCustomSkater[mSlot].mColor[SKATERCOLOR_SHIRT]);
        pColor = new ColorMenuItem(APPEARANCE_SLEEVE_COLOR, "sleeve color", *mpMenuProps, Swatches, NUM_SWATCHES, mpLeftArrow, mpRightArrow);
        mpMenuItem[APPEARANCE_SLOT_SLEEVE_COLOR] = pColor;
        pColor->setVal(mCustomSkater[mSlot].mColor[SKATERCOLOR_SLEEVES]);
        mpMenuItem[APPEARANCE_SLOT_LEGS] = new ColumnTextMenuItem(APPEARANCE_LEGS_UNIFIED, "legs", *mpMenuProps, 2, mpLeftArrow, mpRightArrow);
        pColor = new ColorMenuItem(APPEARANCE_PANTS_COLOR, "pants color", *mpMenuProps, Swatches, NUM_SWATCHES, mpLeftArrow, mpRightArrow);
        mpMenuItem[APPEARANCE_SLOT_PANTS_COLOR] = pColor;
        pColor->setVal(mCustomSkater[mSlot].mColor[SKATERCOLOR_PANTS]);
        mpMenuItem[APPEARANCE_SLOT_SHINS] = new ColumnTextMenuItem(APPEARANCE_SHIN_TEX, "shins", *mpMenuProps, 2, mpLeftArrow, mpRightArrow);
        mpMenuItem[APPEARANCE_SLOT_SHOES] = new ColumnTextMenuItem(APPEARANCE_SHOE_TEX, "shoes", *mpMenuProps, 2, mpLeftArrow, mpRightArrow);
        mpMenuItem[APPEARANCE_SLOT_CONTINUE] = new TextMenuItem(ContinueItem, "         continue", *mpMenuProps);
        break;

    case CREATE_EDITSTATS:
        SCharacterProgress *pProgress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
        mpMenuItem[0] = new StatsMenuItem(STATS_AIR, "air", *mpMenuProps, mpDots, pProgress->Stats[STATS_AIR], mpLeftArrow, mpRightArrow);
        mpMenuItem[1] = new StatsMenuItem(STATS_HANGTIME, "hang time", *mpMenuProps, mpDots, pProgress->Stats[STATS_HANGTIME], mpLeftArrow, mpRightArrow);
        mpMenuItem[2] = new StatsMenuItem(STATS_OLLIE, "ollie", *mpMenuProps, mpDots, pProgress->Stats[STATS_OLLIE], mpLeftArrow, mpRightArrow);
        mpMenuItem[3] = new StatsMenuItem(STATS_SPEED, "speed", *mpMenuProps, mpDots, pProgress->Stats[STATS_SPEED], mpLeftArrow, mpRightArrow);
        mpMenuItem[4] = new StatsMenuItem(STATS_SPIN, "spin", *mpMenuProps, mpDots, pProgress->Stats[STATS_SPIN], mpLeftArrow, mpRightArrow);
        mpMenuItem[5] = new StatsMenuItem(STATS_LANDING, "landing", *mpMenuProps, mpDots, pProgress->Stats[STATS_LANDING], mpLeftArrow, mpRightArrow);
        mpMenuItem[6] = new StatsMenuItem(STATS_SWITCH, "switch", *mpMenuProps, mpDots, pProgress->Stats[STATS_SWITCH], mpLeftArrow, mpRightArrow);
        mpMenuItem[7] = new StatsMenuItem(STATS_RAILBALANCE, "rail bal", *mpMenuProps, mpDots, pProgress->Stats[STATS_RAILBALANCE], mpLeftArrow, mpRightArrow);
        mpMenuItem[8] = new StatsMenuItem(STATS_LIPBALANCE, "lip bal", *mpMenuProps, mpDots, pProgress->Stats[STATS_LIPBALANCE], mpLeftArrow, mpRightArrow);
        mpMenuItem[9] = new StatsMenuItem(STATS_MANUALS, "manuals", *mpMenuProps, mpDots, pProgress->Stats[STATS_MANUALS], mpLeftArrow, mpRightArrow);
        mpMenuItem[NUMSTATS] = new TextMenuItem(ContinueItem, "         continue", *mpMenuProps);
        break;
    }

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0) mpMenu->addItem(mpMenuItem[i]);
    }

    mpMenu->activate();

    if (mWindow == CREATE_EDITPERSONALINFO)
    {
        // The titles stand beside the middle of the pictures, which are two lines high.
        mpMenuItem[SLOT_STYLE]->setXY(mpMenuItem[SLOT_STYLE]->X, mpMenuItem[SLOT_STYLE]->Y + 6);
        mpMenuItem[SLOT_STYLE_SPACE]->setXY(mpMenuItem[SLOT_STYLE_SPACE]->X, mpMenuItem[SLOT_STYLE_SPACE]->Y + 19);
        mpMenuItem[SLOT_STANCE]->setXY(mpMenuItem[SLOT_STANCE]->X, mpMenuItem[SLOT_STANCE]->Y + 26);
    }
}

/** Go to a window: delete the menu of the last one and build its own, and let the title fly in again. */
void CharacterEditor::SetWindow(Sint32 window)
{
    if (mpMenu != 0)
    {
        delete mpMenu;
        mpMenu = 0;
    }
    if (mpProperties != 0)
    {
        delete mpProperties;
        mpProperties = 0;
    }
    if (mpMenuProps != 0)
    {
        delete mpMenuProps;
        mpMenuProps = 0;
    }
    if (mpValueProperties != 0)
    {
        delete mpValueProperties;
        mpValueProperties = 0;
    }
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0)
        {
            delete mpMenuItem[i];
            mpMenuItem[i] = 0;
        }
    }
    if (mpNameControl != 0)
    {
        delete mpNameControl;
        mpNameControl = 0;
    }
    if (mpDialogBox != 0)
    {
        delete mpDialogBox;
        mpDialogBox = 0;
    }

    mpTitle->mHomeX = -256;
    mpTitle->SnapToHomeX();
    mpTitle->mHomeX = 32;
    mWindow = window;
    set_up_menu();
    UpdateColors();
}

/**
 * Load the next texture the skater waits for; return whether all are loaded. The skin tone
 * is handed on, but nothing uses it.
 */
bool CustomSkater::UpdateSpooling(Sint32 skinTone)
{
    return mSpooler.Update(skinTone, this);
}

/**
 * Put a loaded texture on a part of the skater, in the chosen color.
 */
void CustomSkater::HandleSpooledData(Uint8 *pData, Uint32 checksum, Sint32 texPart, char *filename, Sint32 setID, Sint32 logoFlag)
{
    ReplaceTextureData(checksum, (char *)pData, filename);
    if (texPart == TEXPART_CHEST) ReplaceTextureData(mPelvisChecksum, (char *)pData, filename);
    strcpy(mpTextureNames[texPart], filename);
    set_selected_palette(texPart, checksum);

    if (texPart == TEXPART_CHEST && logoFlag)
        UpdateColor(TEXPART_CHEST, 0, 0, 0, 1);
    else
        UpdateColor(texPart, 0, 0, 0, 0);
}

/** Turn the skater with Square and Circle, load his textures and run the present window. */
void CharacterEditor::update()
{
    for (Sint32 i = 0; i < SkaterCount; i++)
    {
        mpSkater[i]->InterleaveAI();
        if (Pad[0].Square.Pressed) mpSkater[i]->mAngles.vy += TurnSpeed;
        if (Pad[0].Circle.Pressed) mpSkater[i]->mAngles.vy -= TurnSpeed;
    }

    if (mCustomSkater[mSlot].UpdateSpooling(mSkinTone)) UpdateColors();

    switch (mWindow)
    {
    case CREATE_EDITPERSONALINFO: UpdatePersonalInfo(); break;
    case CREATE_EDITAPPEARANCE: UpdateAppearance(); break;
    case CREATE_EDITSTATS: UpdateStats(); break;
    }
    ScreenElementList::update();
    mpLayoutTool->update(&mTitleFont);
}

/**
 * Bring the camera close to the part of the skater that is being chosen, or show all of him,
 * then draw him, the present window, the other elements and the background.
 */
void CharacterEditor::draw(Sint32 x, Sint32 y)
{
    Sint32 frameColor = 0xA000;

    pViewport->xL = SCREENWIDTH / 2;
    pViewport->yT = 40;
    pViewport->xR = SCREENWIDTH;
    pViewport->yB = 202;
    pViewport->TanHalf = ModelViewTanHalf;
    MikeCamera[0].Angles.vx = 0;
    MikeCamera[0].Angles.vy = 0;
    MikeCamera[0].Angles.vz = 0;
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = 0;
    MikeCamera[0].Position.vz = 0;
    mpSkater[0]->mPos.vx = 0;
    mpSkater[0]->mPos.vy = 0;
    mpSkater[0]->mPos.vz = 0;

    if (mWindow == CREATE_EDITSTATS)
    {
        MikeCamera[0].Position.vy = -65;
        MikeCamera[0].Position.vz = -360;
        pViewport->yT = 0;
        pViewport->yB = SCREENHEIGHT;
    }
    else
    {
        switch (mpMenu->getHighlighted())
        {
        case APPEARANCE_CAP_COLOR:
        case APPEARANCE_HEAD_UNIFIED:
            MikeCamera[0].Position.vy = -120;
            MikeCamera[0].Position.vz = -168;
            break;
        case APPEARANCE_CHEST_TEX:
        case APPEARANCE_SHIRT_COLOR:
        case APPEARANCE_SLEEVE_COLOR:
        case APPEARANCE_TORSO_UNIFIED:
            MikeCamera[0].Position.vy = -115;
            MikeCamera[0].Position.vz = -168;
            break;
        case APPEARANCE_PANTS_COLOR:
        case APPEARANCE_LEGS_UNIFIED:
            MikeCamera[0].Position.vy = -30;
            MikeCamera[0].Position.vz = -192;
            break;
        case APPEARANCE_SHIN_TEX:
        case APPEARANCE_SHOE_TEX:
            MikeCamera[0].Position.vy = -15;
            MikeCamera[0].Position.vz = -192;
            break;
        case ContinueItem:
        case APPEARANCE_SKIN:
        case PERSONALINFO_NAME:
        case PERSONALINFO_HOMETOWN:
        case PERSONALINFO_AGE:
        case PERSONALINFO_STYLE:
        case PERSONALINFO_STANCE:
        case PERSONALINFO_WEIGHT:
        default:
            MikeCamera[0].Position.vy = -65;
            MikeCamera[0].Position.vz = -288;
            pViewport->yT = 0;
            pViewport->yB = SCREENHEIGHT;
            break;
        }
    }

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    M3dMaths_RotMatrixYXZ(&MikeCamera[0].Angles, &MikeCamera[0].Transform);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);

    // The screen is never hidden, so the frame is not drawn.
    if (mHide)
    {
        DrawLine(256, 40, 512, 40, frameColor);
        DrawLine(256, 202, 512, 202, frameColor);
        DrawLine(256, 40, 256, 202, frameColor);
        DrawLine(512, 40, 512, 202, frameColor);
    }

    for (Sint32 i = 0; i < SkaterCount; i++)
    {
        M3d_RenderSetup(MikeCamera, pViewport, pDoubleBuffer->OrderingTable);
        M3d_BuildTransform(mpSkater[i]);
        M3d_Render(mpSkater[i]);
        M3d_RenderCleanup();
    }

    for (Sint32 i = 0; i < IconCount; i++)
        mpIcon[i]->mHide = 1;

    switch (mWindow)
    {
    case CREATE_EDITPERSONALINFO:
        mpLevelUpWindow->mHide = 1;
        DrawPersonalInfo();
        break;
    case CREATE_EDITAPPEARANCE:
        mpLevelUpWindow->mHide = 1;
        DrawAppearance();
        break;
    case CREATE_EDITSTATS:
        mpLevelUpWindow->mHide = 0;
        DrawStats();
        break;
    }

    if (mpNameControl == 0)
    {
        mpMenu->draw();
        mpTitle->mHide = 0;
        mpName->mHide = 0;
    }
    else
    {
        mpName->mHide = 1;
        mpTitle->mHide = 1;
    }
    ScreenElementList::draw(mScreenX + x, mScreenY + y);
    if (mpBackground != 0) mpBackground->draw(0, 0, 1);
}

/**
 * Write the name of each choice next to its title, and draw a line under each item. The logo
 * of a bare chest is called a tattoo.
 */
void CharacterEditor::DrawAppearance()
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0 && (mpMenuItem[i]->ID < APPEARANCE_CAP_COLOR || mpMenuItem[i]->ID > APPEARANCE_PANTS_COLOR) && mpMenuItem[i]->ID != ContinueItem)
        {
            char text[16];

            switch (mpMenuItem[i]->ID)
            {
            case APPEARANCE_TORSO_UNIFIED:
            {
                SCreateTextureSet *pTorso = GCreateTextureSetDatabase->GetTextureSet(mPart[TORSO_BODY_GROUP]);
                ((ColumnTextMenuItem *)mpMenuItem[i])->setText(pTorso->mpDescription, 1, ValueX, mpValueProperties);
                for (Sint32 j = 0; j < MaxMenuItems; j++)
                {
                    if (mpMenuItem[j] != 0 && mpMenuItem[j]->ID == APPEARANCE_CHEST_TEX)
                    {
                        if (strcmp(pTorso->mpGeomName, "noshirt") == 0 || strcmp(pTorso->mpGeomName, "skinelbw") == 0)
                            ((ColumnTextMenuItem *)mpMenuItem[j])->setText("tattoo", 0, 0, mpMenuProps);
                        else
                            ((ColumnTextMenuItem *)mpMenuItem[j])->setText("logo", 0, 0, mpMenuProps);
                    }
                }
                break;
            }
            case APPEARANCE_LEGS_UNIFIED:
                ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GCreateTextureSetDatabase->GetTextureSet(mPart[LOWER_BODY_GROUP])->mpDescription, 1, ValueX, mpValueProperties);
                break;
            case APPEARANCE_HEAD_UNIFIED:
                ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GCreateTextureSetDatabase->GetTextureSet(mPart[HEAD_BODY_GROUP])->mpDescription, 1, ValueX, mpValueProperties);
                break;
            case APPEARANCE_SKIN:
                sprintf(text, "type %d", mSkinTone + 1);
                ((ColumnTextMenuItem *)mpMenuItem[i])->setText(text, 1, ValueX, mpValueProperties);
                break;
            case APPEARANCE_SHIN_TEX:
                if (mpMenuItem[i]->Selectable)
                    ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GCreateTextureSetDatabase->GetTextureSet(mPart[SHIN_BODY_GROUP])->mpDescription, 1, ValueX, mpValueProperties);
                else
                    ((ColumnTextMenuItem *)mpMenuItem[i])->setText("", 1, ValueX, mpValueProperties);
                break;
            case APPEARANCE_SHOE_TEX:
                ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GCreateTextureSetDatabase->GetTextureSet(mPart[SHOE_BODY_GROUP])->mpDescription, 1, ValueX, mpValueProperties);
                break;
            case APPEARANCE_CHEST_TEX:
                if (mPart[UPPER_LOGO] != mPart[TORSO_BODY_GROUP])
                    ((ColumnTextMenuItem *)mpMenuItem[i])->setText(GCreateTextureSetDatabase->GetTextureSet(mPart[UPPER_LOGO])->mpDescription, 1, ValueX, mpValueProperties);
                else
                    ((ColumnTextMenuItem *)mpMenuItem[i])->setText("None", 1, ValueX, mpValueProperties);
                break;
            default:
                // No item of the menu gets here.
                ((ColumnTextMenuItem *)mpMenuItem[i])->setText("UNAVAILABLE", 1, ValueX, mpValueProperties);
                break;
            }
            mpMenuItem[i]->JustX = JUST_CENTER;
        }
    }

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0)
        {
            Sint32 lineX = mpMenuItem[i]->X;
            Sint32 bottom = mpMenuItem[i]->Y + mpMenuItem[i]->H;
            Sint32 lineY = bottom + 2;
            if (bottom >= 43 && bottom <= 196) DrawColoredBox2(lineX, lineY, 224, 1, 64, 64, 128);
        }
    }
}

/**
 * Draw the letters while a name is entered. Otherwise write the values next to their titles,
 * show the pictures of the style and the stance with blinking arrows, and draw the lines
 * between the items.
 */
void CharacterEditor::DrawPersonalInfo()
{
    if (mpNameControl != 0)
    {
        mpNameControl->draw();
        return;
    }

    char text[32];

    mpName->setString(GCareer.CustomSkater[SelectedCustomSkater].Name);
    ((ColumnTextMenuItem *)mpMenuItem[SLOT_NAME])->setText(GCareer.CustomSkater[SelectedCustomSkater].Name, 1, ValueX, mpValueProperties);
    ((ColumnTextMenuItem *)mpMenuItem[SLOT_HOMETOWN])->setText(GCareer.CustomSkater[SelectedCustomSkater].Hometown, 1, ValueX, mpValueProperties);

    switch (GCareer.CustomSkater[SelectedCustomSkater].Style)
    {
    case STYLE_VERT: mpIcon[CAS_ICON_VERT]->mHide = 0; break;
    case STYLE_STREET: mpIcon[CAS_ICON_STREET]->mHide = 0; break;
    case STYLE_ALLAROUND: mpIcon[CAS_ICON_ALLAROUND]->mHide = 0; break;
    }
    switch (GCareer.CustomSkater[SelectedCustomSkater].Stance)
    {
    case StanceGoofy: mpIcon[CAS_ICON_GOOFY]->mHide = 0; break;
    case StanceRegular: mpIcon[CAS_ICON_REGULAR]->mHide = 0; break;
    }

    // The number of the music is handed along, but none of the texts shows it.
    switch (GCareer.CustomSkater[SelectedCustomSkater].Music)
    {
    case MUSIC_PUNK: sprintf(text, "Punk", GCareer.CustomSkater[SelectedCustomSkater].Music); break;
    case MUSIC_RAP: sprintf(text, "Rap", GCareer.CustomSkater[SelectedCustomSkater].Music); break;
    case MUSIC_BRITNEY: sprintf(text, "Britney", GCareer.CustomSkater[SelectedCustomSkater].Music); break;
    default: sprintf(text, "Top 40", GCareer.CustomSkater[SelectedCustomSkater].Music); break;
    }
    ((ColumnTextMenuItem *)mpMenuItem[SLOT_MUSIC])->setText(text, 1, ValueX, mpValueProperties);
    ((TextMenuItem *)mpMenuItem[SLOT_STYLE_SPACE])->setText("");
    ((TextMenuItem *)mpMenuItem[SLOT_STANCE_SPACE])->setText("");

    sprintf(text, "%d lbs", GCareer.CustomSkater[SelectedCustomSkater].Weight * GCareer.CustomSkater[SelectedCustomSkater].Weight * NormalPounds / FullBuildSquared);
    ((ColumnTextMenuItem *)mpMenuItem[SLOT_WEIGHT])->setText(text, 1, ValueX, mpValueProperties);

    for (Sint32 i = 0; i <= SLOT_CONTINUE; i++)
    {
        Sint32 lineX = mpMenuItem[i]->X;
        Sint32 lineY = mpMenuItem[i]->Y + mpMenuItem[i]->H + 2;
        if (i != SLOT_STYLE && i != SLOT_STANCE) DrawColoredBox2(lineX, lineY, 224, 1, 64, 64, 128);

        if (Xblanks % ArrowBlinkPeriod > ArrowBlinkPeriod / 2)
        {
            if (mpMenuItem[i]->ID == PERSONALINFO_STYLE && mpMenu->getHighlighted() == PERSONALINFO_STYLE)
            {
                mpLeftArrow->draw(162, 100, 0);
                mpRightArrow->draw(242, 100, 0);
            }
            else if (mpMenuItem[i]->ID == PERSONALINFO_STANCE && mpMenu->getHighlighted() == PERSONALINFO_STANCE)
            {
                mpLeftArrow->draw(162, 128, 0);
                mpRightArrow->draw(242, 128, 0);
            }
        }
    }
}

/** Draw an open question and a line under each skill. */
void CharacterEditor::DrawStats()
{
    if (mpDialogBox != 0) mpDialogBox->draw();
    for (Sint32 i = 0; i < NUMSTATS + 1; i++)
    {
        Sint32 lineX = mpMenuItem[i]->X;
        Sint32 lineY = mpMenuItem[i]->Y + mpMenuItem[i]->H + 2;
        DrawColoredBox2(lineX, lineY, 224, 1, 64, 64, 128);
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

/** Move through the menu of clothes, and change the highlighted part of the skater with left and right. */
void CharacterEditor::UpdateAppearance()
{
    bool previous = false;
    bool next = false;

    if (Pad[0].Left.Triggered)
    {
        // The items with a color take the press themselves.
        Sint32 item = mpMenu->getHighlighted();
        if (item < APPEARANCE_CAP_COLOR || item > APPEARANCE_PANTS_COLOR)
        {
            SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
            Pad[0].Left.Triggered = 0;
        }
        previous = true;
    }
    if (Pad[0].Right.Triggered)
    {
        // The items with a color take the press themselves.
        Sint32 item = mpMenu->getHighlighted();
        if (item < APPEARANCE_CAP_COLOR || item > APPEARANCE_PANTS_COLOR)
        {
            SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
            Pad[0].Right.Triggered = 0;
        }
        next = true;
    }

    mpMenu->processPress(Menu_GetPress(0));
    mpMenu->update();

    if (previous || next)
    {
        Sint32 item = mpMenu->getHighlighted();

        Sint32 slot;
        for (slot = 0; slot < MaxMenuItems; slot++)
        {
            if (item == mpMenuItem[slot]->ID) break;
        }

        switch (item)
        {
        case APPEARANCE_SKIN:
            mSkinTone += next ? 1 : -1;
            if (mSkinTone < 0)
                mSkinTone = LastSkinTone;
            else if (mSkinTone > LastSkinTone)
                mSkinTone = 0;
            mPart[HEAD_BODY_GROUP] =
                GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, GCreateTextureSetDatabase->RootTextureSetID(NoBaseSet, mPart[HEAD_BODY_GROUP]), next ? 1 : -1);
            mSkinParentID = mPart[HEAD_BODY_GROUP];
            mCustomSkater[mSlot].SetTextures(HEAD_BODY_GROUP, mPart[HEAD_BODY_GROUP], mSkinTone);
            mCustomSkater[mSlot].SynchronizeFace(mPart[UPPER_LOGO], mPart[LOWER_BODY_GROUP], mPart[SHIN_BODY_GROUP], mSkinTone);
            break;
        case APPEARANCE_HEAD_UNIFIED:
            mPart[HEAD_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(mSkinParentID, mPart[HEAD_BODY_GROUP], next ? 1 : -1);
            mCustomSkater[mSlot].SetTextures(HEAD_BODY_GROUP, mPart[HEAD_BODY_GROUP], mSkinTone);
            break;
        case APPEARANCE_TORSO_UNIFIED:
            mPart[TORSO_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, mPart[TORSO_BODY_GROUP], next ? 1 : -1);
            mPart[UPPER_LOGO] = mPart[TORSO_BODY_GROUP];
            mCustomSkater[mSlot].SetTextures(TORSO_BODY_GROUP, mPart[UPPER_LOGO], mSkinTone);
            break;
        case APPEARANCE_CHEST_TEX:
            mPart[UPPER_LOGO] = GCreateTextureSetDatabase->NextTextureSetID(mPart[TORSO_BODY_GROUP], mPart[UPPER_LOGO], next ? 1 : -1);
            mCustomSkater[mSlot].SetTextures(TORSO_BODY_GROUP, mPart[UPPER_LOGO], mSkinTone);
            break;
        case APPEARANCE_LEGS_UNIFIED:
            mPart[LOWER_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, mPart[LOWER_BODY_GROUP], next ? 1 : -1);
            mCustomSkater[mSlot].SetTextures(LOWER_BODY_GROUP, mPart[LOWER_BODY_GROUP], mSkinTone);
            mCustomSkater[mSlot].SetTextures(SHOE_BODY_GROUP, mPart[SHOE_BODY_GROUP], mSkinTone);
            break;
        case APPEARANCE_SHIN_TEX:
            mPart[SHIN_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, mPart[SHIN_BODY_GROUP], next ? 1 : -1);
            mCustomSkater[mSlot].SetTextures(SHIN_BODY_GROUP, mPart[SHIN_BODY_GROUP], mSkinTone);
            break;
        case APPEARANCE_SHOE_TEX:
            mPart[SHOE_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, mPart[SHOE_BODY_GROUP], next ? 1 : -1);
            mCustomSkater[mSlot].SetTextures(SHOE_BODY_GROUP, mPart[SHOE_BODY_GROUP], mSkinTone);
            break;
        case APPEARANCE_SHIRT_COLOR:
            // The sleeves take each new color of the shirt.
            for (Sint32 i = 0; i < MaxMenuItems; i++)
            {
                if (mpMenuItem[i] != 0 && mpMenuItem[i]->ID == APPEARANCE_SLEEVE_COLOR)
                {
                    Sint32 color = ((ColorMenuItem *)mpMenuItem[slot])->getVal();
                    ((ColorMenuItem *)mpMenuItem[i])->setVal(color);
                }
            }
            break;
        }

        UpdateColors();
        mCustomSkater[mSlot].PatchAnimationOrder(mpSkater[mSlot]);
    }
}

/**
 * Test whether the chosen head has a cap, the torso forearms of their own, or the legs show
 * the socks. Every skater has the other textures.
 */
bool CharacterEditor::has_texture(Sint32 texture)
{
    switch (texture)
    {
    case TEXPART_CAP: return GCreateTextureSetDatabase->GetTextureSet(mPart[HEAD_BODY_GROUP])->mHasExtraPart != 0;
    case TEXPART_FOREARM: return GCreateTextureSetDatabase->GetTextureSet(mPart[UPPER_LOGO])->mHasExtraPart != 0;
    case TEXPART_SHIN: return GCreateTextureSetDatabase->GetTextureSet(mPart[LOWER_BODY_GROUP])->mHasExtraPart != 0;
    }
    return true;
}

/**
 * Test whether the chest or the upper arms are bare: their textures then come in every
 * complexion. For any other texture nothing is returned, and nothing asks for one.
 */
bool CharacterEditor::is_skin(Sint32 texture)
{
    switch (texture)
    {
    case TEXPART_CHEST: return GCreateTextureSetDatabase->GetTextureSet(mPart[UPPER_LOGO])->mpTexture[0]->mpFilename[SKIN_TONE_DIGIT] != '0';
    case TEXPART_BICEP: return GCreateTextureSetDatabase->GetTextureSet(mPart[UPPER_LOGO])->mpTexture[1]->mpFilename[SKIN_TONE_DIGIT] != '0';
    }
}

/**
 * Recolor the clothes with the colors chosen in the menu, set the colors that its bars start
 * from, and gray out what the chosen clothes do not have. The other two windows have no colors.
 */
void CharacterEditor::UpdateColors()
{
    if (mWindow == CREATE_EDITSTATS || mWindow == CREATE_EDITPERSONALINFO) return;

    Sint32 hue;
    Sint32 saturation;
    Sint32 value;
    Sint32 baseHue;
    Sint32 baseSaturation;
    Sint32 baseValue;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMenuItem[i] != 0)
        {
            if (mpMenuItem[i]->ID == APPEARANCE_CAP_COLOR)
            {
                mpMenuItem[i]->Selectable = has_texture(TEXPART_CAP);
                if (mpMenuItem[i]->Selectable)
                {
                    ((ColorMenuItem *)mpMenuItem[i])->getColor(&hue, &saturation, &value);
                    mCustomSkater[mSlot].SetHSV(TEXPART_CAP, hue, saturation, value, 0);
                    mCustomSkater[mSlot].GetRepresentativeHSV(TEXPART_CAP, &baseHue, &baseSaturation, &baseValue, 0);
                    ((ColorMenuItem *)mpMenuItem[i])->setRepresentativeHSV(baseHue, baseSaturation, baseValue);
                }
                mCustomSkater[mSlot].UpdateColor(TEXPART_CAP, 0, 0, 0, 0);
            }
            else if (mpMenuItem[i]->ID == APPEARANCE_CHEST_TEX)
            {
                mpMenuItem[i]->Selectable = GCreateTextureSetDatabase->NextTextureSetID(mPart[TORSO_BODY_GROUP], mPart[UPPER_LOGO], 1) != mPart[UPPER_LOGO];
            }
            else if (mpMenuItem[i]->ID == APPEARANCE_SHIN_TEX)
            {
                mpMenuItem[i]->Selectable = has_texture(TEXPART_SHIN);
            }
            else if (mpMenuItem[i]->ID == APPEARANCE_SHIRT_COLOR)
            {
                mpMenuItem[i]->Selectable = !is_skin(TEXPART_CHEST);
                SCreateTextureSet *pTorso = GCreateTextureSetDatabase->GetTextureSet(mPart[UPPER_LOGO]);
                if (mpMenuItem[i]->Selectable)
                {
                    ((ColorMenuItem *)mpMenuItem[i])->getColor(&hue, &saturation, &value);
                    mCustomSkater[mSlot].SetHSV(TEXPART_CHEST, hue, saturation, value, pTorso->mpTexture[0]->mHasLogo);
                    mCustomSkater[mSlot].GetRepresentativeHSV(TEXPART_CHEST, &baseHue, &baseSaturation, &baseValue, pTorso->mpTexture[0]->mHasLogo);
                    ((ColorMenuItem *)mpMenuItem[i])->setRepresentativeHSV(baseHue, baseSaturation, baseValue);
                }
                mCustomSkater[mSlot].UpdateColor(TEXPART_CHEST, 0, 0, 0, pTorso->mpTexture[0]->mHasLogo);
                mCustomSkater[mSlot].UpdateColor(TEXPART_BICEP, 0, 0, 0, 0);
            }
            else if (mpMenuItem[i]->ID == APPEARANCE_SLEEVE_COLOR)
            {
                mpMenuItem[i]->Selectable = !is_skin(TEXPART_BICEP);
                if (mpMenuItem[i]->Selectable)
                {
                    ((ColorMenuItem *)mpMenuItem[i])->getColor(&hue, &saturation, &value);
                    mCustomSkater[mSlot].SetHSV(TEXPART_BICEP, hue, saturation, value, 0);
                    mCustomSkater[mSlot].GetRepresentativeHSV(TEXPART_BICEP, &baseHue, &baseSaturation, &baseValue, 0);
                    ((ColorMenuItem *)mpMenuItem[i])->setRepresentativeHSV(baseHue, baseSaturation, baseValue);
                }
                mCustomSkater[mSlot].UpdateColor(TEXPART_BICEP, 0, 0, 0, 0);
            }
            else if (mpMenuItem[i]->ID == APPEARANCE_PANTS_COLOR)
            {
                ((ColorMenuItem *)mpMenuItem[i])->getColor(&hue, &saturation, &value);
                mCustomSkater[mSlot].SetHSV(TEXPART_THIGH, hue, saturation, value, 0);
                mCustomSkater[mSlot].GetRepresentativeHSV(TEXPART_THIGH, &baseHue, &baseSaturation, &baseValue, 0);
                ((ColorMenuItem *)mpMenuItem[i])->setRepresentativeHSV(baseHue, baseSaturation, baseValue);
                mCustomSkater[mSlot].UpdateColor(TEXPART_THIGH, 0, 0, 0, 0);
            }
        }
    }
}

/**
 * Handle the letters while a name is entered. Otherwise move through the menu, open the
 * letters for the name or the hometown with X, and change the other values with left and right.
 */
void CharacterEditor::UpdatePersonalInfo()
{
    bool previous = false;
    bool next = false;

    if (mpNameControl != 0)
    {
        Sint32 result = mpNameControl->processPress(Menu_GetPress(0));
        if (result == NAME_ENTERED)
        {
            switch (mpMenu->getHighlighted())
            {
            case PERSONALINFO_NAME:
                strcpy(GCareer.CustomSkater[SelectedCustomSkater].Name, mpNameControl->GetName());
                mpName->setString(GCareer.CustomSkater[SelectedCustomSkater].Name);
                break;
            case PERSONALINFO_HOMETOWN: strcpy(GCareer.CustomSkater[SelectedCustomSkater].Hometown, mpNameControl->GetName()); break;
            }
            delete mpNameControl;
            mpNameControl = 0;
        }
        else if (result == NAME_CANCELED)
        {
            delete mpNameControl;
            mpNameControl = 0;
        }
    }
    else
    {
        if (Pad[0].Left.Triggered)
        {
            SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
            Pad[0].Left.Triggered = 0;
            previous = true;
        }
        if (Pad[0].Right.Triggered)
        {
            SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
            Pad[0].Right.Triggered = 0;
            next = true;
        }
        if (Pad[0].X.Triggered)
        {
            Pad[0].X.Triggered = 0;
            switch (mpMenu->getHighlighted())
            {
            case PERSONALINFO_NAME:
                mpNameControl = new NameControl(&mTitleFont, 15, 256, 80, 256, 160);
                mpNameControl->SetDefaultName(GCareer.CustomSkater[SelectedCustomSkater].Name);
                break;
            case PERSONALINFO_HOMETOWN:
                mpNameControl = new NameControl(&mTitleFont, 15, 256, 80, 256, 160);
                mpNameControl->SetDefaultName(GCareer.CustomSkater[SelectedCustomSkater].Hometown);
                break;
            }
        }

        if (previous || next)
        {
            switch (mpMenu->getHighlighted())
            {
            case PERSONALINFO_AGE:
                // The item changes the number itself, so it gets the press back. A mistake of the
                // original: the age is read before that, and never while the button is held down, so
                // the last press and all that holding it changed are lost.
                if (previous) Pad[0].Left.Triggered = 1;
                if (next) Pad[0].Right.Triggered = 1;
                GCareer.CustomSkater[SelectedCustomSkater].Age = ((NumberMenuItem *)mpMenuItem[SLOT_AGE])->getValue();
                break;
            case PERSONALINFO_STYLE:
            {
                Sint32 oldStyle = GCareer.CustomSkater[SelectedCustomSkater].Style;
                if (previous) GCareer.CustomSkater[SelectedCustomSkater].Style--;
                if (next) GCareer.CustomSkater[SelectedCustomSkater].Style++;
                if (GCareer.CustomSkater[SelectedCustomSkater].Style < STYLE_VERT) GCareer.CustomSkater[SelectedCustomSkater].Style = STYLE_ALLAROUND;
                if (GCareer.CustomSkater[SelectedCustomSkater].Style > STYLE_ALLAROUND) GCareer.CustomSkater[SelectedCustomSkater].Style = STYLE_VERT;
                if (GCareer.CustomSkater[SelectedCustomSkater].HasPoints) mpLevelUpWindow->ChangeStyle(oldStyle);
                break;
            }
            case PERSONALINFO_STANCE:
                if (previous) GCareer.CustomSkater[SelectedCustomSkater].Stance--;
                if (next) GCareer.CustomSkater[SelectedCustomSkater].Stance++;
                if (GCareer.CustomSkater[SelectedCustomSkater].Stance < StanceRegular) GCareer.CustomSkater[SelectedCustomSkater].Stance = StanceGoofy;
                if (GCareer.CustomSkater[SelectedCustomSkater].Stance > StanceGoofy) GCareer.CustomSkater[SelectedCustomSkater].Stance = StanceRegular;
                break;
            case PERSONALINFO_MUSIC:
                if (previous) GCareer.CustomSkater[SelectedCustomSkater].Music--;
                if (next) GCareer.CustomSkater[SelectedCustomSkater].Music++;
                if (GCareer.CustomSkater[SelectedCustomSkater].Music < MUSIC_PUNK) GCareer.CustomSkater[SelectedCustomSkater].Music = MUSIC_TOP40;
                if (GCareer.CustomSkater[SelectedCustomSkater].Music > MUSIC_TOP40) GCareer.CustomSkater[SelectedCustomSkater].Music = MUSIC_PUNK;
                break;
            case PERSONALINFO_WEIGHT:
                GCareer.CustomSkater[SelectedCustomSkater].Weight += next ? WeightStep : -WeightStep;
                if (GCareer.CustomSkater[SelectedCustomSkater].Weight <= MinChosenWeight)
                    GCareer.CustomSkater[SelectedCustomSkater].Weight = MinChosenWeight;
                else if (GCareer.CustomSkater[SelectedCustomSkater].Weight >= MaxChosenWeight)
                    GCareer.CustomSkater[SelectedCustomSkater].Weight = MaxChosenWeight;
                mCustomSkater[mSlot].update_model();
                break;
            }
        }
        else if (mpMenu->getHighlighted() == PERSONALINFO_AGE)
        {
            ((NumberMenuItem *)mpMenuItem[SLOT_AGE])->updateRepeat();
        }

        mpMenu->processPress(Menu_GetPress(0));
        mpMenu->update();
    }

    if (ModelIsNew) Create_Fatten(mpSkater[mSlot], &mCustomSkater[mSlot]);
}

/** Move through the menu of the skills, unless a question is open. */
void CharacterEditor::UpdateStats()
{
    if (mpDialogBox == 0)
    {
        if (Pad[0].Left.Triggered || Pad[0].Right.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        mpMenu->processPress(Menu_GetPress(0));
        mpMenu->update();
        mpLevelUpWindow->refresh();
    }
}

/** Store the numbers of the colors chosen in the menu in the skater. */
void CharacterEditor::StoreColors()
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        ColorMenuItem *pItem = (ColorMenuItem *)mpMenuItem[i];
        if (pItem != 0)
        {
            switch (pItem->ID)
            {
            case APPEARANCE_CAP_COLOR: mCustomSkater[mSlot].mColor[SKATERCOLOR_CAP] = pItem->getVal(); break;
            case APPEARANCE_SHIRT_COLOR: mCustomSkater[mSlot].mColor[SKATERCOLOR_SHIRT] = pItem->getVal(); break;
            case APPEARANCE_SLEEVE_COLOR: mCustomSkater[mSlot].mColor[SKATERCOLOR_SLEEVES] = pItem->getVal(); break;
            case APPEARANCE_PANTS_COLOR: mCustomSkater[mSlot].mColor[SKATERCOLOR_PANTS] = pItem->getVal(); break;
            }
        }
    }
}

/**
 * Handle the answer to an open question, or the X and Triangle buttons. X on the last item
 * goes on to the next window, or asks first when points were bought; on any other it moves on
 * to the next one, but the window of who the skater is takes it for a name. Triangle goes back
 * to the window before. When only one window is shown, leaving it leaves the screen.
 *
 * @return CREATE_WAITING while the screen goes on, CREATE_ACCEPTED when it is done and CREATE_CANCELED to go back.
 */
Sint32 CharacterEditor::handlePress()
{
    if (Pad[0].Up.Triggered || Pad[0].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

    if (mpDialogBox != 0)
    {
        Sint32 answer = mpDialogBox->processPress(Menu_GetPress(0));
        if (answer == DIALOG_YES)
        {
            GCareer.CustomSkater[SelectedCustomSkater].HasPoints = 0;
            return CREATE_ACCEPTED;
        }
        if (answer == DIALOG_NO)
        {
            delete mpDialogBox;
            mpDialogBox = 0;
        }
        return CREATE_WAITING;
    }

    if (Pad[0].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        if (mpMenu->getHighlighted() == ContinueItem)
        {
            switch (mWindow)
            {
            case CREATE_EDITPERSONALINFO:
                SetWindow(CREATE_EDITAPPEARANCE);
                if (mExisting) return CREATE_ACCEPTED;
                break;
            case CREATE_EDITAPPEARANCE:
                StoreColors();
                SetWindow(CREATE_EDITSTATS);
                if (mExisting) return CREATE_ACCEPTED;
                break;
            case CREATE_EDITSTATS:
                if (mpLevelUpWindow->PointsChanged())
                {
                    mpDialogBox = new DialogBox(&mTitleFont, mpLevelUpWindow->GetConfirmationMessage(), 256, 120);
                }
                else
                {
                    GCareer.CustomSkater[SelectedCustomSkater].HasPoints = 0;
                    return CREATE_ACCEPTED;
                }
                break;
            }
        }
        else if (mWindow == CREATE_EDITPERSONALINFO && (mpMenu->getHighlighted() == PERSONALINFO_NAME || mpMenu->getHighlighted() == PERSONALINFO_HOMETOWN))
        {
            Pad[0].X.Triggered = 1;
        }
        else if (mpNameControl != 0)
        {
            Pad[0].X.Triggered = 1;
        }
        else
        {
            mpMenu->processPress(PressDown);
        }
    }

    if (Pad[0].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        switch (mWindow)
        {
        case CREATE_EDITPERSONALINFO:
            if (mpNameControl != 0)
            {
                Pad[0].Triangle.Triggered = 1;
                return CREATE_WAITING;
            }
            return CREATE_CANCELED;
        case CREATE_EDITAPPEARANCE:
            StoreColors();
            SetWindow(CREATE_EDITPERSONALINFO);
            if (mExisting) return CREATE_CANCELED;
            break;
        case CREATE_EDITSTATS:
            mpLevelUpWindow->RestorePoints();
            SetWindow(CREATE_EDITAPPEARANCE);
            if (mExisting) return CREATE_CANCELED;
            break;
        }
    }
    return CREATE_WAITING;
}

/**
 * Show the screen, on a dark gray background, until the player leaves it.
 *
 * @param window    The first window.
 * @param existing  Whether only that window is shown, for a skater the player has already chosen.
 * @return MENU_BACK when the player went back, otherwise 0.
 */
Sint32 CharacterEditor_Main(Sint32 window, Sint32 existing)
{
    PREMgr->loadPRE("create.pre", 0);
    GCreateTextureSetDatabase = new CreateTextureSetDatabase;
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2menu1.fnt");
    FontManager::LoadFont("s2skata2.fnt");
    // The count is not used.
    Create_CountTextures();

    CharacterEditor *pEditor = new CharacterEditor(window, existing);
    PREMgr->unloadPRE("create.pre");

    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0x202020;
    Db_UpdateSky();
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 result;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();
        result = pEditor->handlePress();
        if (result == CREATE_ACCEPTED) break;
        if (result == CREATE_CANCELED) break;
        pEditor->update();
        pEditor->draw(0, 0);
        DrawSync(0);
        Pause(1);
        while (Vblanks < GStartTime + NormalFrameBlanks)
        {
        }
        Db_DisplayDraw();
        PollHost();
    }

    Spooler::SpoolMgr->Reset();
    delete pEditor;
    Db_SkyColor = oldSkyColor;
    SelectedSkater = SKATER_CUSTOM;
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2menu1.fnt");
    FontManager::UnloadFont("s2skata2.fnt");
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    SuperMem_CheckForLeaks();
    delete GCreateTextureSetDatabase;
    GCreateTextureSetDatabase = 0;

    if (result == CREATE_CANCELED) return MENU_BACK;
    return 0;
}

/**
 * Build one of the player's skaters for the game, as he was left in the editor.
 *
 * @param animRegion  Region with the animations of the skaters.
 * @param slot        Which of the player's skaters.
 * @return The skater; the caller deletes him.
 */
CustomSkater *Create_InitCustomSkater(Sint32 animRegion, Sint32 slot)
{
    GCreateTextureSetDatabase = new CreateTextureSetDatabase;
    SpoolingSkinTone = GCreateTextureSetDatabase->GetTextureSet(CustomSkaterLook[0].Part[HEAD_BODY_GROUP])->mpTexture[0]->mpFilename[SKIN_TONE_DIGIT] - '1';

    CustomSkater *pSkater = new CustomSkater;
    pSkater->LoadLook(slot);
    pSkater->mForEditor = 0;
    pSkater->Init(animRegion, slot, 0, "sk2def", "anims_fe");
    pSkater->SetTextures(HEAD_BODY_GROUP, CustomSkaterLook[0].Part[HEAD_BODY_GROUP], SpoolingSkinTone);
    pSkater->SynchronizeFace(CustomSkaterLook[0].Part[UPPER_LOGO], CustomSkaterLook[0].Part[LOWER_BODY_GROUP], CustomSkaterLook[0].Part[SHIN_BODY_GROUP], SpoolingSkinTone);
    pSkater->SetTextures(SHOE_BODY_GROUP, CustomSkaterLook[0].Part[SHOE_BODY_GROUP], SpoolingSkinTone);
    pSkater->PrepareForGame();
    pSkater->ClearPalettes();

    delete GCreateTextureSetDatabase;
    GCreateTextureSetDatabase = 0;
    return pSkater;
}

/**
 * Build the player's skaters for the skater selection. Their textures are loaded in the
 * background, by Create_UpdateCustomSkaters. The name is a best guess.
 *
 * @param animRegion  Region with the animations of the skaters.
 * @param numSkaters  Number of skaters to build.
 * @param ppSkaters   Receives the skaters; the caller deletes them.
 */
void Create_InitCustomSkaters(Sint32 animRegion, Sint32 numSkaters, CustomSkater **ppSkaters)
{
    GCreateTextureSetDatabase = new CreateTextureSetDatabase;
    SpoolingSkinTone = GCreateTextureSetDatabase->GetTextureSet(CustomSkaterLook[0].Part[HEAD_BODY_GROUP])->mpTexture[0]->mpFilename[SKIN_TONE_DIGIT] - '1';

    Spooler::SpoolMgr->Reset();
    for (Sint32 i = 0; i < numSkaters; i++)
    {
        CustomSkater *pSkater = new CustomSkater;
        pSkater->mForEditor = 1;
        pSkater->LoadLook(i);
        pSkater->Init(animRegion, i, 0, "sk2def", "anims_fe");
        pSkater->SetTextures(HEAD_BODY_GROUP, CustomSkaterLook[0].Part[HEAD_BODY_GROUP], SpoolingSkinTone);
        printf("%d %d\n", CustomSkaterLook[0].Part[TORSO_BODY_GROUP], CustomSkaterLook[0].Part[UPPER_LOGO]);
        pSkater->SynchronizeFace(CustomSkaterLook[0].Part[UPPER_LOGO], CustomSkaterLook[0].Part[LOWER_BODY_GROUP], CustomSkaterLook[0].Part[SHIN_BODY_GROUP], SpoolingSkinTone);
        pSkater->SetTextures(SHOE_BODY_GROUP, CustomSkaterLook[0].Part[SHOE_BODY_GROUP], SpoolingSkinTone);
        pSkater->PrepareForGame();
        ppSkaters[i] = pSkater;
    }

    delete GCreateTextureSetDatabase;
    GCreateTextureSetDatabase = 0;
}

/**
 * Load the textures the skaters are waiting for. Once all are loaded, the colors kept for
 * them are deleted. Return whether that is so.
 */
bool Create_UpdateCustomSkaters(Sint32 numSkaters, CustomSkater **ppSkaters)
{
    bool done = true;

    for (Sint32 i = 0; i < numSkaters; i++)
    {
        if (!ppSkaters[i]->UpdateSpooling(SpoolingSkinTone)) done = false;
    }
    if (done)
    {
        for (Sint32 i = 0; i < numSkaters; i++)
            ppSkaters[i]->ClearPalettes();
    }
    return done;
}

/**
 * Give a body the model, animation order and weight of one of the player's skaters.
 */
void Create_BuildCustomSkater(CustomSkater *pCustomSkater, CSuper *pBuildSkater)
{
    pBuildSkater->InitItem(pCustomSkater->GetRegionName());
    pCustomSkater->PatchAnimationOrder(pBuildSkater);
    Create_Fatten(pBuildSkater, pCustomSkater);
}

/**
 * Give the models of a body the weight of the skater that is chosen, once after each
 * change of the model. Each part grows or shrinks by its own share of the weight. The
 * name of this function is a best guess.
 */
static void Create_Fatten(CSuper *pSuper, CustomSkater *pCustomSkater)
{
    if (ModelIsNew)
    {
        Sint32 weight = GCareer.CustomSkater[SelectedCustomSkater].Weight;
        Sint32 region = pSuper->mRegion;

        if (weight < MinimumWeight) weight = MinimumWeight;
        if (weight > MaximumWeight) weight = MaximumWeight;

        Sint32 count = PSXFile_ModelCount(PSXRegion[region].ppModels);
        for (Sint32 i = 0; i < count; i++)
        {
            SModel *model = PSXRegion[region].ppModels[i];
            Sint32 part = pSuper->mAnimOrder[i];
            Sint32 vertices = model->NumVertices;
            SVECTOR *vertex = model->Vertices;
            for (Sint32 j = 0; j < vertices; j++, vertex++)
            {
                if (!(vertex->pad & (VERTEXFLAGS_GHOST | VERTEXFLAGS_ALWAYSFACING)))
                {
                    Sint32 scale = (weight * 10 - 1000) * FatTable[part] / 100 + 1000;
                    vertex->vx = vertex->vx * scale / 1000;
                    vertex->vz = vertex->vz * scale / 1000;
                }
            }
        }
        ModelIsNew = 0;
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
 * Reports whether a selected character is the created skater.
 *
 * @param selectedSkater Selected character index.
 * @return Nonzero for the created skater.
 */
Sint32 Create_UseSkater(Sint32 selectedSkater)
{
    return selectedSkater == SKATER_CUSTOM;
}

/**
 * Give each of the player's skaters a name, an ordinary body and the first of all clothes.
 */
void Create_InitSystem(void)
{
    GCustomSkater[0] = 0;
    GCustomSkater[1] = 0;

    for (Sint32 i = 0; i < CustomLookCount; i++)
    {
        for (Sint32 j = 0; j < SCustomLook::GroupCount; j++)
            CustomSkaterLook[i].Group[j] = 0;
        for (Sint32 j = 0; j < SCustomLook::PaletteCount; j++)
        {
            CustomSkaterLook[i].HSV[j].h = 0;
            CustomSkaterLook[i].HSV[j].s = SATURATION_FULL;
            CustomSkaterLook[i].HSV[j].v = SATURATION_FULL;
        }
    }

    for (Sint32 i = 0; i < CustomSkaterCount; i++)
    {
        strcpy(GCareer.CustomSkater[i].Name, "Skater X");
        strcpy(GCareer.CustomSkater[i].Hometown, "Woodland Hills");
        GCareer.CustomSkater[i].Style = STYLE_STREET;
        GCareer.CustomSkater[i].Stance = StanceRegular;
        GCareer.CustomSkater[i].Age = StartingAge;
        GCareer.CustomSkater[i].Music = MUSIC_PUNK;
        GCareer.CustomSkater[i].Weight = StartingWeight;
        GCareer.CustomSkater[i].HasPoints = 1;

        SCharacterProgress *pProgress = Career_GetCharacterProgress(SKATER_CUSTOM, i);
        Sint8 *modifiers = StatModifiers[GCareer.CustomSkater[i].Style];
        for (Sint32 j = 0; j < NUMSTATS; j++)
        {
            GCareer.CharacterProgress[SKATER_CUSTOM].Stats[j] = Stats[SKATER_CUSTOM].Ability[j] + modifiers[j];
            pProgress->Stats[j] = Stats[SKATER_CUSTOM].Ability[j] + modifiers[j];
        }
    }

    CustomSkaterLook[0].Group[BODYGROUP_HEAD] = 0;
    CustomSkaterLook[0].Group[BODYGROUP_TORSO] = 0;
    CustomSkaterLook[0].Group[BODYGROUP_LEGS] = 0;
    CustomSkaterLook[0].Group[BODYGROUP_BOARD] = 0;

    // Best guess: these loops do nothing now, because what they once set is gone from the game.
    for (Sint32 i = 0; i < 3; i++)
    {
        for (Sint32 j = 0; j < 10; j++)
        {
        }
    }

    GCreateTextureSetDatabase = new CreateTextureSetDatabase;
    for (Sint32 i = 0; i < SCustomLook::PartCount; i++)
    {
        CustomSkaterLook[0].Part[i] = GCreateTextureSetDatabase->FirstTextureSetID(i);
        if (i == HEAD_BODY_GROUP)
        {
            // One step back from the first head is the first one of the last complexion.
            CustomSkaterLook[0].Part[HEAD_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, CustomSkaterLook[0].Part[HEAD_BODY_GROUP], -1);
        }
    }

    delete GCreateTextureSetDatabase;
    GCreateTextureSetDatabase = 0;
}

/**
 * Give each of the player's skaters a random style, stance, age, weight and clothes.
 */
void Create_RandomizeSkater(void)
{
    GCustomSkater[0] = 0;
    GCustomSkater[1] = 0;

    for (Sint32 i = 0; i < CustomLookCount; i++)
    {
        for (Sint32 j = 0; j < SCustomLook::GroupCount; j++)
            CustomSkaterLook[i].Group[j] = 0;
        for (Sint32 j = 0; j < SCustomLook::PaletteCount; j++)
        {
            CustomSkaterLook[i].HSV[j].h = 0;
            CustomSkaterLook[i].HSV[j].s = SATURATION_FULL;
            CustomSkaterLook[i].HSV[j].v = SATURATION_FULL;
        }
    }

    for (Sint32 i = 0; i < CustomSkaterCount; i++)
    {
        strcpy(GCareer.CustomSkater[i].Name, "Skater X");
        strcpy(GCareer.CustomSkater[i].Hometown, "Woodland Hills");
        GCareer.CustomSkater[i].Style = Rnd(NUM_STYLES);
        GCareer.CustomSkater[i].Stance = Rnd(2);
        GCareer.CustomSkater[i].Age = Rnd(MAX_AGE - MIN_AGE) + MIN_AGE;
        GCareer.CustomSkater[i].Music = MUSIC_PUNK;
        GCareer.CustomSkater[i].Weight = 120 - Rnd(8) * WeightStep;
        GCareer.CustomSkater[i].HasPoints = 1;

        SCharacterProgress *pProgress = Career_GetCharacterProgress(SKATER_CUSTOM, i);
        Sint8 *modifiers = StatModifiers[GCareer.CustomSkater[i].Style];
        for (Sint32 j = 0; j < NUMSTATS; j++)
        {
            GCareer.CharacterProgress[SKATER_CUSTOM].Stats[j] = Stats[SKATER_CUSTOM].Ability[j] + modifiers[j];
            pProgress->Stats[j] = Stats[SKATER_CUSTOM].Ability[j] + modifiers[j];
        }
    }

    CustomSkaterLook[0].Group[BODYGROUP_HEAD] = 0;
    CustomSkaterLook[0].Group[BODYGROUP_TORSO] = 0;
    CustomSkaterLook[0].Group[BODYGROUP_LEGS] = 0;
    CustomSkaterLook[0].Group[BODYGROUP_BOARD] = 0;

    // Best guess: these loops do nothing now, because what they once set is gone from the game.
    for (Sint32 i = 0; i < 3; i++)
    {
        for (Sint32 j = 0; j < 10; j++)
        {
        }
    }

    GCreateTextureSetDatabase = new CreateTextureSetDatabase;
    for (Sint32 i = 0; i < SCustomLook::PartCount; i++)
        CustomSkaterLook[0].Part[i] = GCreateTextureSetDatabase->FirstTextureSetID(i);

    Sint32 steps = Rnd(MAX_SKIN_TONE);
    for (Sint32 i = 0; i < steps; i++)
        CustomSkaterLook[0].Part[HEAD_BODY_GROUP] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, CustomSkaterLook[0].Part[HEAD_BODY_GROUP], 1);

    for (Sint32 i = 0; i < SCustomLook::PartCount; i++)
    {
        Sint32 number = Rnd(10);
        for (Sint32 j = 0; j < number; j++)
        {
            // No part has the number 3.
            if (i != 3 && i != HEAD_BODY_GROUP) CustomSkaterLook[0].Part[i] = GCreateTextureSetDatabase->NextTextureSetID(NoBaseSet, CustomSkaterLook[0].Part[i], 1);
        }
    }

    steps = Rnd(20);
    for (Sint32 i = 0; i < steps; i++)
    {
        CustomSkaterLook[0].Part[UPPER_LOGO] = GCreateTextureSetDatabase->NextTextureSetID(CustomSkaterLook[0].Part[TORSO_BODY_GROUP], CustomSkaterLook[0].Part[UPPER_LOGO], 1);
    }

    delete GCreateTextureSetDatabase;
    GCreateTextureSetDatabase = 0;
}
