// Character-creation models, textures, palettes, and front-end editor.

// Character-creation types and declarations.
#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

#include "globals.h"
#include "CITEM.h"
#include "SMODEL.h"
#include "M3DFACE.h"

#include "PLACEMENT.h"
#include "TEXTURE.h"
#include "SANIMFRAME.h"
#include "CREATE.h"
#include "M3D.h"
#include "PAL256.h"
#include "PDOUBLEBUFFER.h"
#include "CREATE_COLOR.h"
#include "SVIEWPORT.h"
#include "SLIGHT.h"
#include "OB.h"
#include "CBODY.h"
#include "CSUPER.h"
#include "DECOMP.h"
#include "FILEIO.h"
#include "SFX.h"
#include "PACK.h"
#include "PAD.h"
#include "PSXREGION.h"
#include "PSXFILE.h"
#include "SPOOL.h"
#include "SCREENTOOLS.h"
#include "FONTTOOLS.h"
#include "M3DINIT.h"
#include "MAIN.h"
#include "PHYSICS.h"
#include "RFRONT.h"
#include "MEM.h"
#include "UTILS.h"
#include <STDIO.H>
#include <STRINGS.H>
#include "SPOOLER.h"
#include "PAL.h"
#include "STRLIB.h"
#include "M3DASM.h"
#include "DB.h"
#include "IMAGE.h"
#include "MENU.h"
#include "PROMPTSCREENELEMENT.h"
#include "SCAMERA.h"
#include "STATS.h"
#include <ABS.H>
#include "M3DMATHS.h"
#include "MENUINPUT.h"
#include "DEFAULTANIMATIONS.h"
#include "FRONTEND2.h"

struct _StitchEntry {
    Sint16 initialSourceStitch;
    Sint16 initialBuildStitch;
    Sint16 buildIndex;
};

struct _SpoolerEntry {
    Uint32 checksum;
    char filename[32];
    Sint32 spoolID;
    Sint32 texPart;
};

struct SPart {
    char *pName;
    char GroupName[16];
};

struct SGroup {
    Uint8 Num;
    char *pSearch;
};

struct SManualStitchPart {
    char *pName;
};

struct MySkaterTextureInfo : CClass {
    Uint32 mChecksum;
    RECT mUVRect;
    Uint32 mPart[120];
    Sint32 mPartCount;

    /** Initialize one texture-info record for the supplied asset checksum. */
    MySkaterTextureInfo(Uint32 checksum);
    /** Record a body part that uses this texture. */
    void AddBodyPart(Sint32 partNum);
    /** Copy the source texture's UV rectangle. */
    void SetTextureInfo(Texture *pTexture);
};

/**
 * Body-part search names in animation-order slot order.
 */
char *BodyPart[19] = {
    "_pelvis",
    "_right_thigh",
    "_right_shoe",
    "_right_shin",
    "_left_thigh",
    "_left_shoe",
    "_left_shin",
    "_stomach",
    "_chest",
    "_left_hand",
    "_left_forearm",
    "_left_bicep",
    "_right_hand",
    "_right_forearm",
    "_right_bicep",
    "_head",
    "_board",
    "_front_wheel",
    "_back_wheel",
};

/** Part count and search name for the head, torso, legs and board. */
SGroup Group[4] = {
    {0, "_head"},
    {0, "_chest"},
    {0, "_left_shin"},
    {0, "_board"},
};

/** Projection bounds used by the character-editor skater preview. */
SViewport CreateViewport = {
    512, 240, 0, 0,
    10, 30000, 3413, 0,
    0, 0,
};

/** Lighting used by the character-editor source and build skaters. */
static SLight Skater_CreateLight = {
    {{0, 4096, 0}, {0, -4096, 0}, {0, 0, 4096}},
    0,
    {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}},
    0,
    {2176, 2176, 2176},
};

/** PSH part records, filled in place by Create_LoadPSH. */
SPart Part[120] = {};

/** Model-name fragments used to identify the four manual stitch parts. */
SManualStitchPart ManualStitchPart[4] = {
    {"_pelvis"}, {"_stomach"}, {"_chest"}, {"_head"},
};

Sint32 PaletteSelected = -1;
Sint32 GFirstTime = 1;

static Sint32 Create_NextBuildIndex = 0;
static Sint32 Create_IsSourceRegion = 0;
static Sint32 Create_IsBuildRegion = 0;

static SViewport *pViewport = &CreateViewport;

/**
 * PSH parser state: the index of the next part to record, the number of parts
 * parsed, and the loaded PSH text buffer (released by Free2).
 */
static Sint32 NextPart;
static Sint32 Create_Parts;
static char *pPSH;

/**
 * Create-a-skater state: the selected parts, texture lists and palettes, the
 * source and build regions, stitch records and the texture spooler queue.
 */
class MySkater : public CClass {
public:
    _SpoolerEntry mSpoolerEntryList[9];
    Sint32 mSpoolerEntryCount;
    Sint32 mSpoolSetDone;
    Sint32 mSkinToneChanged;
    _SCreateTexList *mpTexList[9];
    _SCreateTexList *mpOldList[9];
    HSV_VALUE *mpPaletteBuffer[9];
    S_Pal *mpPal[9];
    HSV_VALUE mDesiredHSV[9];
    Sint32 mInheritBicep;
    Sint32 mInheritForearm;
    Sint32 mSourceRegion;
    Sint32 mBuildRegion;
    Sint32 mFree;
    MySkaterTextureInfo **mppTextures;
    Sint32 mNumTextures;
    Sint32 mSelectedSkinTone;
    Sint32 mRebuild;
    Sint32 mSelectedPart[4];
    _StitchEntry mStitchDatabase[120];
    Sint32 mAnimOrder[19];
    Uint32 mChecksumList[32];
    Texture *mpChecksumTexture[32];
    Sint32 mChecksumCount;
    Sint32 mModelRegionPartCount;
    char mAnimName[32];

    char *GetFrontEndName(Sint32 Number, CCreateTexSpec *pSpec);
    char *GetGroupName(Sint32 Number);
    char *Create_GetGroupName(char *p, Sint32 Number);
    MySkater(void);
    ~MySkater();
    Texture *FindTexture(Uint32 checksum);
    void SaveTextures(void);
    void UpdateTextureList(void);
    MySkaterTextureInfo *FindTextureInfo(Uint32 checksum);
    void BuildChecksumList(SModel *pModel, Uint32 *pChecksumList, Sint32 *pChecksumCount);
    void Init(char *pAnimFile);
    void UpdateStats(char *partName, Sint32 modelIndex);
    void Rebuild(CSuper *pSourceSkater, CSuper *pBuildSkater, Sint32 spoolTextures);
    Sint32 TextureIsInBodyPart(Uint32 checksum, char *part);
    Uint32 FindUniqueTextureBySize(char *inPart, Sint32 findLarger);
    Uint32 FindUniqueTexture(char *inPart, char *notInPart,
                                   char *notInPart2);
    Sint32 FindBuildIndex(char *name);
    Uint32 GetChecksumToReplace(Sint32 texPart);
    char *GetSkinToneFileName(char *filename);
    void SpoolTextures(void);
    void ReplaceTextures(void);
    void AddSpoolerEntry(Uint32 checksum, char *filename, Sint32 texPart);
    void AddSpoolerEntries(void);
    void ProcessSpoolerEntry(void);
    void Free2(void);
    void Free(void);
    _SCreateTexList *GetFirstTexture(CCreateTexSpec *pCurrSpec, Sint32 bodyGroup,
                                     Sint32 index, Sint32 lastTexture);
    void UpdateGeometry(Sint32 bodyGroup);
    void UpdateDefaultHue(Sint32 bodyGroup);
    void NextGeometry(Sint32 bodyGroup, Sint32 forwards);
    void NextTexture(Sint32 texPart, Sint32 forwards);
    void NextFace(CCreateTexSpec *pSpec, Sint32 forwards);
    void Create_Off(void);
    void Create_On(char *p1, char *p2);
    void Create_OnHead(char *p);
    void Create_OnBoard(char *p);
    void Create_OnTorso(char *p);
    void Create_OnLegs(char *p);
    Sint32 GetSourceIndex(Sint32 buildIndex);
    void GetInternalStitches(void);
    void PatchInternalStitches(void);
    Sint32 InsertStitch(SVECTOR *pNewStitchVertex, SVECTOR *pNewGhostVertex, SVECTOR *pNewStitchNormal, SVECTOR *pNewGhostNormal);
    void CreateManualStitches(CSuper *mySuper, Sint32 partIndexA, Sint32 partIndexB);
    void DecrementBuildTextures(void);
    void IncrementTextureUsage(void);
    void RememberPalette(Sint32 texPart, Uint32 checksum);
    void UpdatePalette(Sint32 texPart);
    void PatchAnimationOrder(CSuper *pBuildSkater);
};

/** Character editor screen: preview skaters, part menu, fonts, and background. */
class CharacterEditor : public ScreenElementList
{
public:
    MySkater *mpSkater;
    CSuper *mpBuildSkater;
    CSuper *mpSourceSkater;
    Sint32 mBitsRegion;
    VerticalMenu2 *mMenu;
    VMenuItem *mItem[11];
    TextMenuProperties *mProps;
    Font mFont1;
    Font mFont2;
    Font mFont3;
    Sprite2 *mBackground;

    /** Build the create-a-skater preview actors, fonts, menus, and prompts. */
    CharacterEditor();
    ~CharacterEditor();
    /** Handle accept and cancel presses in the character editor. */
    Sint32 handlePress(void);
    void update(void);
    void draw(Sint32 x, Sint32 y);
};

/** The create-a-skater state shared by the editor and the game. */
static MySkater sMySkater;

// Prototypes
Sint32 Create_GetAnimIndex(Sint32 i);
Sint32 Create_GetModelIndex(Sint32 i);
void Create_LoadPSH(char *pPSHName);
Sint32 Create_GetModelSize(SModel *pModel);
Sint32 Create_CountString(char *p, Sint32 sourceRegion);
Sint32 Create_CountStitches(SModel *pModel);
void RefreshTexture(Uint32 Checksum, char *pBuf);

// Functions

/**
 * Returns the index of the first of the 19 BodyPart names contained in
 * Part[i].pName, or -1 if none is.
 *
 * @param i Index of the part in Part.
 * @return BodyPart index found in the part's name, or -1 when none is.
 */
Sint32 Create_GetAnimIndex(Sint32 i)
{
    for (Sint32 n = 0; n < 19; n++)
    {
        if (strstr(Part[i].pName, BodyPart[n]) != 0)
            return n;
    }
    return -1;
}

/**
 * Returns the index of the first of the four ManualStitchPart names contained
 * in Part[i].pName; otherwise returns Create_NextBuildIndex and advances it.
 *
 * @param i Index of the part in Part.
 * @return Matching model slot, or the next generated build slot.
 */
Sint32 Create_GetModelIndex(Sint32 i)
{
    for (Sint32 n = 0; n < 4; n++)
    {
        if (strstr(Part[i].pName, ManualStitchPart[n].pName) != 0)
            return n;
    }
    return Create_NextBuildIndex++;
}

/**
 * Loads a PSH hierarchy text file into pPSH, lower-cases it, and records one
 * Part entry for each "sk2defpart_" occurrence: the text up to the next '_'
 * is copied into GroupName, and pName points at the part name, which is
 * terminated in place at the next whitespace. The following "parent:" entry
 * is skipped. Stores the number of parts found in Create_Parts.
 *
 * @param pPSHName Name of the PSH text file to load.
 */
void Create_LoadPSH(char *pPSHName)
{
    char *p;
    char *g;
    char *pGroupName;

    pPSH = FileIO_OpenLoad(pPSHName);
    pPSH[FileIO_Size - 1] = '\0';
    LowerCase(pPSH);
    p = pPSH;
    NextPart = 0;

    while (*p != '\0')
    {
        p = strstr(p, "sk2defpart_");
        if (p == 0)
        {
            break;
        }
        p += 11;

        g = p;
        pGroupName = Part[NextPart].GroupName;
        while (*g != '_')
        {
            *pGroupName++ = *g++;
        }

        Part[NextPart].pName = p;

        while (WhiteSpace(p) == 0)
        {
            p++;
        }

        *p = '\0';
        p = strstr(p + 1, "parent:");

        while (WhiteSpace(p) == 0)
        {
            p++;
        }

        p++;
        while (WhiteSpace(p) == 0)
        {
            if (*p == '\n')
            {
                break;
            }
            p++;
        }

        *p++ = '\0';
        NextPart++;
    }

    Create_Parts = NextPart;
}

/**
 * Returns the front-end name of the first specification whose geometry name
 * equals the selected group name for body-part group Number.
 *
 * @param Number Body-part group index.
 * @param pSpec First texture specification to inspect.
 * @return Matching front-end display name, or null when none exists.
 */
char *MySkater::GetFrontEndName(Sint32 Number, CCreateTexSpec *pSpec)
{
    while (*pSpec->GetGeometryName() != 0)
    {
        if (strcmp(pSpec->GetGeometryName(),
                   Create_GetGroupName(Group[Number].pSearch, mSelectedPart[Number])) == 0)
        {
            return pSpec->GetFrontEndName();
        }
        pSpec++;
    }
    return 0;
}

