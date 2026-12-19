// Character-creation models, textures, palettes, and front-end editor.

// Character-creation types and declarations.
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

struct tag_S_Pal;

struct CBody;
struct EditorOutModel;
struct EditorInModel;
struct LevelGenerator;
struct CBruce;
struct CBaddy;
struct SModel;
struct SHook;
struct CPowerUp;
struct SDoubleBuffer;

struct _StitchEntry {
    short initialSourceStitch;
    short initialBuildStitch;
    short buildIndex;
};

struct _SpoolerEntry {
    unsigned int checksum;
    char filename[32];
    int spoolID;
    int texPart;
};

struct SPart {
    char *pName;
    char GroupName[16];
};

struct SGroup {
    unsigned char Num;
    char *pSearch;
};

struct SManualStitchPart {
    char *pName;
};

struct MySkaterTextureInfo : CClass {
    unsigned int mChecksum;
    RECT mUVRect;
    unsigned int mPart[120];
    int mPartCount;

    /** Initialize one texture-info record for the supplied asset checksum. */
    MySkaterTextureInfo(unsigned int checksum);
    /** Record a body part that uses this texture. */
    void AddBodyPart(int partNum);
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

int PaletteSelected = -1;
int GFirstTime = 1;

static int Create_NextBuildIndex = 0;
static int Create_IsSourceRegion = 0;
static int Create_IsBuildRegion = 0;

struct SCamera;
static SViewport *pViewport = &CreateViewport;

/**
 * PSH parser state: the index of the next part to record, the number of parts
 * parsed, and the loaded PSH text buffer (released by Free2).
 */
static int NextPart;
static int Create_Parts;
static char *pPSH;

// Types

struct FontCharacter;
struct TextEffect;

// Classes

/**
 * Create-a-skater state: the selected parts, texture lists and palettes, the
 * source and build regions, stitch records and the texture spooler queue.
 */
class MySkater : public CClass {
public:
    _SpoolerEntry mSpoolerEntryList[9];
    int mSpoolerEntryCount;
    int mSpoolSetDone;
    int mSkinToneChanged;
    _SCreateTexList *mpTexList[9];
    _SCreateTexList *mpOldList[9];
    HSV_VALUE *mpPaletteBuffer[9];
    tag_S_Pal *mpPal[9];
    HSV_VALUE mDesiredHSV[9];
    int mInheritBicep;
    int mInheritForearm;
    int mSourceRegion;
    int mBuildRegion;
    int mFree;
    MySkaterTextureInfo **mppTextures;
    int mNumTextures;
    int mSelectedSkinTone;
    int mRebuild;
    int mSelectedPart[4];
    _StitchEntry mStitchDatabase[120];
    int mAnimOrder[19];
    unsigned int mChecksumList[32];
    Texture *mpChecksumTexture[32];
    int mChecksumCount;
    int mModelRegionPartCount;
    char mAnimName[32];