/**
 * Returns the group name of the part selected for body-part group Number.
 *
 * @param Number Body-part group index.
 * @return Selected group name for that body part.
 */
char *MySkater::GetGroupName(Sint32 Number)
{
    char *name = Group[Number].pSearch;
    Sint32 index = mSelectedPart[Number];
    return Create_GetGroupName(name, index);
}

/**
 * Scans the source region's parts for names containing p and returns the
 * GroupName of match number Number, counting from zero.
 *
 * @param p Body-part name fragment to find.
 * @param Number Zero-based occurrence of that fragment.
 * @return Group name of the matching part; there is no explicit return value
 *         when no part matches.
 */
char *MySkater::Create_GetGroupName(char *p, Sint32 Number)
{
    Sint32 n = -1;
    Sint32 i;
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    Sint32 NumParts = pRegion->NumParts;

    for (i = 0; i < NumParts; i++)
    {
        if (strstr(Part[i].pName, p) != 0)
            n++;
        if (n == Number)
            return Part[i].GroupName;
    }
}

/**
 * Calculates a model's total data size, measuring from the start of the model
 * through its vertices, normals, and faces; each face's Size field, with its
 * low two bits cleared, gives the face's length in bytes.
 *
 * @param pModel  Model to measure.
 * @return Total byte size of the model and its variable-length face data.
 */
Sint32 Create_GetModelSize(SModel *pModel)
{
    Sint32 i = 0;
    Uint16 vertexCount = pModel->NumVertices;
    Uint16 normalCount = pModel->NumNormals;
    Uint16 faceCount = pModel->NumFaces;

    SVECTOR *Normals = pModel->Vertices + vertexCount;
    Uint32 *pFaceX =
        (Uint32 *)((Uint8 *)Normals + normalCount * sizeof(SVECTOR));

    while (i < faceCount)
    {
        i++;
        pFaceX += M3dFace_Words(*pFaceX);
    }

    return (Sint32)((Uint8 *)pFaceX - (Uint8 *)pModel);
}

/**
 * Counts the first NumParts entries of Part (NumParts taken from the given
 * region) whose names contain p.
 *
 * @param p Name fragment to count.
 * @param sourceRegion Region containing the part table.
 * @return Number of matching part names.
 */
Sint32 Create_CountString(char *p, Sint32 sourceRegion)
{
    Sint32 n = 0;
    SPSXRegion *pRegion = &PSXRegion[sourceRegion];
    Sint32 NumParts = pRegion->NumParts;

    for (Sint32 i = 0; i < NumParts; i++)
    {
        if (strstr(Part[i].pName, p) != 0)
        {
            n++;
        }
    }

    return n;
}

/**
 * Counts a model's stitch vertices: those with bit 0 of pad set, which mark
 * the vertices where body parts are seamed together (for example torso to
 * legs, or head to torso).
 *
 * @param pModel  Model whose vertices are counted.
 * @return Number of vertices with bit 0 of pad set.
 */
Sint32 Create_CountStitches(SModel *pModel)
{
    Sint32 i = 0;
    SVECTOR *pVertex = pModel->Vertices;
    Sint32 count = 0;

    for (; i < pModel->NumVertices; i++, pVertex++)
    {
        if (pVertex->pad & 1)
        {
            count++;
        }
    }

    return count;
}

/**
 * Clears the body-part count and stores the texture checksum.
 *
 * @param checksum  Checksum of the texture.
 */
MySkaterTextureInfo::MySkaterTextureInfo(Uint32 checksum)
{
    mPartCount = 0;
    mChecksum = checksum;
}

/**
 * Records a body part that uses this texture.
 *
 * @param partNum  Index of a body part that uses this texture.
 */
void MySkaterTextureInfo::AddBodyPart(Sint32 partNum)
{
    mPart[mPartCount] = partNum;
    mPartCount++;
}

/**
 * Records the texture's UV rectangle: x is u0 / 2 and y is v0; the width and
 * height span u0..u3 and v0..v3 inclusive.
 *
 * @param pTexture  Texture whose UV bounds are recorded.
 */
void MySkaterTextureInfo::SetTextureInfo(Texture *pTexture)
{
    mUVRect.x = pTexture->u0 >> 1;
    mUVRect.y = pTexture->v0;
    mUVRect.w = pTexture->u3 - pTexture->u0 + 1;
    mUVRect.h = pTexture->v3 - pTexture->v0 + 1;
}

/**
 * Initializes the editor skater with no parts selected, no regions, and a
 * pending rebuild; every texture slot starts with hue 0, saturation 256, and
 * value 128.
 */
MySkater::MySkater(void)
{
    // No body-part geometry is selected until Init populates these slots.
    for (Sint32 i = 0; i < 4; i++)
    {
        mSelectedPart[i] = 0;
    }

    // Set scalar fields
    mSourceRegion = -1;
    mBuildRegion = -1;
    mSelectedSkinTone = 0;
    mChecksumCount = 0;
    mppTextures = 0;
    mNumTextures = 0;
    mRebuild = 1;
    mFree = 1;

    // Clear the nine texture slots and set each desired HSV to 0, 256, 128.
    for (Sint32 i = 0; i < 9; i++)
    {
        mpTexList[i] = 0;
        mpPal[i] = 0;
        mpPaletteBuffer[i] = 0;
        mDesiredHSV[i].h = 0;
        mDesiredHSV[i].s = 256;
        mDesiredHSV[i].v = 128;
    }
}

/**
 * Destroys the create-a-skater state; nothing is released here.
 */
MySkater::~MySkater()
{
}

/**
 * Finds a source-region texture by checksum.
 *
 * @param checksum  Checksum of the texture.
 * @return Matching texture, or null when the checksum is absent.
 */
Texture *MySkater::FindTexture(Uint32 checksum)
{
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    SModel **ppModels = pRegion->ppModels;
    Uint32 *pPSX = pRegion->pPSX;
    Uint32 NumModels = PSXFile_ModelCount(ppModels);
    Uint32 *ChecksumTable = Spool_SkipPackets(pPSX);
    ChecksumTable += NumModels + 1;
    Uint32 NumChecksums = ChecksumTable[-1];
    Sint32 i = 0;
    if (NumChecksums != 0)
    {
        Texture **cursor = (Texture **)ChecksumTable;
        do
        {
            Texture *tex = *cursor;
            if (tex->Checksum == checksum)
            {
                return tex;
            }
            i++;
            cursor++;
        } while (i < NumChecksums);
    }
    return 0;
}

/**
 * Walks the source region's packed texture table and caches a lightweight
 * description for each texture used by the character editor.
 */
void MySkater::SaveTextures(void)
{
    Uint32 *pPSX = PSXRegion[mSourceRegion].pPSX;
    Uint32 *pStuff = Spool_SkipPackets(pPSX);
    Sint32 NumModels = PSXFile_ModelCount(PSXRegion[mSourceRegion].ppModels);
    pStuff += NumModels;

    Sint32 Temp = *pStuff++;
    Texture **TextureLookup = (Texture **)pStuff;
    pStuff += Temp;
    Temp = *pStuff++;
    pStuff += Temp * 9;
    Temp = *pStuff++;
    pStuff += Temp * 129;

    Uint32 *pTextureInfo = pStuff;
    Uint32 NumTextures = *pTextureInfo++;
    mppTextures =
        (MySkaterTextureInfo **)Mem_New(
        NumTextures * sizeof(MySkaterTextureInfo *), 0, 1);
    mNumTextures = NumTextures;

    Sint32 i = 0;
    while (i < NumTextures)
    {
        Uint32 *pTexture = (Uint32 *)(
            (Uint8 *)pPSX + *pTextureInfo++);
        Uint32 TextureIndex = pTexture[3];
        Sint32 textureSlotOffset = i * sizeof(*mppTextures);
        // Slot i of the texture-info pointer array.
        MySkaterTextureInfo **storePtr =
            (MySkaterTextureInfo **)(textureSlotOffset +
                                      (Sint32)mppTextures);
        MySkaterTextureInfo *result = new MySkaterTextureInfo(
            TextureLookup[TextureIndex]->Checksum);
        i++;
        *storePtr = result;
    }
}

/**
 * For each source-region part, adds the part index to the texture info of
 * every texture its model uses and records that texture's UV rectangle.
 */
void MySkater::UpdateTextureList(void)
{
    Uint32 checksums[32];
    Sint32 checksumCount;
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    Uint16 numParts = pRegion->NumParts;
    SModel **ppModels = pRegion->ppModels;
    for (Sint32 i = 0; i < pRegion->NumParts; i++)
    {
        SModel *pModel = *ppModels;
        ppModels++;
        checksumCount = 0;
        BuildChecksumList(pModel, checksums, &checksumCount);
        Sint32 j = 0;
        if (checksumCount > 0)
        {
            Uint32 *pCheck = checksums;
            do
            {
                MySkaterTextureInfo *pInfo = FindTextureInfo(*pCheck);
                j++;
                pInfo->AddBodyPart(i);
                Texture *tex = FindTexture(*pCheck);
                pInfo->SetTextureInfo(tex);
                pCheck++;
            } while (j < checksumCount);
        }
    }
}

/**
 * Finds the texture-info record for a texture checksum.
 *
 * @param checksum  Checksum of the texture.
 * @return Matching texture metadata, or null when absent.
 */
MySkaterTextureInfo *MySkater::FindTextureInfo(Uint32 checksum)
{
    for (Sint32 i = 0; i < mNumTextures; i++)
    {
        MySkaterTextureInfo *entry;

        entry = mppTextures[i];
        if (entry->mChecksum == checksum)
        {
            return entry;
        }
    }
    return 0;
}

/**
 * For each face in the model, finds the first source-region texture it uses
 * and appends that texture's checksum to the list if not already present.
 * A match requires the same texture page and either the same texture
 * window or a first UV coordinate inside the texture's bounds, depending
 * on whether the face has a window.
 *
 * @param pModel Model whose faces reference the textures.
 * @param pChecksumList Destination list of unique texture checksums.
 * @param pChecksumCount Current destination count, updated for new entries.
 */
void MySkater::BuildChecksumList(SModel *pModel, Uint32 *pChecksumList,
                                 Sint32 *pChecksumCount)
{
    Uint32 NumModels;
    Uint32 *ChecksumTable;
    Uint32 NumChecksums;
    SVECTOR *Normals;
    Uint32 *pFace;
    Sint32 i;

    Uint32 *pPSX = PSXRegion[mSourceRegion].pPSX;
    NumModels = PSXFile_ModelCount(PSXRegion[mSourceRegion].ppModels);
    ChecksumTable = Spool_SkipPackets(pPSX);
    i = 0;
    Normals = pModel->Vertices + pModel->NumVertices;
    pFace = M3dFace_First(Normals, pModel->NumNormals);
    Uint32 NumFaces = pModel->NumFaces;
    ChecksumTable += NumModels + 1;
    NumChecksums = ChecksumTable[-1];
    STexture *const *textures = (STexture *const *)ChecksumTable;

    while (i < (Sint32)NumFaces)
    {
        Uint8 v0;
        Uint8 u0;
        Uint32 face;
        Uint16 tpage;
        Sint32 match;

        face = *pFace;
        const M3dTexturedFace &packet = M3dFace_TexturedPacket(pFace);
        tpage = packet.texture.Abs.tpage;
        v0 = packet.texture.Abs.v0;
        u0 = packet.texture.Abs.u0;

        {
            Sint32 i = 0;
            while (i < NumChecksums)
            {
                if ((*pFace & M3dFace_TextureWindow) != 0)
                {
                    match = 0;
                    if (tpage == textures[i]->tpage)
                    {
                        match = (textures[i]->TexWin ==
                                 pFace[M3dFace_TextureWindowWord]);
                    }
                }
                else
                {
                    Texture *pTexture = textures[i];
                    Uint16 minU = pTexture->u0;
                    Uint16 maxU = pTexture->u3;
                    Uint16 minV = pTexture->v0;
                    Uint16 textureTPage = pTexture->tpage;
                    Uint16 maxV = pTexture->v3;

                    match = 0;
                    if (tpage == textureTPage &&
                        minU <= u0 && u0 <= maxU &&
                        minV <= v0 && v0 <= maxV)
                    {
                        match = 1;
                    }
                }

                if (match != 0)
                {
                    Sint32 foundInChecksums = 0;
                    for (Sint32 j = 0; j < *pChecksumCount; j++)
                    {
                        if (pChecksumList[j] ==
                            textures[i]->Checksum)
                        {
                            foundInChecksums = 1;
                        }
                    }

                    if (foundInChecksums == 0)
                    {
                        pChecksumList[*pChecksumCount] =
                            textures[i]->Checksum;
                        (*pChecksumCount)++;
                        NumFaces = pModel->NumFaces;
                        face = *pFace;
                    }
                    break;
                }

                i++;
            }
        }
        i++;
        pFace += M3dFace_Words(face);
    }
}

/**
 * Spools the build region from pAnimFile and the sk2def source region,
 * builds the texture list, loads sk2def.psh, and gives the build region a
 * 19-entry model table with every entry null.
 *
 * @param pAnimFile  PSX file spooled as the build region.
 */
void MySkater::Init(char *pAnimFile)
{
    SModel **modelPointers = (SModel **)Mem_New(
        sizeof(Uint32) + 19 * sizeof(SModel *), 1, 1);
    Create_IsBuildRegion = 1;
    mBuildRegion = Spool_PSX(pAnimFile, 0, 0, 1);
    Spool_Sync();
    Create_IsBuildRegion = 0;
    Create_IsSourceRegion = 1;
    mSourceRegion = Spool_PSX("sk2def", 0, 0, 0);
    Spool_Sync();
    SPSXRegion *sourceRegion = &PSXRegion[mSourceRegion];
    Uint16 numParts = sourceRegion->NumParts;
    Create_IsSourceRegion = 0;
    mModelRegionPartCount = numParts;
    UpdateTextureList();
    Create_LoadPSH("sk2def.psh");
    PSXRegion[mBuildRegion].ppModels = modelPointers;
    PSXRegion[mBuildRegion].ppModels++;
    ((Uint32 *)PSXRegion[mBuildRegion].ppModels)[-1] = 19;
    SModel **ppBuildModels = PSXRegion[mBuildRegion].ppModels;
    for (Sint32 i = 0; i < 19; i++, ppBuildModels++)
    {
        *ppBuildModels = 0;
    }
    mRebuild = 1;
    mFree = 0;
}

/**
 * Records a model index in the created skater's stats (Stats[13]) when the
 * part is the board, one of its wheels or the head.
 *
 * @param partName Model part name used to identify the stat slot.
 * @param modelIndex Model index stored in the matched slot.
 */
void MySkater::UpdateStats(char *partName, Sint32 modelIndex)
{
    if (strstr(partName, "_board") != 0)
        Stats[13].Board = modelIndex;
    if (strstr(partName, "_front_wheel") != 0)
        Stats[13].Wheel1 = modelIndex;
    if (strstr(partName, "_back_wheel") != 0)
        Stats[13].Wheel2 = modelIndex;
    if (strstr(partName, "_head") != 0)
        Stats[13].Head = modelIndex;
}

/**
 * Rebuilds the skater model: turns off all parts, enables selected head/torso/legs/board,
 * assigns model indices, copies meshes, patches stitches, creates manual stitches,
 * then either spools or replaces textures.
 *
 * @param pSourceSkater Skater whose pose is used to create manual stitches.
 * @param pBuildSkater Build skater (not used).
 * @param spoolTextures Select texture spooling instead of in-place replacement.
 */
void MySkater::Rebuild(CSuper *pSourceSkater, CSuper *pBuildSkater,
                       Sint32 spoolTextures)
{
    SModel **ppSourceModels;
    SModel **ppBuildModels;

    if (mRebuild != 0)
    {
        Create_Off();

        // Head
        {
            char *name = Create_GetGroupName(
                Group[0].pSearch, mSelectedPart[0]);
            Create_OnHead(name);
        }
        // Torso
        {
            char *name = Create_GetGroupName(
                Group[1].pSearch, mSelectedPart[1]);
            Create_OnTorso(name);
        }
        // Legs
        {
            char *name = Create_GetGroupName(
                Group[2].pSearch, mSelectedPart[2]);
            Create_OnLegs(name);
        }
        // Board
        {
            char *name = Create_GetGroupName(
                Group[3].pSearch, mSelectedPart[3]);
            Create_OnBoard(name);
        }

        // Reserve the four manually stitched model-name slots.
        Create_NextBuildIndex = 4;
        ppSourceModels = PSXRegion[mSourceRegion].ppModels;
        ppBuildModels = PSXRegion[mBuildRegion].ppModels;
        PSXRegion[mBuildRegion].NumParts = 0;
        // Get internal stitches
        GetInternalStitches();

        // Iterate source region entries
        if (PSXRegion[mSourceRegion].NumParts != 0)
        {
            Sint32 i = 0;
            SPart *animGroup = Part;
            do
            {
                SModel *pModel = *ppSourceModels++;
                if (!(pModel->Flags & SModel_Hidden))
                {
                    Sint32 animIndex = Create_GetAnimIndex(i);
                    Sint32 modelIndex = Create_GetModelIndex(i);
                    // Store anim/model indices
                    mAnimOrder[modelIndex] = animIndex;
                    mStitchDatabase[i].buildIndex = modelIndex;
                    // UpdateStats
                    UpdateStats(animGroup->pName, modelIndex);

                    if (modelIndex != -1)
                    {
                        // Free old model if any
                        if (ppBuildModels[modelIndex] != 0)
                        {
                            Mem_Delete(ppBuildModels[modelIndex]);
                        }
                        // Get model size and allocate copy
                        Sint32 modelSize = Create_GetModelSize(pModel);
                        ppBuildModels[modelIndex] =
                            (SModel *)Mem_New(modelSize, 0, 1);
                        Mem_Copy(ppBuildModels[modelIndex], pModel,
                                        modelSize);

                        // Increment build region entry count
                        PSXRegion[mBuildRegion].NumParts++;
                    }
                }
                animGroup++;
                i++;
            } while (i < PSXRegion[mSourceRegion].NumParts);
        }

        PatchInternalStitches();
        CreateManualStitches(pSourceSkater, 0, 1);
        CreateManualStitches(pSourceSkater, 2, 3);

        if (spoolTextures != 0)
        {
            SpoolTextures();
        }
        else
        {
            ReplaceTextures();
        }
    }
    mRebuild = 0;
}

/**
 * Checks whether a texture is used by a source part whose name contains
 * `part`.
 *
 * @param checksum  Checksum of the texture.
 * @param part  Name fragment matched against the names of the parts using it.
 * @return 1 when the texture belongs to the requested body part; otherwise 0.
 */