    char *GetFrontEndName(int Number, CCreateTexSpec *pSpec);
    char *GetGroupName(int Number);
    char *Create_GetGroupName(char *p, int Number);
    MySkater(void);
    ~MySkater();
    Texture *FindTexture(unsigned int checksum);
    void SaveTextures(void);
    void UpdateTextureList(void);
    MySkaterTextureInfo *FindTextureInfo(unsigned int checksum);
    void BuildChecksumList(SModel *pModel, unsigned int *pChecksumList, int *pChecksumCount);
    void Init(char *pAnimFile);
    void UpdateStats(char *partName, int modelIndex);
    void Rebuild(CSuper *pSourceSkater, CSuper *pBuildSkater, int spoolTextures);
    int TextureIsInBodyPart(unsigned int checksum, char *part);
    unsigned int FindUniqueTextureBySize(char *inPart, int findLarger);
    unsigned int FindUniqueTexture(char *inPart, char *notInPart,
                                   char *notInPart2);
    int FindBuildIndex(char *name);
    unsigned int GetChecksumToReplace(int texPart);
    char *GetSkinToneFileName(char *filename);
    void SpoolTextures(void);
    void ReplaceTextures(void);
    void AddSpoolerEntry(unsigned int checksum, char *filename, int texPart);
    void AddSpoolerEntries(void);
    void ProcessSpoolerEntry(void);
    void Free2(void);
    void Free(void);
    _SCreateTexList *GetFirstTexture(CCreateTexSpec *pCurrSpec, int bodyGroup,
                                     int index, int lastTexture);
    void UpdateGeometry(int bodyGroup);
    void UpdateDefaultHue(int bodyGroup);
    void NextGeometry(int bodyGroup, int forwards);
    void NextTexture(int texPart, int forwards);
    void NextFace(CCreateTexSpec *pSpec, int forwards);
    void Create_Off(void);
    void Create_On(char *p1, char *p2);
    void Create_OnHead(char *p);
    void Create_OnBoard(char *p);
    void Create_OnTorso(char *p);
    void Create_OnLegs(char *p);
    int GetSourceIndex(int buildIndex);
    void GetInternalStitches(void);
    void PatchInternalStitches(void);
    int InsertStitch(SVECTOR *pNewStitchVertex, SVECTOR *pNewGhostVertex, SVECTOR *pNewStitchNormal, SVECTOR *pNewGhostNormal);
    void CreateManualStitches(CSuper *mySuper, int partIndexA, int partIndexB);
    void DecrementBuildTextures(void);
    void IncrementTextureUsage(void);
    void RememberPalette(int texPart, unsigned int checksum);
    void UpdatePalette(int texPart);
    void PatchAnimationOrder(CSuper *pBuildSkater);
};

/** Character editor screen: preview skaters, part menu, fonts, and background. */
class CharacterEditor : public ScreenElementList
{
public:
    MySkater *mpSkater;
    CSuper *mpBuildSkater;
    CSuper *mpSourceSkater;
    int mBitsRegion;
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
    int handlePress(void);
    void update(void);
    void draw(int x, int y);
};

/** The create-a-skater state shared by the editor and the game. */
static MySkater sMySkater;

// Prototypes
int Create_GetAnimIndex(int i);
int Create_GetModelIndex(int i);
void Create_LoadPSH(char *pPSHName);
int Create_GetModelSize(SModel *pModel);
int Create_CountString(char *p, int sourceRegion);
int Create_CountStitches(SModel *pModel);
void RefreshTexture(unsigned int Checksum, char *pBuf);

// Functions

/**
 * Returns the index of the first of the 19 BodyPart names contained in
 * Part[i].pName, or -1 if none is.
 *
 * Address:   0x8006D86C
 * int Create_GetAnimIndex(int)
 *
 * @param i Index of the part in Part.
 * @return BodyPart index found in the part's name, or -1 when none is.
 */
int Create_GetAnimIndex(int i)
{
    for (int n = 0; n < 19; n++)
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
 * Address:   0x8006D8E8
 * int Create_GetModelIndex(int)
 *
 * @param i Index of the part in Part.
 * @return Matching model slot, or the next generated build slot.
 */
int Create_GetModelIndex(int i)
{
    for (int n = 0; n < 4; n++)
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
 * Address:   0x8006D970
 * void Create_LoadPSH(char *)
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
 * Address:   0x8006DB08
 * MySkater::GetFrontEndName(int, CCreateTexSpec *)
 *
 * @param Number Body-part group index.
 * @param pSpec First texture specification to inspect.
 * @return Matching front-end display name, or null when none exists.
 */
char *MySkater::GetFrontEndName(int Number, CCreateTexSpec *pSpec)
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
 * Address:   0x8006DBC8
 * MySkater::GetGroupName(int)
 *
 * @param Number Body-part group index.
 * @return Selected group name for that body part.
 */
char *MySkater::GetGroupName(int Number)
{
    char *name = Group[Number].pSearch;
    int index = mSelectedPart[Number];
    return Create_GetGroupName(name, index);
}

/**
 * Scans the source region's parts for names containing p and returns the
 * GroupName of match number Number, counting from zero.
 *
 * Address:   0x8006DC0C
 * MySkater::Create_GetGroupName(char *, int)
 *
 * @param p Body-part name fragment to find.
 * @param Number Zero-based occurrence of that fragment.
 * @return Group name of the matching part; there is no explicit return value
 *         when no part matches.
 */
char *MySkater::Create_GetGroupName(char *p, int Number)
{
    int n = -1;
    int i;
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    int NumParts = pRegion->NumParts;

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
 * Address:   0x8006DCD0
 * int Create_GetModelSize(SModel *)
 *
 * @param pModel  Model to measure.
 * @return Total byte size of the model and its variable-length face data.
 */
int Create_GetModelSize(SModel *pModel)
{
    int i = 0;
    Uint16 vertexCount = pModel->NumVertices;
    Uint16 normalCount = pModel->NumNormals;
    Uint16 faceCount = pModel->NumFaces;

    SVECTOR *Normals = pModel->Vertices + vertexCount;
    unsigned int *pFaceX =
        (unsigned int *)((Uint8 *)Normals + normalCount * sizeof(SVECTOR));

    if (faceCount != 0)
    {
        do
        {
            i++;
            pFaceX += M3dFace_Words(*pFaceX);
        } while (i < faceCount);
    }

    return (int)((Uint8 *)pFaceX - (Uint8 *)pModel);
}

/**
 * Counts the first NumParts entries of Part (NumParts taken from the given
 * region) whose names contain p.
 *
 * Address:   0x8006DD18
 * int Create_CountString(char *, int)
 *
 * @param p Name fragment to count.
 * @param sourceRegion Region containing the part table.
 * @return Number of matching part names.
 */
int Create_CountString(char *p, int sourceRegion)
{
    int i = 0;
    int n = 0;
    SPSXRegion *pRegion =
        (SPSXRegion *)((Uint8 *)PSXRegion +
                       sourceRegion * sizeof(SPSXRegion));
    int NumParts = pRegion->NumParts;

    if (NumParts != 0)
    {
        SPart *part = Part;
        do
        {
            if (strstr(part->pName, p) != 0)
            {
                n++;
            }
            i++;
            part++;
        } while (i < NumParts);
    }

    return n;
}

/**
 * Counts a model's stitch vertices: those with bit 0 of pad set, which mark
 * the vertices where body parts are seamed together (for example torso to
 * legs, or head to torso).
 *
 * Address:   0x8006DDB0
 * int Create_CountStitches(SModel *)
 *
 * @param pModel  Model whose vertices are counted.
 * @return Number of vertices with bit 0 of pad set.
 */
int Create_CountStitches(SModel *pModel)
{
    int i = 0;
    SVECTOR *pVertex = pModel->Vertices;
    int count = 0;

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
 * Address:   0x8006DDFC
 * MySkaterTextureInfo::
 *
 * @param checksum  Checksum of the texture.
 */
MySkaterTextureInfo::MySkaterTextureInfo(unsigned int checksum)
{
    mPartCount = 0;
    mChecksum = checksum;
}

/**
 * Records a body part that uses this texture.
 *
 * Address:   0x8006DE14
 * MySkaterTextureInfo::AddBodyPart(int)
 *
 * @param partNum  Index of a body part that uses this texture.
 */
void MySkaterTextureInfo::AddBodyPart(int partNum)
{
    mPart[mPartCount] = partNum;
    mPartCount++;
}

/**
 * Records the texture's UV rectangle: x is u0 / 2 and y is v0; the width and
 * height span u0..u3 and v0..v3 inclusive.
 *
 * Address:   0x8006DE3C
 * MySkaterTextureInfo::SetTextureInfo(Texture *)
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
 *
 * Address:   0x8006DE8C
 * MySkater::(void)
 */
MySkater::MySkater(void)
{
    // No body-part geometry is selected until Init populates these slots.
    for (int i = 0; i < 4; i++)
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
    for (int i = 0; i < 9; i++)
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
 *
 * Address:   0x8006DF40
 * MySkater::~MySkater()
 */
MySkater::~MySkater()
{
}

/**
 * Finds a source-region texture by checksum.
 *
 * Address:   0x8006DF70
 * MySkater::FindTexture(unsigned int)
 *
 * @param checksum  Checksum of the texture.
 * @return Matching texture, or null when the checksum is absent.
 */
Texture *MySkater::FindTexture(unsigned int checksum)
{
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    SModel **ppModels = pRegion->ppModels;
    unsigned int *pPSX = pRegion->pPSX;
    unsigned int NumModels = PSXFile_ModelCount(ppModels);
    unsigned int *ChecksumTable = Spool_SkipPackets(pPSX);
    ChecksumTable += NumModels + 1;
    unsigned int NumChecksums = ChecksumTable[-1];
    int i = 0;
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
 *
 * Address:   0x8006E008
 * MySkater::SaveTextures(void)
 */
void MySkater::SaveTextures(void)
{
    unsigned int *pPSX = PSXRegion[mSourceRegion].pPSX;
    unsigned int *pStuff = Spool_SkipPackets(pPSX);
    int NumModels = PSXFile_ModelCount(PSXRegion[mSourceRegion].ppModels);
    pStuff += NumModels;

    int Temp = *pStuff++;
    Texture **TextureLookup = (Texture **)pStuff;
    pStuff += Temp;
    Temp = *pStuff++;
    pStuff += Temp * 9;
    Temp = *pStuff++;
    pStuff += Temp * 129;

    unsigned int *pTextureInfo = pStuff;
    unsigned int NumTextures = *pTextureInfo++;
    mppTextures =
        (MySkaterTextureInfo **)Mem_New(
        NumTextures * sizeof(MySkaterTextureInfo *), 0, 1);
    mNumTextures = NumTextures;

    int i = 0;
    if (NumTextures != 0)
    {
        do
        {
            unsigned int *pTexture = (unsigned int *)(
                (unsigned char *)pPSX + *pTextureInfo++);
            unsigned int TextureIndex = pTexture[3];
            int textureSlotOffset = i * sizeof(*mppTextures);
            // Slot i of the texture-info pointer array.
            MySkaterTextureInfo **storePtr =
                (MySkaterTextureInfo **)(textureSlotOffset +
                                          (int)mppTextures);
            MySkaterTextureInfo *result = new MySkaterTextureInfo(
                TextureLookup[TextureIndex]->Checksum);
            i++;
            *storePtr = result;
        } while (i < NumTextures);
    }
}

/**
 * For each source-region part, adds the part index to the texture info of
 * every texture its model uses and records that texture's UV rectangle.
 *
 * Address:   0x8006E160
 * MySkater::UpdateTextureList(void)
 */
void MySkater::UpdateTextureList(void)
{
    unsigned int checksums[32];
    int checksumCount;
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    Uint16 numParts = pRegion->NumParts;
    SModel **ppModels = pRegion->ppModels;
    int i = 0;
    if (numParts != 0)
    {
        do
        {
            SModel *pModel = *ppModels;
            ppModels++;
            checksumCount = 0;
            BuildChecksumList(pModel, checksums, &checksumCount);
            int j = 0;
            if (checksumCount > 0)
            {
                unsigned int *pCheck = checksums;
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
            i++;
        } while (i < pRegion->NumParts);
    }
}

/**
 * Finds the texture-info record for a texture checksum.
 *
 * Address:   0x8006E264
 * MySkater::FindTextureInfo(unsigned int)
 *
 * @param checksum  Checksum of the texture.
 * @return Matching texture metadata, or null when absent.
 */
MySkaterTextureInfo *MySkater::FindTextureInfo(unsigned int checksum)
{
    for (int i = 0; i < mNumTextures; i++)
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
 * Faces with flag 0x20 match on texture page and texture window; other faces
 * match when the texture page agrees and their first UV lies within the
 * texture's UV bounds.
 *
 * Address:   0x8006E2B4
 * MySkater::BuildChecksumList(SModel *, unsigned int *, int *)
 *
 * @param pModel Model whose faces reference the textures.
 * @param pChecksumList Destination list of unique texture checksums.
 * @param pChecksumCount Current destination count, updated for new entries.
 */
void MySkater::BuildChecksumList(SModel *pModel, unsigned int *pChecksumList,
                                 int *pChecksumCount)
{
    unsigned int NumModels;
    unsigned int *ChecksumTable;
    unsigned int NumChecksums;
    SVECTOR *Normals;
    unsigned int *pFace;
    int i;

    unsigned int *pPSX = PSXRegion[mSourceRegion].pPSX;
    NumModels = PSXFile_ModelCount(PSXRegion[mSourceRegion].ppModels);
    ChecksumTable = Spool_SkipPackets(pPSX);
    i = 0;
    Normals = pModel->Vertices + pModel->NumVertices;
    pFace = M3dFace_First(Normals, pModel->NumNormals);
    unsigned int NumFaces = pModel->NumFaces;
    ChecksumTable += NumModels + 1;
    NumChecksums = ChecksumTable[-1];
    Texture *const *textures = reinterpret_cast<Texture *const *>(ChecksumTable);

    while (i < (int)NumFaces)
    {
        unsigned char v0;
        unsigned char u0;
        unsigned int face;
        unsigned short tpage;
        int match;

        // Match animated faces by page and window, and static faces
        // by page and the first UV coordinate.
        face = *pFace;
        tpage = pFace[M3dFace_UV1TPageWord] >> 16;
        const Uint8 *uv =
            reinterpret_cast<const Uint8 *>(pFace + M3dFace_UV0ClutWord);
        v0 = uv[1];
        u0 = uv[0];

        {
            int i = 0;
            while (i < NumChecksums)
            {
                if ((*pFace & M3dFace_AnimatedTexture) != 0)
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
                    unsigned short minU = pTexture->u0;
                    unsigned short maxU = pTexture->u3;
                    unsigned short minV = pTexture->v0;
                    unsigned short textureTPage = pTexture->tpage;
                    unsigned short maxV = pTexture->v3;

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
                    int foundInChecksums = 0;
                    for (int j = 0; j < *pChecksumCount; j++)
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
 * Address:   0x8006E4A8
 * MySkater::Init(char *)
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
    int i = 0;
    do
    {
        *ppBuildModels = 0;
        i++;
        ppBuildModels++;
    } while (i < 19);
    mRebuild = 1;
    mFree = 0;
}

/**
 * Records a model index in the created skater's stats (Stats[13]) when the
 * part is the board, one of its wheels or the head.
 *
 * Address:   0x8006E5F8
 * MySkater::UpdateStats(char *, int)
 *
 * @param partName Model part name used to identify the stat slot.
 * @param modelIndex Model index stored in the matched slot.
 */
void MySkater::UpdateStats(char *partName, int modelIndex)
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
 * Address: 0x8006E694
 *
 * @param pSourceSkater Skater whose pose is used to create manual stitches.
 * @param pBuildSkater Build skater (not used).
 * @param spoolTextures Select texture spooling instead of in-place replacement.
 */
void MySkater::Rebuild(CSuper *pSourceSkater, CSuper *pBuildSkater,
                       int spoolTextures)
{
    SModel **ppSourceModels;
    SModel **ppBuildModels;

    if (mRebuild == 0)
        goto done;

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
        int i = 0;
        SPart *animGroup = Part;
        do
        {
            SModel *pModel = *ppSourceModels++;
            if (pModel->Flags & SModel_Hidden)
                goto skipEntry;

            {
                int animIndex = Create_GetAnimIndex(i);
                int modelIndex = Create_GetModelIndex(i);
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
                    int modelSize = Create_GetModelSize(pModel);
                    ppBuildModels[modelIndex] =
                        (SModel *)Mem_New(modelSize, 0, 1);
                    Mem_Copy(ppBuildModels[modelIndex], pModel,
                                    modelSize);

                    // Increment build region entry count
                    PSXRegion[mBuildRegion].NumParts++;
                }
            }
        skipEntry:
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

done:
    mRebuild = 0;
}

/**
 * Checks whether a texture is used by a source part whose name contains
 * `part`.
 *
 * Address:   0x8006E95C
 * MySkater::TextureIsInBodyPart(unsigned int, char *)
 *
 * @param checksum  Checksum of the texture.
 * @param part  Name fragment matched against the names of the parts using it.
 * @return 1 when the texture belongs to the requested body part; otherwise 0.
 */
int MySkater::TextureIsInBodyPart(unsigned int checksum, char *part)
{
    for (int i = 0; i < mNumTextures; i++)
    {
        if (mppTextures[i]->mChecksum == checksum)
        {
            for (int j = 0; j < mppTextures[i]->mPartCount; j++)
            {
                int bodyPart = mppTextures[i]->mPart[j];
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
 * Address:   0x8006EA8C
 * MySkater::FindUniqueTextureBySize(char *, int)
 *
 * @param inPart  Build-part name whose source animation group is searched.
 * @param findLarger  Select the largest match when multiple textures qualify.
 * @return The sole matching checksum, or the largest/smallest matching checksum.
 */
unsigned int MySkater::FindUniqueTextureBySize(char *inPart, int findLarger)
{
    int numFound = 0;
    unsigned int checksum = 0;
    int sourceIndex = GetSourceIndex(FindBuildIndex(inPart));
    int largestChecksum = 0;
    int smallestChecksum = 0;
    unsigned int largestSize = 0;
    unsigned int smallestSize = (unsigned int)-1;

    for (int j = 0; j < mNumTextures; j++)
    {
        if (TextureIsInBodyPart(
                mppTextures[j]->mChecksum,
                Part[sourceIndex].pName) != 0)
        {
            checksum = mppTextures[j]->mChecksum;
            MySkaterTextureInfo *myTexInfo = FindTextureInfo(checksum);
            int size = myTexInfo->mUVRect.w * myTexInfo->mUVRect.h;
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
 * Address: 0x8006EC04
 *
 * @param inPart  Body part whose textures are candidates.
 * @param notInPart  Body part excluded on the second and third passes.
 * @param notInPart2  Optional second exclusion used by the fallback passes.
 * @return The checksum when a pass finds exactly one candidate, or the last
 *         candidate considered if no pass is unique.
 */
unsigned int MySkater::FindUniqueTexture(char *inPart, char *notInPart,
                                         char *notInPart2)
{
    int numFound = 0;
    unsigned int checksum = 0;
    int sourceIndex = GetSourceIndex(FindBuildIndex(inPart));
    int sourceIndex2 = GetSourceIndex(FindBuildIndex(notInPart));

    {
        for (int j = 0; j < mNumTextures; j++)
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

    int oldNumFound = numFound;
    {
        numFound = 0;
        for (int j = 0; j < mNumTextures; j++)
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
        int sourceIndex3 = GetSourceIndex(FindBuildIndex(notInPart2));
        {
            numFound = 0;
            for (int j = 0; j < mNumTextures; j++)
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
        int sourceIndex3 = GetSourceIndex(FindBuildIndex(notInPart2));
        {
            numFound = 0;
            for (int j = 0; j < mNumTextures; j++)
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
 * Address:   0x8006F020
 * MySkater::FindBuildIndex(char *)
 *
 * @param name Animation name fragment to find.
 * @return Build-order slot for the matching animation, or -1.
 */
int MySkater::FindBuildIndex(char *name)
{
    int animIndex = -1;
    int i = 0;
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

    int n = 0;
    int *buildArr = mAnimOrder;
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
 * Address: 0x8006F0C8
 *
 * @param texPart Texture-part slot from zero through eight.
 * @return Checksum of the source texture selected for replacement.
 */
unsigned int MySkater::GetChecksumToReplace(int texPart)
{
    if ((unsigned int)texPart < 9)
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
 * Address:   0x8006F220
 * MySkater::GetSkinToneFileName(char *)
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
 *
 * Address:   0x8006F26C
 * MySkater::SpoolTextures(void)
 */
void MySkater::SpoolTextures(void)
{
    char FileNameWithExt[32];
    char oldSubDir[16];
    mSpoolerEntryCount = 0;
    strcpy(oldSubDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");
    int i = 0;
    HSV_VALUE **paletteSlot = mpPaletteBuffer;
    _SCreateTexList **texList = mpTexList;
    do
    {
        _SCreateTexList *texEntry = *texList;
        if (texEntry == 0)
            goto skipslot;
        if (i == 8)
            goto skipslot;
        {
            sprintf(FileNameWithExt, "%s.bmp", texEntry->TextureName);
            unsigned int checksum = GetChecksumToReplace(i);
            char *skinName = GetSkinToneFileName(FileNameWithExt);
            AddSpoolerEntry(checksum, skinName, i);
            if (i == 2)
            {
                // Slot 2's bitmap also replaces the pelvis texture, as slot 8.
                int checksum2 = FindUniqueTexture("_pelvis", "_thigh", 0);
                _SCreateTexList *torsoTexture = mpTexList[2];
                sprintf(FileNameWithExt, "%s.bmp", torsoTexture->TextureName);
                char *skinName2 = GetSkinToneFileName(FileNameWithExt);
                AddSpoolerEntry(checksum2, skinName2, 8);
            }
        }
    skipslot:
    {
        HSV_VALUE **modelBuf = paletteSlot;
        HSV_VALUE *oldBuf = *modelBuf;
        if (oldBuf != 0)
        {
            Mem_Delete(oldBuf);
        }
    }
        *paletteSlot = 0;
        paletteSlot++;
        i++;
        texList++;
    } while (i < 9);

    AddSpoolerEntries();
    FileIO_SetSubDir(oldSubDir);
}

/**
 * Replaces each slot's texture from its bitmap when the selection or
 * skin tone changed. Slot 2's bitmap also replaces the pelvis texture.
 *
 * Address:   0x8006F3E8
 * MySkater::ReplaceTextures(void)
 */
void MySkater::ReplaceTextures(void)
{
    char FileNameWithExt[32];
    char oldSubDir[16];
    strcpy(oldSubDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");
    int i = 0;
    int zeroChar = '0';
    _SCreateTexList **texList = mpTexList;
    do
    {
        _SCreateTexList *texEntry = *texList;
        int texOff = i << 2;
        if (texEntry == 0)
            goto skipslot;
        if (i == 8)
            goto skipslot;
        {
            char *oldListBase = (char *)mpOldList;
            _SCreateTexList **oldList =
                (_SCreateTexList **)(oldListBase + texOff);
            _SCreateTexList *oldTex = *oldList;
            if (oldTex == texEntry)
            {
                // Same texture - check if skin changed
                int skinChanged = mSkinToneChanged;
                if (skinChanged == 0)
                    goto skipslot;
            }
            // Load and replace
            sprintf(FileNameWithExt, "%s.bmp", texEntry->TextureName);
            unsigned int checksum = GetChecksumToReplace(i);
            char *skinName = GetSkinToneFileName(FileNameWithExt);
            ReplaceTexture(checksum, skinName);
            *oldList = *texList;

            if (i == 2)
            {
                // Slot 2's bitmap also replaces the pelvis texture (slot 8).
                int checksum2 = FindUniqueTexture("_pelvis", "_thigh", 0);
                _SCreateTexList *torsoTexture = mpTexList[2];
                sprintf(FileNameWithExt, "%s.bmp", torsoTexture->TextureName);
                char *skinName2 = GetSkinToneFileName(FileNameWithExt);
                ReplaceTexture(checksum2, skinName2);
                // Remember the palette when index 7 of the name is '0';
                // otherwise free slot 8's palette buffer.
                _SCreateTexList *torsoTexture2 = mpTexList[2];
                Uint8 nameChar = torsoTexture2->TextureName[7];
                if (nameChar == zeroChar)
                {
                    RememberPalette(8, checksum2);
                    goto skipslot2;
                }
                {
                    HSV_VALUE *oldBuf = mpPaletteBuffer[8];
                    if (oldBuf != 0)
                    {
                        Mem_Delete(oldBuf);
                    }
                }
                mpPaletteBuffer[8] = 0;
            }
        }
    skipslot2:
        // Remember the palette when index 7 of the name is '0';
        // otherwise free this slot's palette buffer.
        {
            _SCreateTexList *texListCur = *texList;
            Uint8 nameChar = texListCur->TextureName[7];
            if (nameChar == zeroChar)
            {
                RememberPalette(i, -1);
                goto nextslot;
            }
            {
                char *paletteBase = (char *)mpPaletteBuffer;
                HSV_VALUE **modelSlot =
                    (HSV_VALUE **)(paletteBase + texOff);
                HSV_VALUE *oldModel = *modelSlot;
                if (oldModel != 0)
                {
                    Mem_Delete(oldModel);
                }
                *modelSlot = 0;
            }
        }
    skipslot:
    nextslot:
        texList++;
        i++;
    } while (i < 9);

    FileIO_SetSubDir(oldSubDir);
}

/**
 * Downloads bitmap file data over the texture with the given checksum, if
 * that texture is loaded.
 *
 * Address:   0x8006F610
 * RefreshTexture(unsigned int, char *)
 *
 * @param Checksum  Checksum of the texture to overwrite.
 * @param pBuf  Bitmap file data downloaded into the texture.
 */
void RefreshTexture(unsigned int Checksum, char *pBuf)
{
    Texture *pTexture = Spool_FindTextureEntry(Checksum);
    if (pTexture != 0)
    {
        int X = pTexture->x;
        int Y = pTexture->y;
        int ClutX = Pal256X;
        tag_S_Pal *palette = pTexture->pPalette;
        int ClutY = Pal256Y + palette->slot;
        DownloadBMP(pBuf, X, Y, ClutX, ClutY);
    }
}

/**
 * Append a texture file to the skater's spooler list.  The entries are
 * submitted by AddSpoolerEntries; when each file has loaded,
 * ProcessSpoolerEntry downloads it over the texture with the given checksum.
 *
 * Address:   0x8006F66C
 * MySkater::AddSpoolerEntry(unsigned int, char *, int)
 *
 * @param checksum  Checksum of the texture the file replaces.
 * @param filename  Name of the bitmap file to load.
 * @param texPart Texture-part slot refreshed when the file arrives.
 */
void MySkater::AddSpoolerEntry(unsigned int checksum, char *filename, int texPart)
{
    mSpoolerEntryList[mSpoolerEntryCount].checksum = checksum;
    strcpy(mSpoolerEntryList[mSpoolerEntryCount].filename, filename);
    mSpoolerEntryList[mSpoolerEntryCount].texPart = texPart;
    mSpoolerEntryCount++;
}

/**
 * Queues every spooler entry's file with the spooler.
 *
 * Address:   0x8006F70C
 * MySkater::AddSpoolerEntries(void)
 */
void MySkater::AddSpoolerEntries(void)
{
    mSpoolSetDone = 0;
    for (int i = 0; i < mSpoolerEntryCount; i++)
    {
        mSpoolerEntryList[i].spoolID =
            Spooler::SpoolMgr->AddFile(mSpoolerEntryList[i].filename, 0);
    }
}

/**
 * Downloads each spooler entry whose file has loaded over its texture, frees
 * the file data and remembers the texture's palette where the slot needs it,
 * then records whether the whole set has finished loading.
 *
 * Address:   0x8006F790
 * MySkater::ProcessSpoolerEntry(void)
 */
void MySkater::ProcessSpoolerEntry(void)
{
    if (mSpoolSetDone != 0)
        return;
    int count = mSpoolerEntryCount;
    if (count <= 0)
        goto alldone;
    {
        int i = 0;
        unsigned int *checksumPtr = &mSpoolerEntryList[0].checksum;
        int *texPartPtr = &mSpoolerEntryList[0].texPart;
        int *handlePtr = &mSpoolerEntryList[0].spoolID;
        do
        {
            int loaded = Spooler::SpoolMgr->IsFileLoaded(*handlePtr);
            if (loaded == 0)
                goto next;
            {
                char *theData =
                    (char *)Spooler::SpoolMgr->GetFile(*handlePtr);
                int checksum = *checksumPtr;
                RefreshTexture(checksum, theData);
                Mem_Delete(theData);
                int texPart = *texPartPtr;
                if (texPart == 8)
                {
                    unsigned int *entryChecksum = checksumPtr;
                    RememberPalette(2, *entryChecksum);
                }
                else
                {
                    _SCreateTexList *texEntry = mpTexList[texPart];
                    Uint8 nameChar = texEntry->TextureName[7];
                    if (nameChar == '0')
                    {
                        RememberPalette(texPart, -1);
                    }
                }
            }
        next:
            checksumPtr = (unsigned int *)((char *)checksumPtr +
                                           sizeof(_SpoolerEntry));
            texPartPtr = (int *)((char *)texPartPtr + sizeof(_SpoolerEntry));
            count = mSpoolerEntryCount;
            i++;
            handlePtr = (int *)((char *)handlePtr + sizeof(_SpoolerEntry));
        } while (i < count);
    }
alldone:
    mSpoolSetDone = Spooler::SpoolMgr->IsSetDone();
}

/**
 * Frees the PSH buffer, texture info entries, and palette buffers.
 *
 * Address:   0x8006F8D0
 * MySkater::Free2(void)
 */
void MySkater::Free2(void)
{
    Mem_Delete(pPSH);
    int count = mNumTextures;
    pPSH = 0;
    if (count > 0)
    {
        int i = 0;
        do
        {
            MySkaterTextureInfo *entry = mppTextures[i];
            delete entry;
            mppTextures[i] = 0;
            i++;
        } while (i < mNumTextures);
    }
    void *arr2 = mppTextures;
    int i = 0;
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
 *
 * Address:   0x8006F9B4
 * MySkater::Free(void)
 */
void MySkater::Free(void)
{
    ClearRegion(mSourceRegion, 1, 0);
    PSXRegion[mSourceRegion].Filename[0] = 0;
    SModel **entries = PSXRegion[mBuildRegion].ppModels;
    int i = 0;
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
    int buildSlot2;
    {
        int buildSlot = mBuildRegion;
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
 * Address:   0x8006FADC
 * MySkater::GetFirstTexture(CCreateTexSpec *, int, int, int)
 *
 * @param pCurrSpec First texture specification to inspect.
 * @param bodyGroup Body-part group matched against the specification.
 * @param index Texture-list slot within the specification.
 * @param lastTexture Nonzero to return the final entry in the list.
 * @return First or final matching texture entry.
 */
_SCreateTexList *MySkater::GetFirstTexture(
    CCreateTexSpec *pCurrSpec, int bodyGroup, int index, int lastTexture)
{
    _SCreateTexList *pTexList =
        pCurrSpec->GetTextureList(index);
    goto check;
body:
{
    char *geoName = pCurrSpec->GetGeometryName();
    char *groupName = GetGroupName(bodyGroup);
    if (strcmp(geoName, groupName) != 0)
        goto nomatch;
    pTexList = pCurrSpec->GetTextureList(index);
    if (pTexList == 0)
        return 0;
    if (lastTexture != 0)
    {
        _SCreateTexList *pNextList;
        goto walkcheck;
    walkloop:
        pTexList = pNextList;
    walkcheck:
        pNextList = pTexList + 1;
        if (pNextList->TextureName != 0)
            goto walkloop;
    }
    return pTexList;
}
nomatch:
    pCurrSpec++;
check:
    if (*pCurrSpec->GetGeometryName() != 0)
        goto body;
    {
        char *groupName2 = GetGroupName(bodyGroup);
        printf("No geometry defined for %s\n", groupName2);
    }
    return pTexList;
}

/**
 * Selects the first texture list for each slot of a body group.
 *
 * Address:   0x8006FBF4
 * MySkater::UpdateGeometry(int)
 *
 * @param bodyGroup Body-part group whose texture lists are initialized.
 */
void MySkater::UpdateGeometry(int bodyGroup)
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
 * Address:   0x8006FD48
 * MySkater::UpdateDefaultHue(int)
 *
 * @param bodyGroup Body-part group whose default hues are refreshed.
 */
void MySkater::UpdateDefaultHue(int bodyGroup)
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
 * Address:   0x8006FF2C
 * MySkater::NextGeometry(int, int)
 *
 * @param bodyGroup Body-part group whose geometry selection is cycled.
 * @param forwards Nonzero to advance; zero to rewind.
 */
void MySkater::NextGeometry(int bodyGroup, int forwards)
{
    // Step mSelectedPart[bodyGroup], wrapping within the group's Num parts.
    if (forwards != 0)
    {
        int partOff = bodyGroup << 2;
        char *partBase = (char *)mSelectedPart;
        int *pIndex = (int *)(partBase + partOff);
        int idx = *pIndex + 1;
        *pIndex = idx;
        int maxCount = Group[bodyGroup].Num;
        if (idx >= maxCount)
        {
            *pIndex = 0;
        }
    }
    else
    {
        int partOff = bodyGroup << 2;
        char *partBase = (char *)mSelectedPart;
        int *pIndex = (int *)(partBase + partOff);
        int idx = *pIndex - 1;
        *pIndex = idx;
        if (idx < 0)
        {
            int maxCount = Group[bodyGroup].Num;
            maxCount--;
            *pIndex = maxCount;
        }
    }
    UpdateGeometry(bodyGroup);
    UpdateDefaultHue(bodyGroup);
    if (bodyGroup == 0)
    {
        _SCreateTexList *modelList = mpTexList[0];
        int newVal = modelList->TextureName[7] - '1';
        int oldSkinTone = mSelectedSkinTone;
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
 * Address:   0x8007003C
 * MySkater::NextTexture(int, int)
 *
 * @param texPart Texture slot to cycle.
 * @param forwards Nonzero to advance; zero to rewind.
 */
void MySkater::NextTexture(int texPart, int forwards)
{
    CCreateTexSpec *pSpec;
    int bodyGroup;
    int index;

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
 * Address:   0x80070224
 * MySkater::NextFace(CCreateTexSpec *, int)
 *
 * @param pSpec Character-create texture specification to cycle.
 * @param forwards Nonzero to advance; zero to rewind.
 */
void MySkater::NextFace(CCreateTexSpec *pSpec, int forwards)
{
    int oldSkinTone = mSelectedSkinTone;
    char oldSubDir[16];

    printf("%s face!\n", forwards ? "Next" : "Prev");
    int textureIndex = 0;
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
            if ((unsigned int)mSelectedSkinTone > 2)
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
 *
 * Address:   0x80070428
 * MySkater::Create_Off(void)
 */
void MySkater::Create_Off(void)
{
    int region = mSourceRegion;
    SPSXRegion *pRegion = &PSXRegion[region];
    int NumParts = pRegion->NumParts;
    SModel **ppModels = pRegion->ppModels;
    int i = 0;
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
 * Address:   0x80070474
 * MySkater::Create_On(char *, char *)
 *
 * @param p1 Group-name prefix.
 * @param p2 Body-part suffix.
 */
void MySkater::Create_On(char *p1, char *p2)
{
    char buf[32];
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    SModel **ppModels = pRegion->ppModels;
    int Parts = pRegion->NumParts;
    sprintf(buf, "%s_", p1);
    int i = 0;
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
 * Address:   0x8007056C
 * MySkater::Create_OnHead(char *)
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
 * Address:   0x80070590
 * MySkater::Create_OnBoard(char *)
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
 * Address: 0x800705F0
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
 * Address: 0x800706B4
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
 * Address:   0x80070764
 * MySkater::GetSourceIndex(int)
 *
 * @param buildIndex Build-model index to resolve.
 * @return Corresponding source-model index, or -1.
 */
int MySkater::GetSourceIndex(int buildIndex)
{
    for (int sourceIndex = 0;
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
 *
 * Address:   0x800707AC
 * MySkater::GetInternalStitches(void)
 */
void MySkater::GetInternalStitches(void)
{
    int stitchCount = 0;
    for (int i = 0; i < PSXRegion[mSourceRegion].NumParts; i++)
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
 *
 * Address:   0x80070880
 * MySkater::PatchInternalStitches(void)
 */
void MySkater::PatchInternalStitches(void)
{
    {
        int stitchCount = 0;
        int i = 0;
        while (i < PSXRegion[mBuildRegion].NumParts)
        {
            int sourceIndex = GetSourceIndex(i);
            SModel *pModel =
                PSXRegion[mSourceRegion].ppModels[sourceIndex];
            mStitchDatabase[sourceIndex].initialBuildStitch =
                stitchCount;
            stitchCount += Create_CountStitches(pModel);
            i++;
        }
    }

    {
        int i = 0;
        int offset;
        while (i < PSXRegion[mBuildRegion].NumParts)
        {
            int sourceIndex = GetSourceIndex(i);
            if (mStitchDatabase[sourceIndex].buildIndex != -1)
            {
                SModel *pModel =
                    PSXRegion[mBuildRegion].ppModels[i];
                SVECTOR *pVertex = pModel->Vertices;
                SVECTOR *pNormal = pVertex + pModel->NumVertices;
                int j = 0;

                if (pModel->NumVertices != 0)
                {
                    do
                    {
                        if ((pVertex->pad & 2) != 0)
                        {
                            int stitchedVertexIndex =
                                (int)(short)*(unsigned short *)pVertex >> 3;
                            int stitchedPartIndex = 0;
                            int k = 0;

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
                            *(unsigned short *)pVertex =
                                *(unsigned short *)pVertex + offset;
                            *(unsigned short *)pNormal =
                                *(unsigned short *)pNormal + offset;
                        }
                        pVertex++;
                        j++;
                        pNormal++;
                    } while (j < pModel->NumVertices);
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
 * Address: 0x80070B28
 *
 * @param pNewStitchVertex  Vertex to mark as a directly stitchable endpoint.
 * @param pNewGhostVertex  Vertex that will reference the new stitch index.
 * @param pNewStitchNormal  Normal paired with the stitch vertex.
 * @param pNewGhostNormal  Normal paired with the ghost vertex.
 * @return Number of stitchable vertices preceding the new endpoint.
 */
int MySkater::InsertStitch(SVECTOR *pNewStitchVertex, SVECTOR *pNewGhostVertex,
                           SVECTOR *pNewStitchNormal, SVECTOR *pNewGhostNormal)
{
    int stitchIndex = 0;
    int found = 0;
    int n = 0;

    SModel **buildModels = PSXRegion[mBuildRegion].ppModels;

    do
    {
        SModel *pModel = *buildModels;
        int j = 0;
        Uint16 vertCount = pModel->NumVertices;
        SVECTOR *pVertex = pModel->Vertices;
        int vertsEnd = vertCount * 8;
        SVECTOR *pNormal = (SVECTOR *)((Uint8 *)pVertex + vertsEnd);
        if (vertCount == 0)
            goto nextModel;
        do
        {
            if (pVertex == pNewStitchVertex)
            {
                found = 1;
            }
            Uint16 pad = pVertex->pad;
            if (pad & 1)
            {
                // Type 1 (attachable)
                if (found != 0)
                    goto patchDone;
                stitchIndex++;
            }
            else if (pad & 2)
            {
                // Type 2 (reference)
                Uint16 vertData = *(Uint16 *)pVertex;
                int sVal = (int)(short)vertData >> 3;
                if (sVal >= stitchIndex)
                {
                    // No patch when the new stitch vertex has pad bit 0x1 set.
                    Uint16 p1pad = pNewStitchVertex->pad;
                    unsigned xored = p1pad ^ 1;
                    if ((xored & 1) == 0)
                        goto patchDone;
                    // Shift the vertex and normal references by one stitch
                    // (references are stored shifted left by 3).
                    Uint16 newVert = (Uint16)(vertData + 8);
                    *(Uint16 *)pVertex = newVert;
                    Uint16 normEnd = *(Uint16 *)pNormal;
                    *(Uint16 *)pNormal = normEnd + 8;
                    vertCount = pModel->NumVertices;
                }
            }
        patchDone:
            pVertex++;
            j++;
            pNormal++;
        } while (j < vertCount);

    nextModel:
        n++;
        buildModels++;
    } while (n < 19);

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
 * Address:   0x80070C74
 * MySkater::CreateManualStitches(CSuper *, int, int)
 *
 * @param mySuper Skater whose decompressed pose transforms are tested.
 * @param partIndexA First source/build body-part index.
 * @param partIndexB Second source/build body-part index.
 */
void MySkater::CreateManualStitches(CSuper *mySuper, int partIndexA,
                                    int partIndexB)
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
    int j = 0;

    if (pCreateModelJ->NumVertices == 0)
    {
        return;
    }

    do
    {
        SVECTOR *pVertexCreateK = pCreateModelK->Vertices;
        int k = 0;
        SVECTOR *pVertexBuildK = pBuildModelK->Vertices;
        SVECTOR *pVertexNormalBuildK =
            pVertexBuildK + pBuildModelK->NumVertices;

        if (pCreateModelK->NumVertices != 0)
        {
            long flag;
            do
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
            } while (k < pCreateModelK->NumVertices);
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
 *
 * Address:   0x80070F14
 * MySkater::DecrementBuildTextures(void)
 */
void MySkater::DecrementBuildTextures(void)
{
    int count = mChecksumCount;
    if (count > 0)
    {
        int i = 0;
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
 *
 * Address:   0x80070F60
 * MySkater::IncrementTextureUsage(void)
 */
void MySkater::IncrementTextureUsage(void)
{
    int buildRegion = mBuildRegion;
    int sourceRegion = mSourceRegion;
    SModel **ppModels = PSXRegion[buildRegion].ppModels;
    unsigned int *pPSX = PSXRegion[sourceRegion].pPSX;
    SModel **sourceModels = PSXRegion[sourceRegion].ppModels;
    unsigned int NumModels = PSXFile_ModelCount(sourceModels);
    unsigned int *ChecksumTable = Spool_SkipPackets(pPSX);
    ChecksumTable += NumModels + 1;
    unsigned int NumChecksums = ChecksumTable[-1];

    mChecksumCount = 0;
    for (int i = 0; i < 19; i++)
    {
        SModel *pModel = *ppModels++;
        BuildChecksumList(
            pModel,
            mChecksumList,
            &mChecksumCount);
    }

    for (int i = 0;
         i < mChecksumCount;
         i++)
    {
        for (int j = 0; j < NumChecksums; j++)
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
 * Address:   0x800710C4
 * MySkater::RememberPalette(int, unsigned int)
 *
 * @param texPart Texture-part slot whose palette is remembered.
 * @param checksum  Texture checksum, or -1 to use GetChecksumToReplace(texPart).
 */
void MySkater::RememberPalette(int texPart, unsigned int checksum)
{
    unsigned int textureChecksum;
    if (checksum == -1)
    {
        textureChecksum = GetChecksumToReplace(texPart);
    }
    else
    {
        textureChecksum = checksum;
    }
    int j = 0;
    int count = mNumTextures;
    unsigned int paletteChecksum = 0;
    if (count > 0)
    {
        do
        {
            MySkaterTextureInfo **arr = mppTextures;
            MySkaterTextureInfo *entry = arr[j];
            int entryChecksum = entry->mChecksum;
            if (textureChecksum != entryChecksum)
                goto next;
            {
                Texture *tex = Spool_FindTextureEntry(textureChecksum);
                tag_S_Pal *pPalette = tex->pPalette;
                count = mNumTextures;
                paletteChecksum = pPalette->Checksum;
            }
        next:
            j++;
        } while (j < count);
    }
    tag_S_Pal *palEntry = Pal_FindPaletteEntry(paletteChecksum);
    int texOff = texPart << 2;
    char *paletteEntryBase = (char *)mpPal;
    tag_S_Pal **paletteEntrySlot =
        (tag_S_Pal **)(paletteEntryBase + texOff);
    char *paletteBufferBase = (char *)mpPaletteBuffer;
    HSV_VALUE **paletteBufferSlot =
        (HSV_VALUE **)(paletteBufferBase + texOff);
    *paletteEntrySlot = palEntry;
    HSV_VALUE *oldModel = *paletteBufferSlot;
    if (oldModel != 0)
    {
        Mem_Delete(oldModel);
    }
    HSV_VALUE *newBuf =
        (HSV_VALUE *)Mem_New(256 * sizeof(HSV_VALUE), 0, 1);
    *paletteBufferSlot = newBuf;
    Create_RememberPalette(*paletteEntrySlot, newBuf);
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
 * Address:   0x800711E0
 * MySkater::UpdatePalette(int)
 *
 * @param texPart Texture-part slot whose HSV transform is applied.
 */
void MySkater::UpdatePalette(int texPart)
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
 * Address:   0x80071604
 * MySkater::PatchAnimationOrder(CSuper *)
 *
 * @param pBuildSkater  Skater whose animation order is set.
 */
void MySkater::PatchAnimationOrder(CSuper *pBuildSkater)
{
    int i = 0;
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
 *
 * Address:   0x80071660
 * CharacterEditor::CharacterEditor(void)
 */
CharacterEditor::CharacterEditor()
    : ScreenElementList(0, 0, -1, -1)
{
    ScreenElement *pElement;
    /* Loop counter shared by the Group-count and item-position loops. */
    int i;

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
        int i = 0;
        do
        {
            mpSkater->mpOldList[i] = 0;
            i++;
        } while (i < 9);
    }
    mpSkater->mInheritBicep = 1;
    mpSkater->mInheritForearm = 1;

    mpBuildSkater->InitItem(
        mpSkater->mAnimName);
    mpSourceSkater->InitItem("sk2def");
    mpBuildSkater->mAnimSpeed = CSuper::AnimationFrameUnit;
    {
        CSuper *cycleSkater = mpBuildSkater;
        TimeScale = 256;
        cycleSkater->CycleAnim(0, 1);
    }

    {
        i = 0;
        do
        {
            Group[i].Num = Create_CountString(
                Group[i].pSearch, mpSkater->mSourceRegion);
            i++;
        } while (i < 4);
    }

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = -50;
    MikeCamera[0].Position.vz = -300;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(10, 6000, 0x800);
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
        int i = 0;
        do
        {
            mMenu->addItem(mItem[i]);
            i++;
        } while (i < 11);
    }

    mMenu->activate();

    {
        int y;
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
 *
 * Address:   0x80071F84
 * CharacterEditor::~CharacterEditor()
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

    int i;
    for (i = 0; i < 11; i++)
    {
        delete mItem[i];
    }
}

/**
 * Per-frame update for the create-a-skater editor: run the build skater's
 * body AI, spin the model with L1/R1, rebuild geometry, advance part
 * selection from pad input, and refresh the selected palette.
 *
 * Address:   0x8007211C
 * CharacterEditor::update(void)
 */
void CharacterEditor::update(void)
{
    mpBuildSkater->InterleaveAI();

    if (Pad[0].LeftOne.Pressed != 0)
        mpBuildSkater->mAngles.vy += 60;
    if (Pad[0].RightOne.Pressed != 0)
        mpBuildSkater->mAngles.vy -= 60;

    mpSkater->Rebuild(mpSourceSkater, mpBuildSkater, 0);
    mpSkater->PatchAnimationOrder(mpBuildSkater);

    int prev = 0;
    int next = 0;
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
 * Address:   0x80072430
 * CharacterEditor::draw(int, int)
 *
 * @param x Parent-list horizontal offset.
 * @param y Parent-list vertical offset.
 */
void CharacterEditor::draw(int x, int y)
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
    int OldJust = mFont2.JustX;
    mFont2.JustX = OldJust;
    mMenu->draw();

    int press = Menu_GetPress();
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
 * Address:   0x800726FC
 * CharacterEditor::handlePress(void)
 *
 * @return 0 for no action, 1 to accept, or 2 to leave the editor.
 */
int CharacterEditor::handlePress(void)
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
 * Address: 0x800727A4
 *
 * @param forGame Nonzero to retain the gameplay animation set.
 */
void Create_InitSkater(int forGame)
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
        int i = 0;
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
    short FrontEndAnimations[4] = {0, -1, -1, 9999};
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
 *
 * Address:   0x800729A4
 * Create_InitSkaterFrontEnd(void)
 */
void Create_InitSkaterFrontEnd(void)
{
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();

    int forGame = 0;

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
        int i = 0;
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
        int i = 0;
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
    short FrontEndAnimations[4] = {0, -1, -1, 9999};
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
 *
 * Address:   0x80072B88
 * Create_FreeSkaterFrontEnd(void)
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
 * Address:   0x80072BC4
 * Create_BuildSkater(CSuper *)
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
 *
 * Address:   0x80072C0C
 * Create_FreeSkater(void)
 */
void Create_FreeSkater(void)
{
    MySkater *pMySkater = &sMySkater;
    if (pMySkater->mFree == 0)
    {
        SModel **entries =
            PSXRegion[pMySkater->mBuildRegion].ppModels;
        int i = 0;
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
        int buildRegion = pMySkater->mBuildRegion;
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
        int one = 1;
        pMySkater->mFree = one;
    }
}

/**
 * Records the source region's textures for the character editor.
 *
 * Address:   0x80072D38
 * Create_SaveTextures(void)
 */
void Create_SaveTextures(void)
{
    sMySkater.SaveTextures();
}

/**
 * Reports whether the character editor's source region is being spooled.
 *
 * Address:   0x80072D5C
 * Create_ProcessingSourcePSX(void)
 *
 * @return Nonzero while MySkater::Init is spooling the source region.
 */
int Create_ProcessingSourcePSX(void)
{
    return Create_IsSourceRegion;
}

/**
 * Reports whether the character editor's build region is being spooled.
 *
 * Address:   0x80072D68
 * Create_ProcessingBuildPSX(void)
 *
 * @return Nonzero while MySkater::Init is spooling the build region.
 */
int Create_ProcessingBuildPSX(void)
{
    return Create_IsBuildRegion;
}

/**
 * Reports whether a selected character is the created skater (slot 13).
 *
 * Address:   0x80072D74
 * Create_UseSkater(int)
 *
 * @param selectedSkater Selected character index.
 * @return Nonzero for slot 13.
 */
int Create_UseSkater(int selectedSkater)
{
    return selectedSkater == 13;
}

/**
 * Run the character editor, including its update/draw loop and
 * the surrounding font, palette, texture, and sky cleanup.  The loop runs
 * until the player accepts or leaves the editor; either way the created
 * skater (slot 13) becomes the selected skater.
 *
 * Address:   0x80072D80
 * Create_Main(void)
 *
 * @return -1 when the editor exits through action 2; otherwise 0.
 */
int Create_Main(void)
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
    unsigned int oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    Pad_ClearTriggers(Pad);
    Pad_ClearTriggers(Pad + 1);

    // Main loop
    int press;
mainloop:
    FrontEnd2_UpdateMusicLoop();
    GStartTime = Vblanks;
    Db_FlipClear();
    CalcPolyBufferEnd();
    Pad_Update();

    press = pEditor->handlePress();
    if (press == 1)
        goto exitloop;
    if (press == 2)
        goto exitloop;

    pEditor->update();
    pEditor->draw(0, 0);

    DrawSync(0);
    Pause(1);

    // Wait until two vertical blanks have passed since the frame began.
    while (Vblanks < GStartTime + 2u)
    {
    }

    Db_DisplayDraw();
    PollHost();
    goto mainloop;

exitloop:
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
 *
 * Address:   0x80072FB4
 * Create_InitSystem(void)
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
        int i = 0;
        _SCreateTexList **pOldList = mpSkater->mpOldList;
        do
        {
            *pOldList = 0;
            i++;
            pOldList++;
        } while (i < 9);
        int buildSlot = mpSkater->mBuildRegion;
        _SCreateTexList **texListPtr = mpSkater->mpTexList;
        _SCreateTexList *texEntry = *texListPtr;
        int skinChar = texEntry->TextureName[7];
        SModel **models = PSXRegion[buildSlot].ppModels;
        mpSkater->mInheritBicep = 1;
        mpSkater->mInheritForearm = 1;
        GFirstTime = 0;
        mpSkater->mSelectedSkinTone = skinChar - '1';
        Mem_Delete(models - 1);
        int buildReg2 = mpSkater->mBuildRegion;
        int a0val = buildReg2;
        PSXRegion[buildReg2].ppModels = 0;
        ClearRegion(a0val, 1, 0);
        int negOne = -1;
        int sourceReg = mpSkater->mSourceRegion;
        mpSkater->mBuildRegion = negOne;
        ClearRegion(sourceReg, 1, 0);
        mpSkater->mSourceRegion = negOne;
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
 * Address:   0x8007310C
 * Create_SpoolTextures(void)
 *
 * @return Nonzero once the create-a-skater texture set is fully loaded.
 */
int Create_SpoolTextures(void)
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
 *
 * Address:   0x80073178
 * Create_BeginSpooling(void)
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