Sint32 MySkater::TextureIsInBodyPart(Uint32 checksum, char *part)
{
    for (Sint32 i = 0; i < mNumTextures; i++)
    {
        if (mppTextures[i]->mChecksum == checksum)
        {
            for (Sint32 j = 0; j < mppTextures[i]->mPartCount; j++)
            {
                Sint32 bodyPart = mppTextures[i]->mPart[j];
                if (strstr(Part[bodyPart].pName, part) != 0)
                {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/**
 * Finds a unique texture matching part name. If multiple match, returns largest
 * (findLarger != 0) or smallest (findLarger == 0) by pixel area.
 *
 * @param inPart  Build-part name whose source animation group is searched.
 * @param findLarger  Select the largest match when multiple textures qualify.
 * @return The sole matching checksum, or the largest/smallest matching checksum.
 */
Uint32 MySkater::FindUniqueTextureBySize(char *inPart, Sint32 findLarger)
{
    Sint32 numFound = 0;
    Uint32 checksum = 0;
    Sint32 sourceIndex = GetSourceIndex(FindBuildIndex(inPart));
    Sint32 largestChecksum = 0;
    Sint32 smallestChecksum = 0;
    Uint32 largestSize = 0;
    Uint32 smallestSize = (Uint32)-1;

    for (Sint32 j = 0; j < mNumTextures; j++)
    {
        if (TextureIsInBodyPart(
                mppTextures[j]->mChecksum,
                Part[sourceIndex].pName) != 0)
        {
            checksum = mppTextures[j]->mChecksum;
            MySkaterTextureInfo *myTexInfo = FindTextureInfo(checksum);
            Sint32 size = myTexInfo->mUVRect.w * myTexInfo->mUVRect.h;
            if (largestSize < size)
            {
                largestChecksum = checksum;
                largestSize = size;
            }
            if (size < smallestSize)
            {
                smallestChecksum = checksum;
                smallestSize = size;
            }
            numFound++;
        }
    }

    if (numFound == 1)
        return checksum;
    if (findLarger != 0)
        return largestChecksum;
    return smallestChecksum;
}

/**
 * Finds the texture used by inPart, narrowing the candidates pass by
 * pass until exactly one remains: inPart alone; inPart but not
 * notInPart; and, when notInPart2 is given, also excluding
 * notInPart2, then excluding notInPart2 but not notInPart. Prints a
 * diagnostic when no pass is unique.
 *
 * @param inPart  Body part whose textures are candidates.
 * @param notInPart  Body part excluded on the second and third passes.
 * @param notInPart2  Optional second exclusion used by the fallback passes.
 * @return The checksum when a pass finds exactly one candidate, or the last
 *         candidate considered if no pass is unique.
 */
Uint32 MySkater::FindUniqueTexture(char *inPart, char *notInPart,
                                         char *notInPart2)
{
    Sint32 numFound = 0;
    Uint32 checksum = 0;
    Sint32 sourceIndex = GetSourceIndex(FindBuildIndex(inPart));
    Sint32 sourceIndex2 = GetSourceIndex(FindBuildIndex(notInPart));

    {
        for (Sint32 j = 0; j < mNumTextures; j++)
        {
            if (TextureIsInBodyPart(mppTextures[j]->mChecksum,
                                    Part[sourceIndex].pName) != 0)
            {
                numFound++;
                checksum = mppTextures[j]->mChecksum;
            }
        }
    }

    if (numFound == 1)
    {
        return checksum;
    }

    Sint32 oldNumFound = numFound;
    {
        numFound = 0;
        for (Sint32 j = 0; j < mNumTextures; j++)
        {
            if (TextureIsInBodyPart(mppTextures[j]->mChecksum,
                                    Part[sourceIndex].pName) != 0)
            {
                if (TextureIsInBodyPart(mppTextures[j]->mChecksum,
                                        Part[sourceIndex2].pName) == 0)
                {
                    numFound++;
                    checksum = mppTextures[j]->mChecksum;
                }
            }
        }
    }

    if (numFound == 1)
    {
        return checksum;
    }

    if (notInPart2 != 0)
    {
        Sint32 sourceIndex3 = GetSourceIndex(FindBuildIndex(notInPart2));
        {
            numFound = 0;
            for (Sint32 j = 0; j < mNumTextures; j++)
            {
                if (TextureIsInBodyPart(mppTextures[j]->mChecksum,
                                        Part[sourceIndex].pName) != 0)
                {
                    if (TextureIsInBodyPart(mppTextures[j]->mChecksum,
                                            Part[sourceIndex2].pName) == 0)
                    {
                        if (TextureIsInBodyPart(
                                mppTextures[j]->mChecksum,
                                Part[sourceIndex3].pName) == 0)
                        {
                            numFound++;
                            checksum = mppTextures[j]->mChecksum;
                        }
                    }
                }
            }
        }
    }

    if (numFound == 1)
    {
        return checksum;
    }

    if (notInPart2 != 0)
    {
        Sint32 sourceIndex3 = GetSourceIndex(FindBuildIndex(notInPart2));
        {
            numFound = 0;
            for (Sint32 j = 0; j < mNumTextures; j++)
            {
                if (TextureIsInBodyPart(mppTextures[j]->mChecksum,
                                        Part[sourceIndex].pName) != 0)
                {
                    if (TextureIsInBodyPart(
                            mppTextures[j]->mChecksum,
                            Part[sourceIndex3].pName) == 0)
                    {
                        numFound++;
                        checksum = mppTextures[j]->mChecksum;
                    }
                }
            }
        }
    }

    if (numFound == 1)
    {
        return checksum;
    }

    printf("numFound = %d oldNumFound = %d %s %s\n", numFound, oldNumFound, inPart, notInPart);
    return checksum;
}

/**
 * Find the body part whose name contains `name` (the last match among the
 * 19 BodyPart names wins) and return where that part sits in the skater's
 * build order, mAnimOrder.
 *
 * @param name Animation name fragment to find.
 * @return Build-order slot for the matching animation, or -1.
 */
Sint32 MySkater::FindBuildIndex(char *name)
{
    Sint32 animIndex = -1;
    Sint32 i = 0;
    char **pName = BodyPart;
    do
    {
        if (strstr(*pName, name) != 0)
        {
            animIndex = i;
        }
        i++;
        pName++;
    } while (i < 19);

    Sint32 n = 0;
    Sint32 *buildArr = mAnimOrder;
    do
    {
        if (*buildArr == animIndex)
        {
            return n;
        }
        n++;
        buildArr++;
    } while (n < 19);
    return -1;
}

/**
 * Select the source texture checksum replaced by one editor texture slot.
 *
 * @param texPart Texture-part slot from zero through eight.
 * @return Checksum of the source texture selected for replacement.
 */
Uint32 MySkater::GetChecksumToReplace(Sint32 texPart)
{
    if ((Uint32)texPart < 9)
    {
        switch (texPart)
        {
        case 0:
            return FindUniqueTextureBySize("_head", 1);
        case 1:
            return FindUniqueTextureBySize("_head", 0);
        case 2:
            return FindUniqueTexture("_chest", "_bicep", 0);
        case 3:
        {
            char *bodyPart = "_bicep";
            char *excludedPart = "_chest";
            _SCreateTexList *texEntry = mpTexList[4];
            char *optionalPart;
            if (texEntry != 0)
            {
                optionalPart = "_forearm";
            }
            else
            {
                optionalPart = 0;
            }
            return FindUniqueTexture(bodyPart, excludedPart, optionalPart);
        }
        case 4:
            return FindUniqueTexture("_forearm", "_hand", 0);
        case 5:
            return FindUniqueTexture("_hand", "_forearm", 0);
        case 6:
            return FindUniqueTexture("_thigh", "_pelvis", 0);
        case 7:
            return FindUniqueTexture("_shin", "_thigh", 0);
        case 8:
            return FindUniqueTexture("_shoe", "_shin", 0);
        }
    }
}

/**
 * Puts the selected skin tone's digit ('1' plus the tone) at filename[7],
 * restoring the previous character if no such file exists.
 *
 * @param filename  Texture file name, changed in place.
 * @return Filename with the requested skin-tone digit when that file exists.
 */
char *MySkater::GetSkinToneFileName(char *filename)
{
    Uint8 origChar = filename[7];
    Uint8 skinTone = mSelectedSkinTone;
    filename[7] = skinTone + '1';
    if (FileIO_Exists(filename) == 0)
    {
        filename[7] = origChar;
    }
    return filename;
}

/**
 * Queues a spooler entry for each selected texture slot except slot 8; slot
 * 2's bitmap is also queued as slot 8 to replace the pelvis texture. Frees
 * all nine palette buffers, then submits the entries.
 */
void MySkater::SpoolTextures(void)
{
    char FileNameWithExt[32];
    char oldSubDir[16];
    mSpoolerEntryCount = 0;
    strcpy(oldSubDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");
    for (Sint32 i = 0; i < 9; i++)
    {
        if (mpTexList[i] != 0 && i != 8)
        {
            sprintf(FileNameWithExt, "%s.bmp", mpTexList[i]->TextureName);
            Uint32 checksum = GetChecksumToReplace(i);
            char *skinName = GetSkinToneFileName(FileNameWithExt);
            AddSpoolerEntry(checksum, skinName, i);
            if (i == 2)
            {
                // Slot 2's bitmap also replaces the pelvis texture, as slot 8.
                Sint32 checksum2 = FindUniqueTexture("_pelvis", "_thigh", 0);
                sprintf(FileNameWithExt, "%s.bmp", mpTexList[2]->TextureName);
                char *skinName2 = GetSkinToneFileName(FileNameWithExt);
                AddSpoolerEntry(checksum2, skinName2, 8);
            }
        }
        if (mpPaletteBuffer[i] != 0)
        {
            Mem_Delete(mpPaletteBuffer[i]);
        }
        mpPaletteBuffer[i] = 0;
    }

    AddSpoolerEntries();
    FileIO_SetSubDir(oldSubDir);
}

/**
 * Replaces each slot's texture from its bitmap when the selection or
 * skin tone changed. Slot 2's bitmap also replaces the pelvis texture.
 */
void MySkater::ReplaceTextures(void)
{
    char FileNameWithExt[32];
    char oldSubDir[16];
    strcpy(oldSubDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");
    for (Sint32 i = 0; i < 9; i++)
    {
        // Slot 8 is loaded with slot 2. An unchanged texture is reloaded only
        // when the skin tone changed.
        if (mpTexList[i] != 0 && i != 8 &&
            (mpOldList[i] != mpTexList[i] || mSkinToneChanged != 0))
        {
            sprintf(FileNameWithExt, "%s.bmp", mpTexList[i]->TextureName);
            Uint32 checksum = GetChecksumToReplace(i);
            char *skinName = GetSkinToneFileName(FileNameWithExt);
            ReplaceTexture(checksum, skinName);
            mpOldList[i] = mpTexList[i];

            if (i == 2)
            {
                // Slot 2's bitmap also replaces the pelvis texture (slot 8).
                Sint32 checksum2 = FindUniqueTexture("_pelvis", "_thigh", 0);
                sprintf(FileNameWithExt, "%s.bmp", mpTexList[2]->TextureName);
                char *skinName2 = GetSkinToneFileName(FileNameWithExt);
                ReplaceTexture(checksum2, skinName2);
                if (mpTexList[2]->TextureName[7] == '0')
                {
                    RememberPalette(8, checksum2);
                }
                else
                {
                    if (mpPaletteBuffer[8] != 0)
                    {
                        Mem_Delete(mpPaletteBuffer[8]);
                    }
                    mpPaletteBuffer[8] = 0;
                }
            }

            // A texture whose name has '0' at index 7 keeps a palette to
            // recolor; any other frees the slot's palette buffer.
            if (mpTexList[i]->TextureName[7] == '0')
            {
                RememberPalette(i, -1);
            }
            else
            {
                if (mpPaletteBuffer[i] != 0)
                {
                    Mem_Delete(mpPaletteBuffer[i]);
                }
                mpPaletteBuffer[i] = 0;
            }
        }
    }

    FileIO_SetSubDir(oldSubDir);
}

/**
 * Downloads bitmap file data over the texture with the given checksum, if
 * that texture is loaded.
 *
 * @param Checksum  Checksum of the texture to overwrite.
 * @param pBuf  Bitmap file data downloaded into the texture.
 */
void RefreshTexture(Uint32 Checksum, char *pBuf)
{
    Texture *pTexture = Spool_FindTextureEntry(Checksum);
    if (pTexture != 0)
    {
        Sint32 X = pTexture->x;
        Sint32 Y = pTexture->y;
        Sint32 ClutX = Pal256X;
        S_Pal *palette = pTexture->pPalette;
        Sint32 ClutY = Pal256Y + palette->slot;
        DownloadBMP(pBuf, X, Y, ClutX, ClutY);
    }
}

/**
 * Append a texture file to the skater's spooler list.  The entries are
 * submitted by AddSpoolerEntries; when each file has loaded,
 * ProcessSpoolerEntry downloads it over the texture with the given checksum.
 *
 * @param checksum  Checksum of the texture the file replaces.
 * @param filename  Name of the bitmap file to load.
 * @param texPart Texture-part slot refreshed when the file arrives.
 */
void MySkater::AddSpoolerEntry(Uint32 checksum, char *filename, Sint32 texPart)
{
    mSpoolerEntryList[mSpoolerEntryCount].checksum = checksum;
    strcpy(mSpoolerEntryList[mSpoolerEntryCount].filename, filename);
    mSpoolerEntryList[mSpoolerEntryCount].texPart = texPart;
    mSpoolerEntryCount++;
}

/**
 * Queues every spooler entry's file with the spooler.
 */
void MySkater::AddSpoolerEntries(void)
{
    mSpoolSetDone = 0;
    for (Sint32 i = 0; i < mSpoolerEntryCount; i++)
    {
        mSpoolerEntryList[i].spoolID =
            Spooler::SpoolMgr->AddFile(mSpoolerEntryList[i].filename, 0);
    }
}

/**
 * Downloads each spooler entry whose file has loaded over its texture, frees
 * the file data and remembers the texture's palette where the slot needs it,
 * then records whether the whole set has finished loading.
 */
void MySkater::ProcessSpoolerEntry(void)
{
    if (mSpoolSetDone != 0)
        return;
    for (Sint32 i = 0; i < mSpoolerEntryCount; i++)
    {
        _SpoolerEntry *pEntry = &mSpoolerEntryList[i];
        if (Spooler::SpoolMgr->IsFileLoaded(pEntry->spoolID))
        {
            char *theData =
                (char *)Spooler::SpoolMgr->GetFile(pEntry->spoolID);
            RefreshTexture(pEntry->checksum, theData);
            Mem_Delete(theData);
            if (pEntry->texPart == 8)
            {
                RememberPalette(2, pEntry->checksum);
            }
            else if (mpTexList[pEntry->texPart]->TextureName[7] == '0')
            {
                RememberPalette(pEntry->texPart, -1);
            }
        }
    }
    mSpoolSetDone = Spooler::SpoolMgr->IsSetDone();
}

/**
 * Frees the PSH buffer, texture info entries, and palette buffers.
 */
void MySkater::Free2(void)
{
    Mem_Delete(pPSH);
    Sint32 count = mNumTextures;
    pPSH = 0;
    for (Sint32 i = 0; i < mNumTextures; i++)
    {
        MySkaterTextureInfo *entry = mppTextures[i];
        delete entry;
        mppTextures[i] = 0;
    }
    void *arr2 = mppTextures;
    Sint32 i = 0;
    mNumTextures = 0;
    Mem_Delete(arr2);
    HSV_VALUE **modelPtr = mpPaletteBuffer;
    mppTextures = 0;
    do
    {
        HSV_VALUE *model = *modelPtr;
        if (model != 0)
        {
            Mem_Delete(model);
            *modelPtr = 0;
        }
        i++;
        modelPtr++;
    } while (i < 9);
}

/**
 * Frees the source region and the build region's models, textures and data,
 * then the PSH buffer, texture info entries and palette buffers.
 */
void MySkater::Free(void)
{
    ClearRegion(mSourceRegion, 1, 0);
    PSXRegion[mSourceRegion].Filename[0] = 0;
    SModel **entries = PSXRegion[mBuildRegion].ppModels;
    Sint32 i = 0;
    SModel **ppModels = entries - 1;
    SModel **ppBuildModels = entries;
    do
    {
        Mem_Delete(*ppBuildModels);
        i++;
        *ppBuildModels = 0;
        ppBuildModels++;
    } while (i < 19);
    Mem_Delete(ppModels);
    Sint32 buildSlot2;
    {
        Sint32 buildSlot = mBuildRegion;
        if (PSXRegion[buildSlot].Usable != 2)
            DecrementTextureUsage(buildSlot);
    }
    buildSlot2 = mBuildRegion;
    Mem_Delete(PSXRegion[buildSlot2].pPSX);
    PSXRegion[mBuildRegion].Filename[0] = 0;
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    mFree = 1;
    Free2();
}

/**
 * Finds the texture list for one slot of the specification whose geometry
 * matches the body group's selected part; with lastTexture set, returns the
 * list's last entry instead of its first.  Prints a diagnostic when no
 * specification matches.
 *
 * @param pCurrSpec First texture specification to inspect.
 * @param bodyGroup Body-part group matched against the specification.
 * @param index Texture-list slot within the specification.
 * @param lastTexture Nonzero to return the final entry in the list.
 * @return First or final matching texture entry.
 */
_SCreateTexList *MySkater::GetFirstTexture(
    CCreateTexSpec *pCurrSpec, Sint32 bodyGroup, Sint32 index, Sint32 lastTexture)
{
    _SCreateTexList *pTexList =
        pCurrSpec->GetTextureList(index);
    while (*pCurrSpec->GetGeometryName() != 0)
    {
        char *geoName = pCurrSpec->GetGeometryName();
        char *groupName = GetGroupName(bodyGroup);
        if (strcmp(geoName, groupName) == 0)
        {
            pTexList = pCurrSpec->GetTextureList(index);
            if (pTexList == 0)
                return 0;
            if (lastTexture != 0)
            {
                // Walk to the last entry before the list's terminator.
                for (_SCreateTexList *pNextList = pTexList + 1; pNextList->TextureName != 0; pNextList++)
                    pTexList = pNextList;
            }
            return pTexList;
        }
        pCurrSpec++;
    }
    printf("No geometry defined for %s\n", GetGroupName(bodyGroup));
    return pTexList;
}

/**
 * Selects the first texture list for each slot of a body group.
 *
 * @param bodyGroup Body-part group whose texture lists are initialized.
 */
void MySkater::UpdateGeometry(Sint32 bodyGroup)
{
    if (bodyGroup == 0)
    {
        mpTexList[0] = GetFirstTexture(HeadSpec, 0, 0, 0);
        mpTexList[1] = GetFirstTexture(HeadSpec, 0, 1, 0);
    }
    else if (bodyGroup == 1)
    {
        mpTexList[2] = GetFirstTexture(UpperBodySpec, 1, 0, 0);
        mpTexList[3] = GetFirstTexture(UpperBodySpec, 1, 1, 0);
        mpTexList[4] = GetFirstTexture(UpperBodySpec, 1, 2, 0);
        mpTexList[5] = GetFirstTexture(UpperBodySpec, 1, 3, 0);
    }
    else if (bodyGroup == 2)
    {
        mpTexList[6] = GetFirstTexture(LowerBodySpec, 2, 0, 0);
        mpTexList[7] = GetFirstTexture(LowerBodySpec, 2, 1, 0);
        mpTexList[8] = GetFirstTexture(LowerBodySpec, 2, 2, 0);
    }
}

/**
 * Sets the desired hue of a body group's texture slots to the default hue of
 * the specification matching its selected part.
 *
 * @param bodyGroup Body-part group whose default hues are refreshed.
 */
void MySkater::UpdateDefaultHue(Sint32 bodyGroup)
{
    CCreateTexSpec *pCurrSpec;
    switch (bodyGroup)
    {
    case 0:
        pCurrSpec = HeadSpec;
        while (*pCurrSpec->GetGeometryName() != 0)
        {
            char *geoName = pCurrSpec->GetGeometryName();
            char *groupName = GetGroupName(bodyGroup);
            if (strcmp(geoName, groupName) == 0)
            {
                mDesiredHSV[0].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[1].h = pCurrSpec->GetDefaultHue();
            }
            pCurrSpec++;
        }
        break;
    case 1:
        pCurrSpec = UpperBodySpec;
        while (*pCurrSpec->GetGeometryName() != 0)
        {
            char *geoName = pCurrSpec->GetGeometryName();
            char *groupName = GetGroupName(bodyGroup);
            if (strcmp(geoName, groupName) == 0)
            {
                mDesiredHSV[2].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[3].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[4].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[5].h = pCurrSpec->GetDefaultHue();
            }
            pCurrSpec++;
        }
        break;
    case 2:
        pCurrSpec = LowerBodySpec;
        while (*pCurrSpec->GetGeometryName() != 0)
        {
            char *geoName = pCurrSpec->GetGeometryName();
            char *groupName = GetGroupName(bodyGroup);
            if (strcmp(geoName, groupName) == 0)
            {
                mDesiredHSV[6].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[7].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[8].h = pCurrSpec->GetDefaultHue();
            }
            pCurrSpec++;
        }
        break;
    }
}

/**
 * Steps a body group's selected part forwards or backwards, wrapping round,
 * then refreshes its texture lists and default hues, takes the skin tone from
 * a new head's face texture, and flags a rebuild.
 *
 * @param bodyGroup Body-part group whose geometry selection is cycled.
 * @param forwards Nonzero to advance; zero to rewind.
 */
void MySkater::NextGeometry(Sint32 bodyGroup, Sint32 forwards)
{
    // Step mSelectedPart[bodyGroup], wrapping within the group's Num parts.
    if (forwards != 0)
    {
        Sint32 partOff = bodyGroup << 2;
        char *partBase = (char *)mSelectedPart;
        Sint32 *pIndex = (Sint32 *)(partBase + partOff);
        Sint32 idx = *pIndex + 1;
        *pIndex = idx;
        Sint32 maxCount = Group[bodyGroup].Num;
        if (idx >= maxCount)
        {
            *pIndex = 0;
        }
    }
    else
    {
        Sint32 partOff = bodyGroup << 2;
        char *partBase = (char *)mSelectedPart;
        Sint32 *pIndex = (Sint32 *)(partBase + partOff);
        Sint32 idx = *pIndex - 1;
        *pIndex = idx;
        if (idx < 0)
        {
            Sint32 maxCount = Group[bodyGroup].Num;
            maxCount--;
            *pIndex = maxCount;
        }
    }
    UpdateGeometry(bodyGroup);
    UpdateDefaultHue(bodyGroup);
    if (bodyGroup == 0)
    {
        _SCreateTexList *modelList = mpTexList[0];
        Sint32 newVal = modelList->TextureName[7] - '1';
        Sint32 oldSkinTone = mSelectedSkinTone;
        mSelectedSkinTone = newVal;
        if (oldSkinTone != newVal)
        {
            mSkinToneChanged = 1;
        }
    }
    mRebuild = 1;
    mInheritBicep = 1;
    mInheritForearm = 1;
}

/**
 * Cycle a character-create texture selection.
 *
 * Resolves the texture specification, body group, and texture index for the
 * requested slot, then advances or rewinds that slot's texture-list entry.
 * The face slot delegates to NextFace because it also cycles skin tones.
 *
 * @param texPart Texture slot to cycle.
 * @param forwards Nonzero to advance; zero to rewind.
 */
void MySkater::NextTexture(Sint32 texPart, Sint32 forwards)
{
    CCreateTexSpec *pSpec;
    Sint32 bodyGroup;
    Sint32 index;

    switch (texPart)
    {
    case 0:
        pSpec = HeadSpec;
        bodyGroup = 0;
        index = 0;
        break;
    case 1:
        pSpec = HeadSpec;
        bodyGroup = 0;
        index = 1;
        break;
    case 2:
        pSpec = UpperBodySpec;
        bodyGroup = 1;
        index = 0;
        break;
    case 3:
        pSpec = UpperBodySpec;
        bodyGroup = 1;
        index = 1;
        break;
    case 4:
        pSpec = UpperBodySpec;
        bodyGroup = 1;
        index = 2;
        break;
    case 6:
        pSpec = LowerBodySpec;
        bodyGroup = 2;
        index = 0;
        break;
    case 7:
        pSpec = LowerBodySpec;
        bodyGroup = 2;
        index = 1;
        break;
    case 8:
        pSpec = LowerBodySpec;
        bodyGroup = 2;
        index = 2;
        break;
    }

    if (forwards != 0)
    {
        if (texPart == 0)
        {
            NextFace(pSpec, forwards);
        }
        else
        {
            mpTexList[texPart]++;
            if (mpTexList[texPart]->TextureName == 0)
            {
                mpTexList[texPart] = GetFirstTexture(
                    pSpec, bodyGroup, index, 0);
            }
        }
    }
    else if (texPart == 0)
    {
        NextFace(pSpec, 0);
    }
    else
    {
        if (mpTexList[texPart] == GetFirstTexture(
                pSpec, bodyGroup, index, 0))
        {
            mpTexList[texPart] = GetFirstTexture(
                pSpec, bodyGroup, index, 1);
        }
        else
        {
            mpTexList[texPart]--;
        }
    }
    mRebuild = 1;
}

/**
 * Steps the selected skin tone. Stepping forwards past the last tone moves to
 * the next face texture and takes that texture's tone; stepping backwards
 * past the first moves to the previous face and continues from the highest
 * tone whose bitmap exists.
 *
 * @param pSpec Character-create texture specification to cycle.
 * @param forwards Nonzero to advance; zero to rewind.
 */
void MySkater::NextFace(CCreateTexSpec *pSpec, Sint32 forwards)
{
    Sint32 oldSkinTone = mSelectedSkinTone;
    char oldSubDir[16];

    printf("%s face!\n", forwards ? "Next" : "Prev");
    Sint32 textureIndex = 0;
    strcpy(oldSubDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");

    while (1)
    {
        if (forwards != 0)
        {
            mSelectedSkinTone++;
        }
        else
        {
            mSelectedSkinTone--;
        }

        {
            if ((Uint32)mSelectedSkinTone > 2)
            {
                if (forwards != 0)
                {
                    mpTexList[textureIndex]++;
                    if (mpTexList[textureIndex]->TextureName == 0)
                    {
                        mpTexList[textureIndex] =
                            GetFirstTexture(
                                pSpec, 0, 0, 0);
                    }
                    mSelectedSkinTone =
                        mpTexList[textureIndex]->TextureName[7] - '1';
                    break;
                }
                else
                {
                    if (mpTexList[textureIndex] ==
                        GetFirstTexture(
                            pSpec, 0, 0, 0))
                    {
                        mpTexList[textureIndex] =
                            GetFirstTexture(
                                pSpec, 0, 0, 1);
                    }
                    else
                    {
                        mpTexList[textureIndex]--;
                    }
                    mSelectedSkinTone = 3;
                }
            }
            else
            {
                {
                    char textureName[32];
                    sprintf(textureName, "%s.bmp",
                            mpTexList[textureIndex]->TextureName);
                    textureName[7] = mSelectedSkinTone + '1';
                    if (FileIO_Exists(textureName) != 0)
                    {
                        break;
                    }
                }
            }
        }
    }

    if (oldSkinTone != mSelectedSkinTone)
    {
        mSkinToneChanged = 1;
    }
    FileIO_SetSubDir(oldSubDir);
}

/**
 * Hides every model in the source region.
 */
void MySkater::Create_Off(void)
{
    Sint32 region = mSourceRegion;
    SPSXRegion *pRegion = &PSXRegion[region];
    Sint32 NumParts = pRegion->NumParts;
    SModel **ppModels = pRegion->ppModels;
    Sint32 i = 0;
    while (i < NumParts)
    {
        SModel *pModel = *ppModels++;
        pModel->Flags |= SModel_Hidden;
        i++;
    }
}

/**
 * Clears the hidden flag on every source model whose part name starts
 * with p1 followed by '_' and contains p2.
 *
 * @param p1 Group-name prefix.
 * @param p2 Body-part suffix.
 */
void MySkater::Create_On(char *p1, char *p2)
{
    char buf[32];
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    SModel **ppModels = pRegion->ppModels;
    Sint32 Parts = pRegion->NumParts;
    sprintf(buf, "%s_", p1);
    Sint32 i = 0;
    if (Parts == 0)
        return;
    SPart *group = Part;
    do
    {
        SModel *pModel = *ppModels;
        ppModels++;
        char *groupName = group->pName;
        char *s1 = strstr(groupName, buf);
        char *s2 = strstr(group->pName, p2);
        if (s1 != 0)
        {
            if (s2 != 0)
            {
                if (group->pName == s1)
                {
                    pModel->Flags &= ~SModel_Hidden;
                }
            }
        }
        i++;
        group++;
    } while (i < Parts);
}

/**
 * Shows the head model of the selected head group.
 *
 * @param p Selected head group name.
 */
void MySkater::Create_OnHead(char *p)
{
    Create_On(p, "_head");
}

/**
 * Shows the board and both wheel models of the selected board group.
 *
 * @param p Selected board group name.
 */
void MySkater::Create_OnBoard(char *p)
{
    Create_On(p, "_board");
    Create_On(p, "_front_wheel");
    Create_On(p, "_back_wheel");
}

/**
 * Enable every torso model belonging to the selected group.
 *
 * @param p Selected torso group name.
 */
void MySkater::Create_OnTorso(char *p)
{
    Create_On(p, "_stomach");
    Create_On(p, "_chest");
    Create_On(p, "_right_bicep");
    Create_On(p, "_right_forearm");
    Create_On(p, "_right_hand");
    Create_On(p, "_left_bicep");
    Create_On(p, "_left_forearm");
    Create_On(p, "_left_hand");
}

/**
 * Enable every leg model belonging to the selected group.
 *
 * @param p Selected leg group name.
 */
void MySkater::Create_OnLegs(char *p)
{
    Create_On(p, "_pelvis");
    Create_On(p, "_left_thigh");
    Create_On(p, "_left_shin");
    Create_On(p, "_left_shoe");
    Create_On(p, "_right_thigh");
    Create_On(p, "_right_shin");
    Create_On(p, "_right_shoe");
}

/**
 * Finds the source part mapped to a build index.
 *
 * @param buildIndex Build-model index to resolve.
 * @return Corresponding source-model index, or -1.
 */
Sint32 MySkater::GetSourceIndex(Sint32 buildIndex)
{
    for (Sint32 sourceIndex = 0;
         sourceIndex < mModelRegionPartCount;
         sourceIndex++)
    {
        if (mStitchDatabase[sourceIndex].buildIndex == buildIndex)
        {
            return sourceIndex;
        }
    }
    return -1;
}

/**
 * For each source part, stores the number of stitch vertices in the
 * parts before it as initialSourceStitch and sets its build index
 * to -1.
 */
void MySkater::GetInternalStitches(void)
{
    Sint32 stitchCount = 0;
    for (Sint32 i = 0; i < PSXRegion[mSourceRegion].NumParts; i++)
    {
        SModel *pModel = PSXRegion[mSourceRegion].ppModels[i];
        mStitchDatabase[i].initialSourceStitch = stitchCount;
        mStitchDatabase[i].buildIndex = -1;
        stitchCount += Create_CountStitches(pModel);
    }
}

/**
 * First records each build model's starting stitch offset, then
 * shifts the vertex and normal references of vertices with pad bit
 * 0x2 set by the difference between the build and source stitch
 * offsets of the part they refer to.
 */
void MySkater::PatchInternalStitches(void)
{
    {
        Sint32 stitchCount = 0;
        Sint32 i = 0;
        while (i < PSXRegion[mBuildRegion].NumParts)
        {
            Sint32 sourceIndex = GetSourceIndex(i);
            SModel *pModel =
                PSXRegion[mSourceRegion].ppModels[sourceIndex];
            mStitchDatabase[sourceIndex].initialBuildStitch =
                stitchCount;
            stitchCount += Create_CountStitches(pModel);
            i++;
        }
    }

    {
        Sint32 i = 0;
        Sint32 offset;
        while (i < PSXRegion[mBuildRegion].NumParts)
        {
            Sint32 sourceIndex = GetSourceIndex(i);
            if (mStitchDatabase[sourceIndex].buildIndex != -1)
            {
                SModel *pModel =
                    PSXRegion[mBuildRegion].ppModels[i];
                SVECTOR *pVertex = pModel->Vertices;
                SVECTOR *pNormal = pVertex + pModel->NumVertices;
                Sint32 j = 0;

                while (j < pModel->NumVertices)
                {
                    if ((pVertex->pad & 2) != 0)
                    {
                        Sint32 stitchedVertexIndex =
                            (Sint32)(Sint16)*(Uint16 *)pVertex >> 3;
                        Sint32 stitchedPartIndex = 0;
                        Sint32 k = 0;

                        while (k < PSXRegion[mSourceRegion].NumParts)
                        {
                            if (mStitchDatabase[stitchedPartIndex].buildIndex != -1 &&
                                stitchedVertexIndex <
                                    mStitchDatabase[k].initialSourceStitch)
                            {
                                break;
                            }
                            stitchedPartIndex = k;
                            k = stitchedPartIndex + 1;
                        }

                        offset =
                            (mStitchDatabase[stitchedPartIndex].initialBuildStitch -
                             mStitchDatabase[stitchedPartIndex].initialSourceStitch) * 8;
                        *(Uint16 *)pVertex =
                            *(Uint16 *)pVertex + offset;
                        *(Uint16 *)pNormal =
                            *(Uint16 *)pNormal + offset;
                    }
                    pVertex++;
                    j++;
                    pNormal++;
                }
            }
            i++;
        }
    }
}

/**
 * Inserts a stitch between two vertex sets. Counts stitchable vertices before
 * the new stitch vertex, then patches type-2 vertices in all build models that
 * reference past this point.
 *
 * @param pNewStitchVertex  Vertex to mark as a directly stitchable endpoint.
 * @param pNewGhostVertex  Vertex that will reference the new stitch index.
 * @param pNewStitchNormal  Normal paired with the stitch vertex.
 * @param pNewGhostNormal  Normal paired with the ghost vertex.
 * @return Number of stitchable vertices preceding the new endpoint.
 */
Sint32 MySkater::InsertStitch(SVECTOR *pNewStitchVertex, SVECTOR *pNewGhostVertex,
                           SVECTOR *pNewStitchNormal, SVECTOR *pNewGhostNormal)
{
    Sint32 stitchIndex = 0;
    Sint32 found = 0;

    SModel **buildModels = PSXRegion[mBuildRegion].ppModels;

    for (Sint32 n = 0; n < 19; n++)
    {
        SModel *pModel = buildModels[n];
        SVECTOR *pVertex = pModel->Vertices;
        SVECTOR *pNormal = pVertex + pModel->NumVertices;
        for (Sint32 j = 0; j < pModel->NumVertices; pVertex++, j++, pNormal++)
        {
            if (pVertex == pNewStitchVertex)
            {
                found = 1;
            }
            if (pVertex->pad & 1)
            {
                // Type 1 (attachable)
                if (found == 0)
                    stitchIndex++;
            }
            else if (pVertex->pad & 2)
            {
                // Type 2 (reference). References are stored shifted left by
                // 3; those at or past the new stitch move up by one, unless
                // the new stitch vertex is already attachable.
                if ((pVertex->vx >> 3) >= stitchIndex && !(pNewStitchVertex->pad & 1))
                {
                    pVertex->vx += 8;
                    pNormal->vx += 8;
                }
            }
        }
    }

    // Mark the stitch vertex as type-1.
    pNewStitchVertex->pad = pNewStitchVertex->pad | 1;

    // Set up the ghost vertex as a type-2 reference.
    *(Uint16 *)pNewGhostVertex = (Uint16)(stitchIndex << 3);
    pNewGhostVertex->vy = 0;
    pNewGhostVertex->vz = 0;
    pNewGhostVertex->pad = pNewGhostVertex->pad | 2;

    // Mark the stitch normal as type-1.
    pNewStitchNormal->pad = pNewStitchNormal->pad | 1;

    // Set up the ghost normal as a type-2 reference.
    *(Uint16 *)pNewGhostNormal = (Uint16)(stitchIndex << 3);
    pNewGhostNormal->vy = 0;
    pNewGhostNormal->vz = 0;
    pNewGhostNormal->pad = pNewGhostNormal->pad | 2;

    return stitchIndex;
}

/**
 * Creates manual stitches between two body parts by comparing transformed
 * vertex positions and linking those within distance threshold.
 *
 * @param mySuper Skater whose decompressed pose transforms are tested.
 * @param partIndexA First source/build body-part index.
 * @param partIndexB Second source/build body-part index.
 */
void MySkater::CreateManualStitches(CSuper *mySuper, Sint32 partIndexA,
                                    Sint32 partIndexB)
{
    SMatrix *pTestTransform =
        Decomp_GetAnimTransform(mySuper);

    SModel *pBuildModelJ =
        PSXRegion[mBuildRegion].ppModels[partIndexA];
    SModel *pBuildModelK =
        PSXRegion[mBuildRegion].ppModels[partIndexB];

    SModel *pCreateModelJ = PSXRegion[mSourceRegion].ppModels[
        GetSourceIndex(partIndexA)];
    SVECTOR *pVertexBuildJ = pBuildModelJ->Vertices;

    SModel *pCreateModelK = PSXRegion[mSourceRegion].ppModels[
        GetSourceIndex(partIndexB)];
    SVECTOR *pVertexCreateJ = pCreateModelJ->Vertices;
    SVECTOR *pVertexNormalBuildJ =
        pVertexBuildJ + pBuildModelJ->NumVertices;
    Sint32 j = 0;

    if (pCreateModelJ->NumVertices == 0)
    {
        return;
    }

    do
    {
        SVECTOR *pVertexCreateK = pCreateModelK->Vertices;
        Sint32 k = 0;
        SVECTOR *pVertexBuildK = pBuildModelK->Vertices;
        SVECTOR *pVertexNormalBuildK =
            pVertexBuildK + pBuildModelK->NumVertices;

        long flag;
        while (k < pCreateModelK->NumVertices)
        {
            VECTOR xformedVertJ;
            VECTOR xformedVertK;

            M3dAsm_NewSetRotTransMatrix(
                &pTestTransform[GetSourceIndex(partIndexA)]);
            RotTrans(pVertexCreateJ, &xformedVertJ, &flag);

            M3dAsm_NewSetRotTransMatrix(
                &pTestTransform[GetSourceIndex(partIndexB)]);
            RotTrans(pVertexCreateK, &xformedVertK, &flag);

            if (abs(xformedVertJ.vx - xformedVertK.vx) < 10)
            {
                if (abs(xformedVertJ.vy - xformedVertK.vy) < 10)
                {
                    if (abs(xformedVertJ.vz - xformedVertK.vz) < 10)
                    {
                        InsertStitch(pVertexBuildJ, pVertexBuildK,
                                     pVertexNormalBuildJ,
                                     pVertexNormalBuildK);
                    }
                }
            }

            pVertexCreateK++;
            pVertexBuildK++;
            pVertexNormalBuildK++;
            k++;
        }

        pVertexCreateJ++;
        pVertexBuildJ++;
        pVertexNormalBuildJ++;
        j++;
    } while (j < pCreateModelJ->NumVertices);
}

/**
 * Decrements the usage count of each recorded build texture, then
 * clears the recorded count.
 */
void MySkater::DecrementBuildTextures(void)
{
    Sint32 count = mChecksumCount;
    if (count > 0)
    {
        Sint32 i = 0;
        Texture **ptr = mpChecksumTexture;
        do
        {
            Texture *entry = *ptr;
            entry->Usage--;
            ptr++;
        } while (++i < mChecksumCount);
    }
    mChecksumCount = 0;
}

/**
 * Builds a checksum list for all 19 build models, then finds each checksum in
 * the source region's texture table and increments that texture's usage count.
 */
void MySkater::IncrementTextureUsage(void)
{
    Sint32 buildRegion = mBuildRegion;
    Sint32 sourceRegion = mSourceRegion;
    SModel **ppModels = PSXRegion[buildRegion].ppModels;
    Uint32 *pPSX = PSXRegion[sourceRegion].pPSX;
    SModel **sourceModels = PSXRegion[sourceRegion].ppModels;
    Uint32 NumModels = PSXFile_ModelCount(sourceModels);
    Uint32 *ChecksumTable = Spool_SkipPackets(pPSX);
    ChecksumTable += NumModels + 1;
    Uint32 NumChecksums = ChecksumTable[-1];

    mChecksumCount = 0;
    for (Sint32 i = 0; i < 19; i++)
    {
        SModel *pModel = *ppModels++;
        BuildChecksumList(
            pModel,
            mChecksumList,
            &mChecksumCount);
    }

    for (Sint32 i = 0;
         i < mChecksumCount;
         i++)
    {
        for (Sint32 j = 0; j < NumChecksums; j++)
        {
            if (mChecksumList[i] ==
                ((Texture **)ChecksumTable)[j]->Checksum)
            {
                mpChecksumTexture[i] = ((Texture **)ChecksumTable)[j];
                ((Texture **)ChecksumTable)[j]->Usage++;
                break;
            }
        }
    }
}

/**
 * Looks up the palette of the slot's texture, copies it into a new HSV buffer
 * for the slot, and reapplies the slot's HSV adjustment.
 *
 * @param texPart Texture-part slot whose palette is remembered.
 * @param checksum  Texture checksum, or -1 to use GetChecksumToReplace(texPart).
 */
void MySkater::RememberPalette(Sint32 texPart, Uint32 checksum)
{
    Uint32 textureChecksum;
    if (checksum == -1)
    {
        textureChecksum = GetChecksumToReplace(texPart);
    }
    else
    {
        textureChecksum = checksum;
    }
    Uint32 paletteChecksum = 0;
    for (Sint32 j = 0; j < mNumTextures; j++)
    {
        if (textureChecksum == mppTextures[j]->mChecksum)
        {
            paletteChecksum = Spool_FindTextureEntry(textureChecksum)->pPalette->Checksum;
        }
    }
    mpPal[texPart] = Pal_FindPaletteEntry(paletteChecksum);
    if (mpPaletteBuffer[texPart] != 0)
    {
        Mem_Delete(mpPaletteBuffer[texPart]);
    }
    mpPaletteBuffer[texPart] = (HSV_VALUE *)Mem_New(256 * sizeof(HSV_VALUE), 0, 1);
    Create_RememberPalette(mpPal[texPart], mpPaletteBuffer[texPart]);
    UpdatePalette(texPart);
}

/**
 * Adjusts the slot's desired HSV from pad 0 (Square/Circle hue,
 * L1/R1 saturation, L2/R2 value), clamps it, and applies it to the
 * slot's palette. Slot 2's colour is copied to slot 8 and, while
 * they still inherit it, to slots 3 and 4; slot 3's colour is
 * copied to slot 4 while it inherits. Pressing an adjustment button
 * on slot 3 stops the bicep and forearm inheriting.
 *
 * @param texPart Texture-part slot whose HSV transform is applied.
 */
void MySkater::UpdatePalette(Sint32 texPart)
{
    HSV_VALUE *pPaletteBuffer;

    if (texPart == 3)
    {
        if (Pad[0].Square.Pressed != 0 || Pad[0].Circle.Pressed != 0 ||
            Pad[0].LeftOne.Pressed != 0 || Pad[0].RightOne.Pressed != 0 ||
            Pad[0].LeftTwo.Pressed != 0 || Pad[0].RightTwo.Pressed != 0)
        {
            mInheritBicep = 0;
        }
    }

    if (texPart == 3)
    {
        if (Pad[0].Square.Pressed != 0 || Pad[0].Circle.Pressed != 0 ||
            Pad[0].LeftOne.Pressed != 0 || Pad[0].RightOne.Pressed != 0 ||
            Pad[0].LeftTwo.Pressed != 0 || Pad[0].RightTwo.Pressed != 0)
        {
            mInheritForearm = 0;
        }
    }

    if (Pad[0].Square.Pressed != 0)
    {
        mDesiredHSV[texPart].h -= 4;
    }
    if (Pad[0].Circle.Pressed != 0)
    {
        mDesiredHSV[texPart].h += 4;
    }
    if (mDesiredHSV[texPart].h < 0)
    {
        mDesiredHSV[texPart].h += 360;
    }
    if (mDesiredHSV[texPart].h >= 360)
    {
        mDesiredHSV[texPart].h -= 360;
    }

    if (Pad[0].LeftOne.Pressed != 0 && mDesiredHSV[texPart].s > 0)
    {
        mDesiredHSV[texPart].s -= 8;
    }
    if (Pad[0].RightOne.Pressed != 0 && mDesiredHSV[texPart].s < 512)
    {
        mDesiredHSV[texPart].s += 8;
    }
    if (Pad[0].LeftTwo.Pressed != 0 && mDesiredHSV[texPart].v > 0)
    {
        mDesiredHSV[texPart].v -= 2;
    }
    if (Pad[0].RightTwo.Pressed != 0 && mDesiredHSV[texPart].v < 255)
    {
        mDesiredHSV[texPart].v += 2;
    }

    if (mDesiredHSV[texPart].s < 16)
    {
        mDesiredHSV[texPart].s = 16;
    }
    if (mDesiredHSV[texPart].s > 512)
    {
        mDesiredHSV[texPart].s = 512;
    }
    if (mDesiredHSV[texPart].v < 64)
    {
        mDesiredHSV[texPart].v = 64;
    }
    if (mDesiredHSV[texPart].v > 172)
    {
        mDesiredHSV[texPart].v = 172;
    }

    pPaletteBuffer = mpPaletteBuffer[texPart];
    Create_UpdatePalette(
        mpPal[texPart], pPaletteBuffer,
        mDesiredHSV[texPart].h,
        mDesiredHSV[texPart].s,
        mDesiredHSV[texPart].v);

    if (texPart == 2)
    {
        HSV_VALUE *pPaletteBuffer;

        mDesiredHSV[8] = mDesiredHSV[2];
        pPaletteBuffer = mpPaletteBuffer[8];
        if (pPaletteBuffer != 0)
        {
            Create_UpdatePalette(
                mpPal[8], pPaletteBuffer,
                mDesiredHSV[8].h,
                mDesiredHSV[8].s,
                mDesiredHSV[8].v);
        }

        if (mInheritBicep != 0)
        {
            mDesiredHSV[3] = mDesiredHSV[2];
            pPaletteBuffer = mpPaletteBuffer[3];
            if (pPaletteBuffer != 0)
            {
                Create_UpdatePalette(
                    mpPal[3], pPaletteBuffer,
                    mDesiredHSV[3].h,
                    mDesiredHSV[3].s,
                    mDesiredHSV[3].v);
            }
        }

        if (mInheritForearm != 0)
        {
            mDesiredHSV[4] = mDesiredHSV[2];
            pPaletteBuffer = mpPaletteBuffer[4];
            if (pPaletteBuffer != 0)
            {
                Create_UpdatePalette(
                    mpPal[4], pPaletteBuffer,
                    mDesiredHSV[4].h,
                    mDesiredHSV[4].s,
                    mDesiredHSV[4].v);
            }
        }
    }
    else if (texPart == 3)
    {
        HSV_VALUE *pPaletteBuffer;

        if (mInheritForearm != 0)
        {
            mDesiredHSV[4] = mDesiredHSV[3];
            pPaletteBuffer = mpPaletteBuffer[4];
            if (pPaletteBuffer != 0)
            {
                Create_UpdatePalette(
                    mpPal[4], pPaletteBuffer,
                    mDesiredHSV[4].h,
                    mDesiredHSV[4].s,
                    mDesiredHSV[4].v);
            }
        }
    }
}

/**
 * Sets each of the 19 animation-order slots on the skater from the
 * low byte of the matching mAnimOrder entry.
 *
 * @param pBuildSkater  Skater whose animation order is set.
 */
void MySkater::PatchAnimationOrder(CSuper *pBuildSkater)
{
    Sint32 i = 0;
    Uint8 *orderPtr = (Uint8 *)mAnimOrder;
    do
    {
        pBuildSkater->SetAnimOrder(i & 0xFF, *orderPtr);
        orderPtr += 4;
        i++;
    } while (i < 19);
}

/**
 * Build the create-a-skater preview actors, fonts, part menu, and prompts.
 */
CharacterEditor::CharacterEditor()
    : ScreenElementList(0, 0, -1, -1)
{
    ScreenElement *pElement;
    /* Loop counter shared by the Group-count and item-position loops. */
    Sint32 i;

    mpSkater = &sMySkater;

    mpBuildSkater = new CSuper();
    mpBuildSkater->mpLight = &Skater_CreateLight;
    mpBuildSkater->mPos.vx = 150 * 4096;

    mpSourceSkater = new CSuper();
    mpSourceSkater->mpLight = &Skater_CreateLight;
    mpSourceSkater->mPos.vx = 0;

    Create_InitSystem();
    sprintf(mpSkater->mAnimName, "anims_cs");

    {
        Sprite2 *background = new Sprite2(
            "s2bgd4.bmp", 1, 64, 64);
        mBackground = background;
    }

    mpSkater->Init(mpSkater->mAnimName);

    {
        Sint32 i;
        for (i = 0; i < 9; i++)
        {
            mpSkater->mpOldList[i] = 0;
        }
    }
    mpSkater->mInheritBicep = 1;
    mpSkater->mInheritForearm = 1;

    mpBuildSkater->InitItem(
        mpSkater->mAnimName);
    mpSourceSkater->InitItem("sk2def");
    mpBuildSkater->SetAnimSpeed(CSuper::AnimationFrameUnit);
    {
        CSuper *cycleSkater = mpBuildSkater;
        TimeScale = 256;
        cycleSkater->CycleAnim(0, 1);
    }

    {
        for (i = 0; i < 4; i++)
        {
            Group[i].Num = Create_CountString(
                Group[i].pSearch, mpSkater->mSourceRegion);
        }
    }

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = -50;
    MikeCamera[0].Position.vz = -300;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(10, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    mFont1 = *FontManager::GetFont("s2font1.fnt");
    mFont1.JustX = 0;
    mFont1.JustY = 3;
    mFont1.R = 128;
    mFont1.G = 128;
    mFont1.B = 128;
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = 0x1000;

    mFont2 = *FontManager::GetFont("s2skata2.fnt");
    mFont2.JustX = 0;
    mFont2.JustY = 3;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;
    mFont2.SpaceY = 0;
    mFont2.Scale = 0x1000;

    mFont3 = *FontManager::GetFont("s2font2.fnt");
    mFont3.JustX = 0;
    mFont3.JustY = 3;
    mFont3.R = 128;
    mFont3.G = 128;
    mFont3.B = 128;
    mFont3.Shadow = false;
    mFont3.SpaceX = 0;

    {
        mMenu = new VerticalMenu2(0x3C, 0x2F, 0x60, 0x90, 0, 0, 3);
    }

    {
        mProps = new TextMenuProperties;
    }

    mProps->TheFont = *FontManager::GetFont("s2menu1.fnt");
    mProps->TheFont.JustX = 2;
    mProps->TheFont.JustY = 3;
    mProps->TheFont.R = 0xFF;
    mProps->TheFont.G = 96;
    mProps->TheFont.B = 32;
    mProps->TheFont.Shadow = false;
    mProps->TheFont.SpaceX = 0;
    mProps->BigScale = 0x1000;
    {
        TextMenuProperties *np = mProps;
        np->NormalScale = 0x1000;
        mItem[0] = new TextMenuItem(0, "Head", *mProps);
    }

    mItem[1] = new TextMenuItem(1, " face", *mProps);
    mItem[2] = new TextMenuItem(2, " cap", *mProps);
    mItem[3] = new TextMenuItem(3, "Upper", *mProps);
    mItem[4] = new TextMenuItem(4, " chest", *mProps);
    mItem[5] = new TextMenuItem(5, " bicep", *mProps);
    mItem[6] = new TextMenuItem(6, " forearm", *mProps);
    mItem[7] = new TextMenuItem(7, "Lower", *mProps);
    mItem[8] = new TextMenuItem(8, " thigh", *mProps);
    mItem[9] = new TextMenuItem(9, " shin", *mProps);
    mItem[10] = new TextMenuItem(10, " shoe", *mProps);

    {
        Sint32 i;
        for (i = 0; i < 11; i++)
        {
            mMenu->addItem(mItem[i]);
        }
    }

    mMenu->activate();

    {
        Sint32 y;
        i = 0;
        y = 47;
        do
        {
            mItem[i]->setXY(mItem[i]->X, y);
            y += 13;
            i++;
        } while (i < 11);
    }

    {
        pElement = new TextScreenElement(
            Stats[13].Name, &mFont1, 66, 33, -1, -1);
    }
    addItem(pElement);

    {
        pElement = new SpriteScreenElement(
            "s2crskw1.bmp", 50, 17, -256, -1, 0, 0);
    }
    addItem(pElement);

    pElement = new PromptScreenElement("s2prmpt4.bmp", "select", &mFont3, 63, 220, -1, 260);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt5.bmp", "change", &mFont3, 174, 220, -1, 260);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt1.bmp", "accept", &mFont3, 276, 220, -1, 260);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt2.bmp", "back", &mFont3, 382, 220, -1, 260);
    addItem(pElement);
}

/**
 * Tears down the create-a-skater editor: its UI widgets, skater resources,
 * preview actors, embedded fonts, and the ScreenElementList base.
 */
CharacterEditor::~CharacterEditor()
{
    delete mBackground;

    mpSkater->Free();

    delete mpSourceSkater;
    mpSourceSkater = 0;
    delete mpBuildSkater;
    mpBuildSkater = 0;
    delete mMenu;
    delete mProps;

    Sint32 i;
    for (i = 0; i < 11; i++)
    {
        delete mItem[i];
    }
}

/**
 * Per-frame update for the create-a-skater editor: run the build skater's
 * body AI, spin the model with L1/R1, rebuild geometry, advance part
 * selection from pad input, and refresh the selected palette.
 */
void CharacterEditor::update(void)
{
    static SVECTOR RotAngle;

    mpBuildSkater->InterleaveAI();

    if (Pad[0].LeftOne.Pressed != 0)
        mpBuildSkater->mAngles.vy += 60;
    if (Pad[0].RightOne.Pressed != 0)
        mpBuildSkater->mAngles.vy -= 60;

    mpSkater->Rebuild(mpSourceSkater, mpBuildSkater, 0);
    mpSkater->PatchAnimationOrder(mpBuildSkater);

    Sint32 prev = 0;
    Sint32 next = 0;
    if (Pad[0].Left.Triggered != 0)
    {
        SFX_PlayX(144, 0x2000, 0);
        Pad[0].Left.Triggered = 0;
        prev = 1;
    }
    if (Pad[0].Right.Triggered != 0 || Pad[0].X.Triggered != 0)
    {
        SFX_PlayX(144, 0x2000, 0);
        next = 1;
        Pad[0].Right.Triggered = 0;
        Pad[0].X.Triggered = 0;
    }
    mpSkater->mSkinToneChanged = 0;

    if (prev != 0 || next != 0)
    {
        switch (mMenu->getHighlighted())
        {
        case 0:
            mpSkater->NextGeometry(0, next);
            break;
        case 1:
            mpSkater->NextTexture(0, next);
            break;
        case 2:
            if (mpSkater->mpTexList[1] != 0)
            {
                mpSkater->NextTexture(1, next);
            }
            break;
        case 3:
            mpSkater->NextGeometry(1, next);
            break;
        case 4:
            mpSkater->NextTexture(2, next);
            break;
        case 5:
            mpSkater->NextTexture(3, next);
            break;
        case 6:
            if (mpSkater->mpTexList[4] != 0)
            {
                mpSkater->NextTexture(4, next);
            }
            break;
        case 7:
            mpSkater->NextGeometry(2, next);
            break;
        case 8:
            mpSkater->NextTexture(6, next);
            break;
        case 9:
            if (mpSkater->mpTexList[7] != 0)
            {
                mpSkater->NextTexture(7, next);
            }
            break;
        case 10:
            mpSkater->NextTexture(8, next);
            break;
        default:
            break;
        }
    }

    PaletteSelected = -1;
    switch (mMenu->getHighlighted())
    {
    case 0:
    case 1:
        PaletteSelected = 0;
        break;
    case 2:
        PaletteSelected = 1;
        break;
    case 3:
    case 4:
        PaletteSelected = 2;
        break;
    case 5:
        PaletteSelected = 3;
        break;
    case 6:
        if (mpSkater->mpTexList[4] != 0)
        {
            PaletteSelected = 4;
        }
        break;
    case 7:
    case 8:
        PaletteSelected = 6;
        break;
    case 9:
        if (mpSkater->mpTexList[7] != 0)
        {
            PaletteSelected = 7;
        }
        break;
    case 10:
    default:
        break;
    }
    if (mpSkater->mpPaletteBuffer[PaletteSelected] != 0)
    {
        mpSkater->UpdatePalette(PaletteSelected);
    }
    ScreenElementList::update();
}

/**
 * Draw one frame of the character editor: the names of the selected head,
 * upper-body and lower-body parts and their textures, the part menu (which
 * also takes this frame's menu press), the rebuilt skater, the child screen
 * elements and the background.
 *
 * @param x Parent-list horizontal offset.
 * @param y Parent-list vertical offset.
 */
void CharacterEditor::draw(Sint32 x, Sint32 y)
{
    mFont2.draw(
        140, 55, mpSkater->GetFrontEndName(0, HeadSpec), 0);
    mFont2.draw(
        140, 68, mpSkater->mpTexList[0]->FrontEndName, 0);
    if (mpSkater->mpTexList[1] != 0)
    {
        mFont2.draw(
            140, 81, mpSkater->mpTexList[1]->FrontEndName, 0);
    }

    mFont2.draw(
        140, 94, mpSkater->GetFrontEndName(1, UpperBodySpec), 0);
    mFont2.draw(
        140, 107, mpSkater->mpTexList[2]->FrontEndName, 0);
    mFont2.draw(
        140, 120, mpSkater->mpTexList[3]->FrontEndName, 0);
    if (mpSkater->mpTexList[4] != 0)
    {
        mFont2.draw(
            140, 133, mpSkater->mpTexList[4]->FrontEndName, 0);
    }

    mFont2.draw(
        140, 146, mpSkater->GetFrontEndName(2, LowerBodySpec), 0);
    mFont2.draw(
        140, 159, mpSkater->mpTexList[6]->FrontEndName, 0);
    if (mpSkater->mpTexList[7] != 0)
    {
        mFont2.draw(
            140, 172, mpSkater->mpTexList[7]->FrontEndName, 0);
    }
    mFont2.draw(
        140, 185, mpSkater->mpTexList[8]->FrontEndName, 0);

    // mFont2's horizontal justification, written back before the menu runs.
    Sint32 OldJust = mFont2.JustX;
    mFont2.JustX = OldJust;
    mMenu->draw();

    Sint32 press = Menu_GetPress();
    mMenu->processPress(press);

    mMenu->update();

    M3d_RenderSetup(
        MikeCamera, pViewport, pDoubleBuffer->OrderingTable);
    M3d_BuildTransform(mpBuildSkater);
    M3d_Render(mpBuildSkater);
    M3d_RenderCleanup();

    ScreenElementList::draw(mScreenX + x, mScreenY + y);

    mBackground->draw(0, 0, 1);
}

/**
 * Plays the move sound for Up or Down; X accepts and Triangle leaves the
 * editor, each with its own sound.
 *
 * @return 0 for no action, 1 to accept, or 2 to leave the editor.
 */
Sint32 CharacterEditor::handlePress(void)
{
    if (Pad[0].Up.Triggered != 0 || Pad[0].Down.Triggered != 0)
    {
        SFX_PlayX(144, 0x2000, 0);
    }
    if (Pad[0].X.Triggered != 0)
    {
        SFX_PlayX(145, 0x2000, 0);
        Pad[0].X.Triggered = 0;
        return 1;
    }
    if (Pad[0].Triangle.Triggered != 0)
    {
        SFX_PlayX(147, 0x2000, 0);
        Pad[0].Triangle.Triggered = 0;
        return 2;
    }
    return 0;
}

/**
 * Build the created skater for gameplay or front-end display.  Spools the
 * editor skater's regions with the gameplay or front-end animation file,
 * rebuilds the model from the chosen parts into the build region, strips it
 * down to the needed animations, then clears the source region and compacts
 * texture, palette and pack memory.
 *
 * @param forGame Nonzero to retain the gameplay animation set.
 */
void Create_InitSkater(Sint32 forGame)
{
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();

    CSuper *pSourceSkater = new CSuper();

    pSourceSkater->mpLight = &Skater_CreateLight;
    pSourceSkater->mPos.vx = 100 * 4096;

    MySkater *pMySkater = &sMySkater;
    char *animName;

    if (forGame != 0)
    {
        animName = pMySkater->mAnimName;
        sprintf(animName, "sk2anim");
    }
    else
    {
        animName = pMySkater->mAnimName;
        sprintf(animName, "anims_cs");
    }

    pMySkater->Init(animName);

    // InitItem
    pSourceSkater->InitItem("sk2def");

    // Clear old textures for non-null slots
    {
        Sint32 i = 0;
        _SCreateTexList **oldPtr = pMySkater->mpOldList;
        _SCreateTexList **texPtr = pMySkater->mpTexList;
        do
        {
            _SCreateTexList *tex = *texPtr;
            if (tex != 0)
            {
                *oldPtr = 0;
            }
            oldPtr++;
            i++;
            texPtr++;
        } while (i < 9);
    }

    // Rebuild
    pMySkater->Rebuild(
        pSourceSkater, 0, (forGame == 0) ? 1 : 0);

    // Strip anim
    Spool_StripAnim(pMySkater->mSourceRegion);

    // Default front-end animation list.
    Sint16 FrontEndAnimations[4] = {0, -1, -1, 9999};
    if (forGame != 0)
    {
        ExtraAnims_AddSkatersAnims();
        Spool_StripModel(pMySkater->mBuildRegion, DefaultAnimations);
    }
    else
    {
        Spool_StripModel(pMySkater->mBuildRegion, FrontEndAnimations);
    }

    // Mark the completed build region as usable.
    PSXRegion[pMySkater->mBuildRegion].Usable = 2;

    // Increment texture usage
    pMySkater->IncrementTextureUsage();

    // ClearRegion on source
    ClearRegion(pMySkater->mSourceRegion, 1, 0);

    // Clear the source region filename marker.
    PSXRegion[pMySkater->mSourceRegion].Filename[0] = 0;

    delete pSourceSkater;

    // Free2
    pMySkater->Free2();

    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
}

/**
 * Builds the created skater for front-end display: the same steps as
 * Create_InitSkater with forGame 0, except that every old texture slot is
 * cleared and the PSH and texture data are not freed afterwards.
 */
void Create_InitSkaterFrontEnd(void)
{
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();

    Sint32 forGame = 0;

    CSuper *pSourceSkater = new CSuper();

    MySkater *pMySkater = &sMySkater;
    char *animName = pMySkater->mAnimName;

    pSourceSkater->mpLight = &Skater_CreateLight;
    pSourceSkater->mPos.vx = 100 * 4096;

    sprintf(animName, "anims_cs");

    pMySkater->Init(animName);

    pSourceSkater->InitItem("sk2def");

    // Zero ALL old texture slots (unlike Create_InitSkater which conditionally zeroes)
    {
        Sint32 i = 0;
        _SCreateTexList **oldPtr = pMySkater->mpOldList;
        _SCreateTexList **texPtr = pMySkater->mpTexList;
        do
        {
            _SCreateTexList *tex = *texPtr;
            if (tex != 0)
            {
                *oldPtr = 0;
            }
            *oldPtr = 0;
            oldPtr++;
            i++;
            texPtr++;
        } while (i < 9);
    }

    // Zero again
    {
        Sint32 i = 0;
        _SCreateTexList **oldPtr = pMySkater->mpOldList;
        do
        {
            *oldPtr = 0;
            i++;
            oldPtr++;
        } while (i < 9);
    }

    // Rebuild with spool flag = 1
    pMySkater->Rebuild(pSourceSkater, 0, 1);

    // Strip anim
    Spool_StripAnim(pMySkater->mSourceRegion);

    // Default front-end animation list.
    Sint16 FrontEndAnimations[4] = {0, -1, -1, 9999};
    if (forGame != 0)
    {
        ExtraAnims_AddSkatersAnims();
        Spool_StripModel(pMySkater->mBuildRegion, DefaultAnimations);
    }
    else
    {
        Spool_StripModel(pMySkater->mBuildRegion, FrontEndAnimations);
    }

    // Mark the completed build region as usable.
    PSXRegion[pMySkater->mBuildRegion].Usable = 2;

    // Increment texture usage
    pMySkater->IncrementTextureUsage();

    // ClearRegion on source
    ClearRegion(pMySkater->mSourceRegion, 1, 0);

    // Clear the source region filename marker.
    PSXRegion[pMySkater->mSourceRegion].Filename[0] = 0;

    delete pSourceSkater;
}

/**
 * Frees the created skater's PSH and texture data, then removes unused
 * textures and palettes and defragments memory.
 */
void Create_FreeSkaterFrontEnd(void)
{
    sMySkater.Free2();
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
}

/**
 * Gives a skater the created skater's animation order, then initializes its
 * item from the created skater's model file.
 *
 * @param pBuildSkater  Skater initialized from the created model.
 */
void Create_BuildSkater(CSuper *pBuildSkater)
{
    MySkater *pMySkater = &sMySkater;
    pMySkater->PatchAnimationOrder(pBuildSkater);
    pBuildSkater->InitItem(pMySkater->mAnimName);
}

/**
 * Frees the created skater's build models, texture usage and build region,
 * if they are allocated.
 */
void Create_FreeSkater(void)
{
    MySkater *pMySkater = &sMySkater;
    if (pMySkater->mFree == 0)
    {
        SModel **entries =
            PSXRegion[pMySkater->mBuildRegion].ppModels;
        Sint32 i = 0;
        SModel **ppModels = entries - 1;
        SModel **ppBuildModels = entries;
        do
        {
            Mem_Delete(*ppBuildModels);
            i++;
            *ppBuildModels = 0;
            ppBuildModels++;
        } while (i < 19);
        Mem_Delete(ppModels);
        pMySkater->DecrementBuildTextures();
        Sint32 buildRegion = pMySkater->mBuildRegion;
        SPSXRegion *region = &PSXRegion[pMySkater->mBuildRegion];
        PSXRegion[pMySkater->mBuildRegion].pAnimFile = 0;
        PSXRegion[buildRegion].pColourPulseData = 0;
        PSXRegion[buildRegion].pTexWibData = 0;
        PSXRegion[buildRegion].Protected = 0;
        PSXRegion[buildRegion].Usable = 0;
        PSXRegion[buildRegion].pHooks = 0;
        PSXRegion[buildRegion].ppModels = 0;
        region->Filename[0] = 0;
        PSXRegion[buildRegion].TexturesInRAM = 0;
        PSXRegion[buildRegion].KeepTexturesInRAM = 0;
        PSXRegion[buildRegion].WhichHeap = 1;
        Mem_Delete(PSXRegion[buildRegion].pPSX);
        PSXRegion[pMySkater->mBuildRegion].pPSX = 0;
        Spool_RemoveUnusedTextures();
        Pal_RemoveUnusedPalettes();
        Pack_DefragmentFully();
        pMySkater->mFree = 1;
    }
}

/**
 * Records the source region's textures for the character editor.
 */
void Create_SaveTextures(void)
{
    sMySkater.SaveTextures();
}

/**
 * Reports whether the character editor's source region is being spooled.
 *
 * @return Nonzero while MySkater::Init is spooling the source region.
 */
Sint32 Create_ProcessingSourcePSX(void)
{
    return Create_IsSourceRegion;
}

/**
 * Reports whether the character editor's build region is being spooled.
 *
 * @return Nonzero while MySkater::Init is spooling the build region.
 */
Sint32 Create_ProcessingBuildPSX(void)
{
    return Create_IsBuildRegion;
}

/**
 * Reports whether a selected character is the created skater (slot 13).
 *
 * @param selectedSkater Selected character index.
 * @return Nonzero for slot 13.
 */
Sint32 Create_UseSkater(Sint32 selectedSkater)
{
    return selectedSkater == 13;
}

/**
 * Run the character editor, including its update/draw loop and
 * the surrounding font, palette, texture, and sky cleanup.  The loop runs
 * until the player accepts or leaves the editor; either way the created
 * skater (slot 13) becomes the selected skater.
 *
 * @return -1 when the editor exits through action 2; otherwise 0.
 */
Sint32 Create_Main(void)
{
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2menu1.fnt");
    FontManager::LoadFont("s2skata2.fnt");

    CharacterEditor *pEditor = new CharacterEditor;

    // Save and clear Db_SkyColor
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    Pad_ClearTriggers(Pad);
    Pad_ClearTriggers(Pad + 1);

    // Main loop
    Sint32 press;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();

        press = pEditor->handlePress();
        if (press == 1)
            break;
        if (press == 2)
            break;

        pEditor->update();
        pEditor->draw(0, 0);

        DrawSync(0);
        Pause(1);

        // Wait until two vertical blanks have passed since the frame began.
        while (Vblanks < GStartTime + 2)
        {
        }

        Db_DisplayDraw();
        PollHost();
    }

    // Delete editor
    delete pEditor;

    // Restore SkyColor
    Db_SkyColor = oldSkyColor;

    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();

    SelectedSkater = 13;

    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2menu1.fnt");
    FontManager::UnloadFont("s2skata2.fnt");

    if (press == 2)
        return -1;
    return 0;
}

/**
 * On the first call only, initializes the editor skater from the anims_cs
 * animation file with default geometry, hues, and skin tone, then releases its
 * build and source regions and frees its PSH and texture data.
 */
void Create_InitSystem(void)
{
    if (GFirstTime != 0)
    {
        MySkater *mpSkater = &sMySkater;
        char *animName = mpSkater->mAnimName;
        sprintf(animName, "anims_cs");
        mpSkater->Init(animName);
        mpSkater->UpdateGeometry(0);
        mpSkater->UpdateGeometry(1);
        mpSkater->UpdateGeometry(2);
        mpSkater->UpdateDefaultHue(0);
        mpSkater->UpdateDefaultHue(1);
        mpSkater->UpdateDefaultHue(2);
        Sint32 i = 0;
        _SCreateTexList **pOldList = mpSkater->mpOldList;
        do
        {
            *pOldList = 0;
            i++;
            pOldList++;
        } while (i < 9);
        Sint32 buildSlot = mpSkater->mBuildRegion;
        _SCreateTexList **texListPtr = mpSkater->mpTexList;
        _SCreateTexList *texEntry = *texListPtr;
        Sint32 skinChar = texEntry->TextureName[7];
        SModel **models = PSXRegion[buildSlot].ppModels;
        mpSkater->mInheritBicep = 1;
        mpSkater->mInheritForearm = 1;
        GFirstTime = 0;
        mpSkater->mSelectedSkinTone = skinChar - '1';
        Mem_Delete(models - 1);
        PSXRegion[mpSkater->mBuildRegion].ppModels = 0;
        ClearRegion(mpSkater->mBuildRegion, 1, 0);
        mpSkater->mBuildRegion = -1;
        ClearRegion(mpSkater->mSourceRegion, 1, 0);
        mpSkater->mSourceRegion = -1;
        Spool_RemoveUnusedTextures();
        Pal_RemoveUnusedPalettes();
        Pack_DefragmentFully();
        mpSkater->Free2();
    }
}

/**
 * Advances the spooler in the character editor's directory and downloads any
 * texture files that have loaded.
 *
 * @return Nonzero once the create-a-skater texture set is fully loaded.
 */
Sint32 Create_SpoolTextures(void)
{
    char oldSubDir[16];
    strcpy(oldSubDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");
    Spooler::SpoolMgr->Update();
    sMySkater.ProcessSpoolerEntry();
    FileIO_SetSubDir(oldSubDir);
    return Spooler::SpoolMgr->IsSetDone();
}

/**
 * Starts spooling the queued texture files from the character editor's
 * directory.
 */
void Create_BeginSpooling(void)
{
    char oldSubDir[16];
    strcpy(oldSubDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");
    Spooler *spoolMgr = Spooler::SpoolMgr;
    spoolMgr->Spooool();
    FileIO_SetSubDir(oldSubDir);
}
