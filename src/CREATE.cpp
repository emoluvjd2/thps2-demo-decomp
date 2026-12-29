// CREATE.cpp -- The skater made by the player: his model, textures and colors, and the editor

#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "globals.h"
#include "SMODEL.h"
#include "M3DFACE.h"
#include "TEXTURE.h"
#include "CREATE.h"
#include "M3D.h"
#include "PAL256.h"
#include "PDOUBLEBUFFER.h"
#include "CREATE_COLOR.h"
#include "SVIEWPORT.h"
#include "SLIGHT.h"
#include "CBODY.h"
#include "CSUPER.h"
#include "DECOMP.h"
#include "FILEIO.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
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
#include "FRONTSCREENS.h"
#include "DBAPI.h"
#include "IMAGEBASE.h"

/** Number of parts that a skater is built from, with his board and its wheels. */
const Sint32 CREATE_PARTS = 19;

/** Most parts that sk2def.psx, the file with every part to choose from, can have. */
const Sint32 MaxSourceParts = 120;

/** Most textures that a built skater can have. */
const Sint32 MAX_TEXTURE_CHECKSUMS = 32;

/** A part, place or model that does not exist. */
enum { NotFound = -1 };

/** Models of the parts that are stitched by hand; the others have no fixed place. */
enum
{
    MANUAL_PART_PELVIS = 0,
    MANUAL_PART_STOMACH = 1,
    MANUAL_PART_CHEST = 2,
    MANUAL_PART_HEAD = 3,
    FIRST_LIMB_MODEL = 4
};

/** Vertices closer than this on each axis are joined. */
enum { CLOSE_ENOUGH = 10 };

/** Place of the digit for the skin tone in the name of a texture file. The digits go from 1 to MAX_SKIN_TONE. */
enum { SKIN_TONE_DIGIT = 7, MAX_SKIN_TONE = 3 };

/** Colors: how much a frame of a held button changes them, and their limits. */
enum
{
    HUE_STEP = 4,
    SATURATION_STEP = 8,
    VALUE_STEP = 2,
    SATURATION_MIN = 16,
    SATURATION_MAX = 512,
    VALUE_MIN = 64,
    VALUE_MAX = 172
};

/** Stands for no texture whose colors can be changed. */
enum { NoPalette = -1 };

/** Checksum for RememberPalette of the texture that a slot replaces. */
enum { ReplacedTexture = -1 };

/** Angle by which a held L1 or R1 turns the skater in a frame. */
enum { TurnStep = 60 };

/** The groups of parts that are chosen together. */
enum
{
    GROUP_HEAD,
    GROUP_TORSO,
    GROUP_LEGS,
    GROUP_BOARD,
    NUM_BODY_GROUPS
};

/** The textures that are chosen one by one. */
enum
{
    TEXPART_FACE,
    TEXPART_CAP,
    TEXPART_CHEST,
    TEXPART_BICEP,
    TEXPART_FOREARM,
    TEXPART_HAND,
    TEXPART_THIGH,
    TEXPART_SHIN,
    TEXPART_SHOE,
    MAX_TEXPART
};

/** Lines of the menu of the editor. */
enum
{
    MenuHead,
    MenuFace,
    MenuCap,
    MenuUpper,
    MenuChest,
    MenuBicep,
    MenuForearm,
    MenuLower,
    MenuThigh,
    MenuShin,
    MenuShoe,
    MenuLineCount
};

/** What handlePress of the editor found. */
enum
{
    CREATE_WAITING = 0,
    CREATE_ACCEPTED = 1,
    CREATE_CANCELED = 2
};

/**
 * Where the stitches of a source part start, counted over the source and over
 * the built skater, and the place of the part in the built skater or NotFound.
 */
struct _StitchEntry {
    Sint16 initialSourceStitch;
    Sint16 initialBuildStitch;
    Sint16 buildIndex;
};

/** A bitmap file being loaded, and the texture it replaces. */
struct _SpoolerEntry {
    Uint32 checksum;
    char filename[32];
    Sint32 spoolID;
    Sint32 texPart;
};

/** Name of a part with that of its group in front of it, and the name of the group alone. */
struct SPart {
    char *pName;
    char GroupName[16];
};

/** How many choices a group has, and the part that tells them apart. */
struct SGroup {
    Uint8 Num;
    char *pSearch;
};

/** A part that is stitched to its neighbor by the place of its vertices. */
struct SManualStitchPart {
    char *pName;
};

/** A texture of the source file, its place on its page and the parts that use it. */
struct MySkaterTextureInfo : CClass {
    Uint32 mChecksum;
    RECT mUVRect;
    Uint32 mPart[MaxSourceParts];
    Sint32 mPartCount;

    /** Note the checksum of a texture that no part uses yet. */
    MySkaterTextureInfo(Uint32 checksum);
    /** Record a body part that uses this texture. */
    void AddBodyPart(Sint32 partNum);
    /** Copy the source texture's UV rectangle. */
    void SetTextureInfo(Texture *pTexture);

    /** Nothing to release. */
    ~MySkaterTextureInfo() {}
};

/**
 * Body-part search names in animation-order slot order.
 */
char *BodyPart[CREATE_PARTS] = {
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
SGroup Group[NUM_BODY_GROUPS] = {
    {0, "_head"},
    {0, "_chest"},
    {0, "_left_shin"},
    {0, "_board"},
};

/** Projection bounds used by the character-editor skater preview. */
SViewport CreateViewport = {
    SCREENWIDTH, SCREENHEIGHT, 0, 0,
    DefaultHither, DefaultYon, FullViewTanHalf, 0,
    0, 0,
};

/** Lighting used by the character-editor source and build skaters. */
static SLight Skater_CreateLight = {
    {{0, ONE, 0}, {0, -ONE, 0}, {0, 0, ONE}},
    0,
    {{640, 2944, 320}, {640, 2944, 320}, {640, 2944, 320}},
    0,
    {2176, 2176, 2176},
};

/** PSH part records, filled in place by Create_LoadPSH. */
SPart Part[MaxSourceParts] = {};

/** Model-name fragments used to identify the four manual stitch parts. */
SManualStitchPart ManualStitchPart[FIRST_LIMB_MODEL] = {
    {"_pelvis"}, {"_stomach"}, {"_chest"}, {"_head"},
};

/** Texture whose colors the player can change, or NoPalette. */
Sint32 PaletteSelected = NoPalette;

/** Whether the created skater has not been set up since the game started. */
Sint32 GFirstTime = 1;

/** Place in the built skater for the next part that is not stitched by hand. */
static Sint32 Create_NextBuildIndex = 0;

/** Whether the source file or the file to build in is being loaded. */
static Sint32 Create_IsSourceRegion = 0;
static Sint32 Create_IsBuildRegion = 0;

/** View that the editor draws the skater in. */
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
    _SpoolerEntry mSpoolerEntryList[MAX_TEXPART];
    Sint32 mSpoolerEntryCount;
    Sint32 mSpoolSetDone;
    Sint32 mSkinToneChanged;
    _SCreateTexList *mpTexList[MAX_TEXPART];
    _SCreateTexList *mpOldList[MAX_TEXPART];
    HSV_VALUE *mpPaletteBuffer[MAX_TEXPART];
    S_Pal *mpPal[MAX_TEXPART];
    HSV_VALUE mDesiredHSV[MAX_TEXPART];
    Sint32 mInheritBicep;
    Sint32 mInheritForearm;
    Sint32 mSourceRegion;
    Sint32 mBuildRegion;
    Sint32 mFree;
    MySkaterTextureInfo **mppTextures;
    Sint32 mNumTextures;
    Sint32 mSelectedSkinTone;
    Sint32 mRebuild;
    Sint32 mSelectedPart[NUM_BODY_GROUPS];
    _StitchEntry mStitchDatabase[MaxSourceParts];
    Sint32 mAnimOrder[CREATE_PARTS];
    Uint32 mChecksumList[MAX_TEXTURE_CHECKSUMS];
    Texture *mpChecksumTexture[MAX_TEXTURE_CHECKSUMS];
    Sint32 mChecksumCount;
    Sint32 mModelRegionPartCount;
    char mAnimName[32];

    /** Return the name to show for the choice in a group, or null. */
    char *GetFrontEndName(Sint32 Number, CCreateTexSpec *pSpec);
    /** Return the name of the choice in a group. */
    char *GetGroupName(Sint32 Number);
    /** Return the group name of one of the parts with a name in common. */
    char *Create_GetGroupName(char *p, Sint32 Number);
    /** Start with the first choice of everything and plain colors. */
    MySkater(void);
    /** Do nothing; Free and Free2 release what the skater uses. */
    ~MySkater();
    /** Find a texture of the source file, or null. */
    Texture *FindTexture(Uint32 checksum);
    /** List the textures of the source file. */
    void SaveTextures(void);
    /** Note for every texture which parts use it. */
    void UpdateTextureList(void);
    /** Find what is noted about a texture, or null. */
    MySkaterTextureInfo *FindTextureInfo(Uint32 checksum);
    /** Add the textures of a model to a list of checksums. */
    void BuildChecksumList(SModel *pModel, Uint32 *pChecksumList, Sint32 *pChecksumCount);
    /** Load the source file and the file to build in. */
    void Init(char *pAnimFile);
    /** Tell Stats where the board, its wheels and the head are. */
    void UpdateStats(char *partName, Sint32 modelIndex);
    /** Build the skater from the chosen parts, if a choice has changed. */
    void Rebuild(CSuper *pSourceSkater, CSuper *pBuildSkater, Sint32 spoolTextures);
    /** Test whether a part with a name in common uses a texture. */
    Sint32 TextureIsInBodyPart(Uint32 checksum, char *part);
    /** Find the largest or the smallest texture of a part. */
    Uint32 FindUniqueTextureBySize(char *inPart, Sint32 findLarger);
    /** Find the texture that a part has and other parts do not. */
    Uint32 FindUniqueTexture(char *inPart, char *notInPart,
                                   char *notInPart2);
    /** Find the place of a part in the built skater, or NotFound. */
    Sint32 FindBuildIndex(char *name);
    /** Find the texture of the source file that a chosen texture replaces. */
    Uint32 GetChecksumToReplace(Sint32 texPart);
    /** Change a file name to that for the skin tone, if there is such a file. */
    char *GetSkinToneFileName(char *filename);
    /** Start to load the chosen textures. */
    void SpoolTextures(void);
    /** Load the chosen textures that have changed and wait for them. */
    void ReplaceTextures(void);
    /** Note a texture file that is to be loaded. */
    void AddSpoolerEntry(Uint32 checksum, char *filename, Sint32 texPart);
    /** Queue the noted files. */
    void AddSpoolerEntries(void);
    /** Take over the files that have loaded. */
    void ProcessSpoolerEntry(void);
    /** Release the part names, the texture list and the palettes. */
    void Free2(void);
    /** Release everything, with the source file and the built skater. */
    void Free(void);
    /** Find the first or the last texture for the choice in a group. */
    _SCreateTexList *GetFirstTexture(CCreateTexSpec *pCurrSpec, Sint32 bodyGroup,
                                     Sint32 index, Sint32 lastTexture);
    /** Choose the first textures for the choice in a group. */
    void UpdateGeometry(Sint32 bodyGroup);
    /** Set the colors that the choice in a group starts with. */
    void UpdateDefaultHue(Sint32 bodyGroup);
    /** Go to the next or the previous choice in a group. */
    void NextGeometry(Sint32 bodyGroup, Sint32 forwards);
    /** Go to the next or the previous texture. */
    void NextTexture(Sint32 texPart, Sint32 forwards);
    /** Go to the next or the previous skin tone, and on to another face. */
    void NextFace(CCreateTexSpec *pSpec, Sint32 forwards);
    /** Hide every part of the source file. */
    void Create_Off(void);
    /** Show one part of a group. */
    void Create_On(char *p1, char *p2);
    /** Show the head of a group. */
    void Create_OnHead(char *p);
    /** Show the board of a group and its wheels. */
    void Create_OnBoard(char *p);
    /** Show the upper body of a group. */
    void Create_OnTorso(char *p);
    /** Show the lower body of a group. */
    void Create_OnLegs(char *p);
    /** Find the source part at a place in the built skater, or NotFound. */
    Sint32 GetSourceIndex(Sint32 buildIndex);
    /** Count where the stitches of each source part start. */
    void GetInternalStitches(void);
    /** Number the stitches of the built skater anew. */
    void PatchInternalStitches(void);
    /** Join two vertices of the built skater; return the number of the stitch. */
    Sint32 InsertStitch(SVECTOR *pNewStitchVertex, SVECTOR *pNewGhostVertex, SVECTOR *pNewStitchNormal, SVECTOR *pNewGhostNormal);
    /** Join two parts wherever they have a vertex at the same place. */
    void CreateManualStitches(CSuper *mySuper, Sint32 partIndexA, Sint32 partIndexB);
    /** Give up the textures of the built skater. */
    void DecrementBuildTextures(void);
    /** Hold on to the textures of the built skater. */
    void IncrementTextureUsage(void);
    /** Keep the colors of a texture, to change them from. */
    void RememberPalette(Sint32 texPart, Uint32 checksum);
    /** Change the colors of a texture as the player asks for. */
    void UpdatePalette(Sint32 texPart);
    /** Give a skater the animation order of the built one. */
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
    VMenuItem *mItem[MenuLineCount];
    TextMenuProperties *mProps;
    Font mFont1;
    Font mFont2;
    Font mFont3;
    Sprite2 *mBackground;

    /** Build the create-a-skater preview actors, fonts, menus, and prompts. */
    CharacterEditor();
    /** Release the skaters, the menu and the background. */
    ~CharacterEditor();
    /** Handle accept and cancel presses in the character editor. */
    Sint32 handlePress(void);
    /** Turn the skater, change what the player chose and rebuild him. */
    void update(void);
    /** Draw the names of the choices, the menu, the skater and the background. */
    void draw(Sint32 x, Sint32 y);
};

/** The create-a-skater state shared by the editor and the game. */
static MySkater sMySkater;

Sint32 Create_GetAnimIndex(Sint32 i);
Sint32 Create_GetModelIndex(Sint32 i);
void Create_LoadPSH(char *pPSHName);
Sint32 Create_GetModelSize(SModel *pModel);
Sint32 Create_CountString(char *p, Sint32 sourceRegion);
Sint32 Create_CountStitches(SModel *pModel);
void RefreshTexture(Uint32 Checksum, char *pBuf);

/**
 * Returns the index of the first of the BodyPart names contained in
 * Part[i].pName, or NotFound if none is.
 *
 * @param i Index of the part in Part.
 * @return BodyPart index found in the part's name, or NotFound when none is.
 */
Sint32 Create_GetAnimIndex(Sint32 i)
{
    for (Sint32 n = 0; n < CREATE_PARTS; n++)
    {
        if (strstr(Part[i].pName, BodyPart[n]) != 0)
            return n;
    }
    return NotFound;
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
    for (Sint32 n = 0; n < FIRST_LIMB_MODEL; n++)
    {
        if (strstr(Part[i].pName, ManualStitchPart[n].pName) != 0)
            return n;
    }
    return Create_NextBuildIndex++;
}

/**
 * Loads a PSH hierarchy text file into pPSH, lower-cases it, and records one
 * Part entry for each "sk2defpart_" occurrence: the text up to the next '_'
 * is copied into GroupName, and pName points at the group and part name,
 * which is terminated in place at the next whitespace. The following "parent:" entry
 * is skipped. Stores the number of parts found in Create_Parts.
 *
 * @param pPSHName Name of the PSH text file to load.
 */
void Create_LoadPSH(char *pPSHName)
{
    char *p;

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
        p += strlen("sk2defpart_");

        char *g = p;
        char *pGroupName = Part[NextPart].GroupName;
        while (*g != '_')
        {
            *pGroupName++ = *g++;
        }

        Part[NextPart].pName = p;

        while (!WhiteSpace(p))
        {
            p++;
        }

        *p = '\0';
        p = strstr(p + 1, "parent:");

        while (!WhiteSpace(p))
        {
            p++;
        }

        p++;
        while (!WhiteSpace(p))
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
    return Create_GetGroupName(Group[Number].pSearch, mSelectedPart[Number]);
}

/**
 * Scans the source region's parts for names containing p and returns the
 * GroupName of match number Number, counting from zero.
 *
 * @param p Body-part name fragment to find.
 * @param Number Zero-based occurrence of that fragment.
 * @return Group name of the matching part. Nothing is returned when no part
 *         matches.
 */
char *MySkater::Create_GetGroupName(char *p, Sint32 Number)
{
    Sint32 n = -1;
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    Sint32 NumParts = pRegion->NumParts;

    for (Sint32 i = 0; i < NumParts; i++)
    {
        char *pName = Part[i].pName;
        if (strstr(pName, p) != 0)
            n++;
        if (n == Number)
            return Part[i].GroupName;
    }
}

/**
 * Calculates a model's total data size, measuring from the start of the model
 * through its vertices, normals and faces, whose headers give their lengths.
 *
 * @param pModel  Model to measure.
 * @return Total byte size of the model and its variable-length face data.
 */
Sint32 Create_GetModelSize(SModel *pModel)
{
    SVECTOR *Normals = pModel->Vertices + pModel->NumVertices;
    Uint32 *pFaceX = M3dFace_First(Normals, pModel->NumNormals);

    for (Sint32 i = 0; i < pModel->NumFaces; i++)
    {
        pFaceX += FACELEN(*pFaceX);
    }

    return (Uint8 *)pFaceX - (Uint8 *)pModel;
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
        char *pName = Part[i].pName;
        if (strstr(pName, p) != 0)
        {
            n++;
        }
    }

    return n;
}

/**
 * Counts a model's stitches: the vertices with VERTEXFLAGS_STITCH, to which
 * vertices of other parts can be joined.
 *
 * @param pModel  Model whose vertices are counted.
 * @return Number of vertices with VERTEXFLAGS_STITCH.
 */
Sint32 Create_CountStitches(SModel *pModel)
{
    SVECTOR *pVertex;
    Sint32 count = 0;
    Sint32 i;

    for (i = 0, pVertex = pModel->Vertices; i < pModel->NumVertices; i++, pVertex++)
    {
        if (pVertex->pad & VERTEXFLAGS_STITCH)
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
 * pending rebuild; every texture slot starts with hue 0 and with the
 * saturation and value that change nothing.
 */
MySkater::MySkater(void)
{
    for (Sint32 i = 0; i < NUM_BODY_GROUPS; i++)
    {
        mSelectedPart[i] = 0;
    }

    mSourceRegion = NoRegion;
    mBuildRegion = NoRegion;
    mSelectedSkinTone = 0;
    mChecksumCount = 0;
    mppTextures = 0;
    mNumTextures = 0;
    mRebuild = 1;
    mFree = 1;

    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        mpTexList[i] = 0;
        mpPal[i] = 0;
        mpPaletteBuffer[i] = 0;
        mDesiredHSV[i].h = 0;
        mDesiredHSV[i].s = NeutralSaturationScale;
        mDesiredHSV[i].v = NeutralValueScale;
    }
}

/**
 * Does nothing: Free and Free2 release what the skater uses.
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
    Uint32 NumModels = PSXFile_ModelCount(pRegion->ppModels);
    Uint32 *ChecksumTable = Spool_SkipPackets(pRegion->pPSX);
    ChecksumTable += NumModels + 1;
    Uint32 NumChecksums = ChecksumTable[-1];
    Texture **textures = (Texture **)ChecksumTable;
    for (Sint32 i = 0; i < NumChecksums; i++)
    {
        if (textures[i]->Checksum == checksum)
        {
            return textures[i];
        }
    }
    return 0;
}

/**
 * Notes the checksum of every texture in the source file, while its texture
 * table is still in memory.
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
    // Skip the palettes of 16 and of 256 colors.
    Temp = *pStuff++;
    pStuff += Temp * Palette16Words;
    Temp = *pStuff++;
    pStuff += Temp * Palette256Words;

    Uint32 *pTextureInfo = pStuff;
    Uint32 NumTextures = *pTextureInfo++;
    mppTextures = (MySkaterTextureInfo **)Mem_New(
        NumTextures * sizeof(MySkaterTextureInfo *), SMALLHEAP, 1);
    mNumTextures = NumTextures;

    for (Sint32 i = 0; i < NumTextures; i++)
    {
        Uint32 *pTexture = (Uint32 *)((Uint8 *)pPSX + *pTextureInfo++);
        Uint32 TextureIndex = pTexture[PSXTexture_TextureIndex];
        mppTextures[i] = new MySkaterTextureInfo(TextureLookup[TextureIndex]->Checksum);
    }
}

/**
 * For each source-region part, adds the part index to the texture info of
 * every texture its model uses and records that texture's UV rectangle.
 */
void MySkater::UpdateTextureList(void)
{
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    SModel **ppModels = pRegion->ppModels;
    for (Sint32 i = 0; i < pRegion->NumParts; i++)
    {
        SModel *pModel = *ppModels++;
        Uint32 checksums[MAX_TEXTURE_CHECKSUMS];
        Sint32 checksumCount = 0;
        BuildChecksumList(pModel, checksums, &checksumCount);
        for (Sint32 j = 0; j < checksumCount; j++)
        {
            MySkaterTextureInfo *pInfo = FindTextureInfo(checksums[j]);
            pInfo->AddBodyPart(i);
            pInfo->SetTextureInfo(FindTexture(checksums[j]));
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
        if (mppTextures[i]->mChecksum == checksum)
        {
            return mppTextures[i];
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
    Uint32 *pPSX = PSXRegion[mSourceRegion].pPSX;
    Uint32 NumModels = PSXFile_ModelCount(PSXRegion[mSourceRegion].ppModels);
    Uint32 *ChecksumTable = Spool_SkipPackets(pPSX);
    ChecksumTable += NumModels + 1;
    Uint32 NumChecksums = ChecksumTable[-1];
    Texture **textures = (Texture **)ChecksumTable;
    SVECTOR *Normals = pModel->Vertices + pModel->NumVertices;
    Uint32 *pFace = M3dFace_First(Normals, pModel->NumNormals);

    for (Sint32 i = 0; i < pModel->NumFaces; i++, pFace += FACELEN(*pFace))
    {
        Uint16 tpage = M3dFace_TexturedPacket(pFace).texture.Abs.tpage;
        Uint8 v0 = M3dFace_TexturedPacket(pFace).texture.Abs.v0;
        Uint8 u0 = M3dFace_TexturedPacket(pFace).texture.Abs.u0;
        Sint32 match;

        for (Sint32 i = 0; i < NumChecksums; i++)
        {
            Uint16 minU;
            Uint16 maxU;
            Uint16 minV;
            Uint16 maxV;
            if (*pFace & FACEFLAGS_TILED)
            {
                match = tpage == textures[i]->tpage &&
                    textures[i]->TexWin == pFace[CFACE_TEXWIN];
            }
            else
            {
                minU = textures[i]->u0;
                maxU = textures[i]->u3;
                minV = textures[i]->v0;
                maxV = textures[i]->v3;
                match = tpage == textures[i]->tpage &&
                    u0 >= minU && u0 <= maxU && v0 >= minV && v0 <= maxV;
            }

            if (match)
            {
                Sint32 foundInChecksums = 0;
                for (Sint32 j = 0; j < *pChecksumCount; j++)
                {
                    if (pChecksumList[j] == textures[i]->Checksum)
                    {
                        foundInChecksums = 1;
                    }
                }

                if (!foundInChecksums)
                {
                    pChecksumList[*pChecksumCount] = textures[i]->Checksum;
                    (*pChecksumCount)++;
                }
                break;
            }
        }
    }
}

/**
 * Spools the build region from pAnimFile and the sk2def source region,
 * builds the texture list, loads sk2def.psh, and gives the build region a
 * model table with every entry null.
 *
 * @param pAnimFile  PSX file spooled as the build region.
 */
void MySkater::Init(char *pAnimFile)
{
    SModel **modelPointers = (SModel **)Mem_New(
        sizeof(Uint32) + CREATE_PARTS * sizeof(SModel *), BIGHEAP, 1);
    Create_IsBuildRegion = 1;
    mBuildRegion = Spool_PSX(pAnimFile, FILE_PSX, 0, BIGHEAP);
    Spool_Sync();
    Create_IsBuildRegion = 0;
    Create_IsSourceRegion = 1;
    mSourceRegion = Spool_PSX("sk2def", FILE_PSX, 0, SMALLHEAP);
    Spool_Sync();
    Create_IsSourceRegion = 0;
    mModelRegionPartCount = PSXRegion[mSourceRegion].NumParts;
    UpdateTextureList();
    Create_LoadPSH("sk2def.psh");
    PSXRegion[mBuildRegion].ppModels = modelPointers;
    PSXRegion[mBuildRegion].ppModels++;
    ((Uint32 *)PSXRegion[mBuildRegion].ppModels)[-1] = CREATE_PARTS;
    SModel **ppBuildModels = PSXRegion[mBuildRegion].ppModels;
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
    {
        *ppBuildModels++ = 0;
    }
    mRebuild = 1;
    mFree = 0;
}

/**
 * Records a model index in the created skater's stats (Stats[CreatedSkater]) when the
 * part is the board, one of its wheels or the head.
 *
 * @param partName Model part name used to identify the stat slot.
 * @param modelIndex Model index stored in the matched slot.
 */
void MySkater::UpdateStats(char *partName, Sint32 modelIndex)
{
    if (strstr(partName, "_board") != 0)
        Stats[CreatedSkater].Board = modelIndex;
    if (strstr(partName, "_front_wheel") != 0)
        Stats[CreatedSkater].Wheel1 = modelIndex;
    if (strstr(partName, "_back_wheel") != 0)
        Stats[CreatedSkater].Wheel2 = modelIndex;
    if (strstr(partName, "_head") != 0)
        Stats[CreatedSkater].Head = modelIndex;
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
    if (mRebuild)
    {
        Create_Off();
        Create_OnHead(Create_GetGroupName(Group[GROUP_HEAD].pSearch, mSelectedPart[GROUP_HEAD]));
        Create_OnTorso(Create_GetGroupName(Group[GROUP_TORSO].pSearch, mSelectedPart[GROUP_TORSO]));
        Create_OnLegs(Create_GetGroupName(Group[GROUP_LEGS].pSearch, mSelectedPart[GROUP_LEGS]));
        Create_OnBoard(Create_GetGroupName(Group[GROUP_BOARD].pSearch, mSelectedPart[GROUP_BOARD]));

        Create_NextBuildIndex = FIRST_LIMB_MODEL;
        SModel **ppSourceModels = PSXRegion[mSourceRegion].ppModels;
        SModel **ppBuildModels = PSXRegion[mBuildRegion].ppModels;
        PSXRegion[mBuildRegion].NumParts = 0;
        GetInternalStitches();

        for (Sint32 i = 0; i < PSXRegion[mSourceRegion].NumParts; i++)
        {
            SModel *pModel = *ppSourceModels++;
            if (!(pModel->Flags & MODELFLAGS_INVISIBLE))
            {
                Sint32 animIndex = Create_GetAnimIndex(i);
                Sint32 modelIndex = Create_GetModelIndex(i);
                mAnimOrder[modelIndex] = animIndex;
                mStitchDatabase[i].buildIndex = modelIndex;
                UpdateStats(Part[i].pName, modelIndex);

                if (modelIndex != NotFound)
                {
                    if (ppBuildModels[modelIndex] != 0)
                    {
                        Mem_Delete(ppBuildModels[modelIndex]);
                    }
                    Sint32 modelSize = Create_GetModelSize(pModel);
                    ppBuildModels[modelIndex] = (SModel *)Mem_New(modelSize, SMALLHEAP, 1);
                    Mem_Copy(ppBuildModels[modelIndex], pModel, modelSize);
                    PSXRegion[mBuildRegion].NumParts++;
                }
            }
        }

        PatchInternalStitches();

        // Join the pelvis to the stomach and the chest to the head.
        CreateManualStitches(pSourceSkater, MANUAL_PART_PELVIS, MANUAL_PART_STOMACH);
        CreateManualStitches(pSourceSkater, MANUAL_PART_CHEST, MANUAL_PART_HEAD);

        if (spoolTextures)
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
                if (strstr(Part[mppTextures[i]->mPart[j]].pName, part) != 0)
                {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/**
 * Finds the texture of a part of the built skater. When the part has several,
 * it is the one with the largest or the smallest area.
 *
 * @param inPart  Name fragment of the part.
 * @param findLarger  Nonzero for the largest texture, 0 for the smallest.
 * @return Checksum of the texture, or 0 when the part has none.
 */
Uint32 MySkater::FindUniqueTextureBySize(char *inPart, Sint32 findLarger)
{
    Sint32 numFound = 0;
    Uint32 checksum = 0;
    Sint32 sourceIndex = GetSourceIndex(FindBuildIndex(inPart));
    Sint32 largestChecksum = 0;
    Sint32 smallestChecksum = 0;
    Uint32 largestSize = 0;
    Uint32 smallestSize = 0xFFFFFFFF;

    for (Sint32 j = 0; j < mNumTextures; j++)
    {
        if (TextureIsInBodyPart(mppTextures[j]->mChecksum, Part[sourceIndex].pName))
        {
            checksum = mppTextures[j]->mChecksum;
            MySkaterTextureInfo *myTexInfo = FindTextureInfo(checksum);
            Sint32 size = myTexInfo->mUVRect.w * myTexInfo->mUVRect.h;
            if (size > largestSize)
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
    if (findLarger)
        return largestChecksum;
    return smallestChecksum;
}

/**
 * Finds the texture used by inPart, narrowing the candidates pass by
 * pass until exactly one remains: inPart alone; inPart but not
 * notInPart; and, when notInPart2 is given, in neither of the two, and
 * last in inPart but not notInPart2. Prints a message when no pass
 * leaves exactly one.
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

    for (Sint32 j = 0; j < mNumTextures; j++)
    {
        if (TextureIsInBodyPart(mppTextures[j]->mChecksum, Part[sourceIndex].pName))
        {
            numFound++;
            checksum = mppTextures[j]->mChecksum;
        }
    }

    if (numFound == 1)
    {
        return checksum;
    }

    Sint32 oldNumFound = numFound;
    numFound = 0;
    for (Sint32 j = 0; j < mNumTextures; j++)
    {
        if (TextureIsInBodyPart(mppTextures[j]->mChecksum, Part[sourceIndex].pName) &&
            !TextureIsInBodyPart(mppTextures[j]->mChecksum, Part[sourceIndex2].pName))
        {
            numFound++;
            checksum = mppTextures[j]->mChecksum;
        }
    }

    if (numFound == 1)
    {
        return checksum;
    }

    if (notInPart2 != 0)
    {
        Sint32 sourceIndex3 = GetSourceIndex(FindBuildIndex(notInPart2));
        numFound = 0;
        for (Sint32 j = 0; j < mNumTextures; j++)
        {
            if (TextureIsInBodyPart(mppTextures[j]->mChecksum, Part[sourceIndex].pName) &&
                !TextureIsInBodyPart(mppTextures[j]->mChecksum, Part[sourceIndex2].pName) &&
                !TextureIsInBodyPart(mppTextures[j]->mChecksum, Part[sourceIndex3].pName))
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

    if (notInPart2 != 0)
    {
        Sint32 sourceIndex3 = GetSourceIndex(FindBuildIndex(notInPart2));
        numFound = 0;
        for (Sint32 j = 0; j < mNumTextures; j++)
        {
            if (TextureIsInBodyPart(mppTextures[j]->mChecksum, Part[sourceIndex].pName) &&
                !TextureIsInBodyPart(mppTextures[j]->mChecksum, Part[sourceIndex3].pName))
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

    printf("numFound = %d oldNumFound = %d %s %s\n", numFound, oldNumFound, inPart, notInPart);
    return checksum;
}

/**
 * Finds the place of a part in the built skater. When several of the
 * BodyPart names contain `name`, the last of them counts.
 *
 * @param name Name fragment of the part.
 * @return Place of the part in the built skater, or NotFound.
 */
Sint32 MySkater::FindBuildIndex(char *name)
{
    Sint32 animIndex = NotFound;
    for (Sint32 n = 0; n < CREATE_PARTS; n++)
    {
        if (strstr(BodyPart[n], name) != 0)
        {
            animIndex = n;
        }
    }

    for (Sint32 i = 0; i < CREATE_PARTS; i++)
    {
        if (mAnimOrder[i] == animIndex)
        {
            return i;
        }
    }
    return NotFound;
}

/**
 * Select the source texture checksum replaced by one editor texture slot.
 *
 * @param texPart Texture slot, from TEXPART_FACE to TEXPART_SHOE.
 * @return Checksum of the source texture that is replaced. For any other slot
 *         nothing is returned.
 */
Uint32 MySkater::GetChecksumToReplace(Sint32 texPart)
{
    switch (texPart)
    {
    case TEXPART_FACE:
        return FindUniqueTextureBySize("_head", 1);
    case TEXPART_CAP:
        return FindUniqueTextureBySize("_head", 0);
    case TEXPART_CHEST:
        return FindUniqueTexture("_chest", "_bicep", 0);
    case TEXPART_BICEP:
        return FindUniqueTexture("_bicep", "_chest", mpTexList[TEXPART_FOREARM] != 0 ? "_forearm" : 0);
    case TEXPART_FOREARM:
        return FindUniqueTexture("_forearm", "_hand", 0);
    case TEXPART_HAND:
        return FindUniqueTexture("_hand", "_forearm", 0);
    case TEXPART_THIGH:
        return FindUniqueTexture("_thigh", "_pelvis", 0);
    case TEXPART_SHIN:
        return FindUniqueTexture("_shin", "_thigh", 0);
    case TEXPART_SHOE:
        return FindUniqueTexture("_shoe", "_shin", 0);
    }
}

/**
 * Puts the selected skin tone's digit ('1' plus the tone) at SKIN_TONE_DIGIT,
 * restoring the previous character if no such file exists.
 *
 * @param filename  Texture file name, changed in place.
 * @return Filename with the requested skin-tone digit when that file exists.
 */
char *MySkater::GetSkinToneFileName(char *filename)
{
    char origChar = filename[SKIN_TONE_DIGIT];
    filename[SKIN_TONE_DIGIT] = mSelectedSkinTone + '1';
    if (!FileIO_Exists(filename))
    {
        filename[SKIN_TONE_DIGIT] = origChar;
    }
    return filename;
}

/**
 * Starts to load the chosen textures and gives up the palettes kept so far.
 *
 * The texture of the chest also replaces that of the pelvis. That copy takes
 * the slot of the shoes, whose own texture is not loaded.
 */
void MySkater::SpoolTextures(void)
{
    char FileNameWithExt[32];
    char oldSubDir[16];
    mSpoolerEntryCount = 0;
    strcpy(oldSubDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        if (mpTexList[i] != 0 && i != TEXPART_SHOE)
        {
            sprintf(FileNameWithExt, "%s.bmp", mpTexList[i]->TextureName);
            Uint32 checksum = GetChecksumToReplace(i);
            AddSpoolerEntry(checksum, GetSkinToneFileName(FileNameWithExt), i);
            if (i == TEXPART_CHEST)
            {
                Uint32 checksum = FindUniqueTexture("_pelvis", "_thigh", 0);
                sprintf(FileNameWithExt, "%s.bmp", mpTexList[TEXPART_CHEST]->TextureName);
                AddSpoolerEntry(checksum, GetSkinToneFileName(FileNameWithExt), TEXPART_SHOE);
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
 * Loads the chosen textures that have changed, or all of them when the skin
 * tone has changed.
 *
 * The texture of the chest also replaces that of the pelvis. That copy takes
 * the slot of the shoes, whose own texture is not loaded. The colors of a
 * texture whose name has '0' at SKIN_TONE_DIGIT can be changed, so its palette is kept.
 */
void MySkater::ReplaceTextures(void)
{
    char FileNameWithExt[32];
    char oldSubDir[16];
    strcpy(oldSubDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        if (mpTexList[i] != 0 && i != TEXPART_SHOE)
        {
            if (mpOldList[i] != mpTexList[i] || mSkinToneChanged)
            {
                sprintf(FileNameWithExt, "%s.bmp", mpTexList[i]->TextureName);
                Uint32 checksum = GetChecksumToReplace(i);
                ReplaceTexture(checksum, GetSkinToneFileName(FileNameWithExt));
                mpOldList[i] = mpTexList[i];

                if (i == TEXPART_CHEST)
                {
                    Uint32 checksum = FindUniqueTexture("_pelvis", "_thigh", 0);
                    sprintf(FileNameWithExt, "%s.bmp", mpTexList[TEXPART_CHEST]->TextureName);
                    ReplaceTexture(checksum, GetSkinToneFileName(FileNameWithExt));
                    if (mpTexList[TEXPART_CHEST]->TextureName[SKIN_TONE_DIGIT] == '0')
                    {
                        RememberPalette(TEXPART_SHOE, checksum);
                    }
                    else
                    {
                        if (mpPaletteBuffer[TEXPART_SHOE] != 0)
                        {
                            Mem_Delete(mpPaletteBuffer[TEXPART_SHOE]);
                        }
                        mpPaletteBuffer[TEXPART_SHOE] = 0;
                    }
                }

                if (mpTexList[i]->TextureName[SKIN_TONE_DIGIT] == '0')
                {
                    RememberPalette(i, ReplacedTexture);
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
    if (pTexture == 0)
        return;

    Sint32 X = pTexture->x;
    Sint32 Y = pTexture->y;
    Sint32 ClutX = Pal256X;
    Sint32 ClutY = Pal256Y + pTexture->pPalette->slot;
    DownloadBMP(pBuf, X, Y, ClutX, ClutY);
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
 * then records whether the whole set has finished loading. The slot of the
 * shoes stands for the chest texture on the pelvis, as in SpoolTextures.
 */
void MySkater::ProcessSpoolerEntry(void)
{
    if (mSpoolSetDone)
        return;
    for (Sint32 i = 0; i < mSpoolerEntryCount; i++)
    {
        _SpoolerEntry *pEntry = &mSpoolerEntryList[i];
        if (Spooler::SpoolMgr->IsFileLoaded(pEntry->spoolID))
        {
            char *theData = (char *)Spooler::SpoolMgr->GetFile(pEntry->spoolID);
            RefreshTexture(pEntry->checksum, theData);
            Mem_Delete(theData);
            if (pEntry->texPart == TEXPART_SHOE)
            {
                // The texture on the pelvis gets the color of the chest.
                RememberPalette(TEXPART_CHEST, pEntry->checksum);
            }
            else if (mpTexList[pEntry->texPart]->TextureName[SKIN_TONE_DIGIT] == '0')
            {
                RememberPalette(pEntry->texPart, ReplacedTexture);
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
    pPSH = 0;
    for (Sint32 i = 0; i < mNumTextures; i++)
    {
        delete mppTextures[i];
        mppTextures[i] = 0;
    }
    mNumTextures = 0;
    Mem_Delete(mppTextures);
    mppTextures = 0;
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        if (mpPaletteBuffer[i] != 0)
        {
            Mem_Delete(mpPaletteBuffer[i]);
            mpPaletteBuffer[i] = 0;
        }
    }
}

/**
 * Frees the source region and the build region's models, textures and data,
 * then the PSH buffer, texture info entries and palette buffers.
 */
void MySkater::Free(void)
{
    ClearRegion(mSourceRegion, 1, 0);
    PSXRegion[mSourceRegion].Filename[0] = 0;
    SModel **ppModels = PSXRegion[mBuildRegion].ppModels - 1;
    SModel **ppBuildModels = PSXRegion[mBuildRegion].ppModels;
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
    {
        Mem_Delete(*ppBuildModels);
        *ppBuildModels++ = 0;
    }
    Mem_Delete(ppModels);
    if (PSXRegion[mBuildRegion].Usable != RegionAnimationsOnly)
        DecrementTextureUsage(mBuildRegion);
    Mem_Delete(PSXRegion[mBuildRegion].pPSX);
    PSXRegion[mBuildRegion].Filename[0] = 0;
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    mFree = 1;
    Free2();
}

/**
 * Finds the first or the last texture in one of the lists of the
 * specification whose geometry is the body group's selected part. Prints a
 * message when no specification matches.
 *
 * @param pCurrSpec First texture specification to inspect.
 * @param bodyGroup Body-part group matched against the specification.
 * @param index Texture-list slot within the specification.
 * @param lastTexture Nonzero to return the final entry in the list.
 * @return Texture, null when the part has no such list, or the first texture
 *         of the first specification when none matches.
 */
_SCreateTexList *MySkater::GetFirstTexture(
    CCreateTexSpec *pCurrSpec, Sint32 bodyGroup, Sint32 index, Sint32 lastTexture)
{
    _SCreateTexList *pTexList = pCurrSpec->GetTextureList(index);
    while (*pCurrSpec->GetGeometryName() != 0)
    {
        if (strcmp(pCurrSpec->GetGeometryName(), GetGroupName(bodyGroup)) == 0)
        {
            pTexList = pCurrSpec->GetTextureList(index);
            if (pTexList == 0)
                return 0;
            if (lastTexture)
            {
                _SCreateTexList *pNextList = pTexList + 1;
                while (pNextList->TextureName != 0)
                {
                    pTexList = pNextList;
                    pNextList++;
                }
            }
            return pTexList;
        }
        pCurrSpec++;
    }
    printf("No geometry defined for %s\n", GetGroupName(bodyGroup));
    return pTexList;
}

/**
 * Chooses the first texture for each slot of a body group.
 *
 * @param bodyGroup Body-part group whose textures are chosen.
 */
void MySkater::UpdateGeometry(Sint32 bodyGroup)
{
    if (bodyGroup == GROUP_HEAD)
    {
        mpTexList[TEXPART_FACE] = GetFirstTexture(HeadSpec, GROUP_HEAD, 0, 0);
        mpTexList[TEXPART_CAP] = GetFirstTexture(HeadSpec, GROUP_HEAD, 1, 0);
    }
    else if (bodyGroup == GROUP_TORSO)
    {
        mpTexList[TEXPART_CHEST] = GetFirstTexture(UpperBodySpec, GROUP_TORSO, 0, 0);
        mpTexList[TEXPART_BICEP] = GetFirstTexture(UpperBodySpec, GROUP_TORSO, 1, 0);
        mpTexList[TEXPART_FOREARM] = GetFirstTexture(UpperBodySpec, GROUP_TORSO, 2, 0);
        mpTexList[TEXPART_HAND] = GetFirstTexture(UpperBodySpec, GROUP_TORSO, 3, 0);
    }
    else if (bodyGroup == GROUP_LEGS)
    {
        mpTexList[TEXPART_THIGH] = GetFirstTexture(LowerBodySpec, GROUP_LEGS, 0, 0);
        mpTexList[TEXPART_SHIN] = GetFirstTexture(LowerBodySpec, GROUP_LEGS, 1, 0);
        mpTexList[TEXPART_SHOE] = GetFirstTexture(LowerBodySpec, GROUP_LEGS, 2, 0);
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
    case GROUP_HEAD:
        for (pCurrSpec = HeadSpec; *pCurrSpec->GetGeometryName() != 0; pCurrSpec++)
        {
            if (strcmp(pCurrSpec->GetGeometryName(), GetGroupName(bodyGroup)) == 0)
            {
                mDesiredHSV[TEXPART_FACE].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[TEXPART_CAP].h = pCurrSpec->GetDefaultHue();
            }
        }
        break;
    case GROUP_TORSO:
        for (pCurrSpec = UpperBodySpec; *pCurrSpec->GetGeometryName() != 0; pCurrSpec++)
        {
            if (strcmp(pCurrSpec->GetGeometryName(), GetGroupName(bodyGroup)) == 0)
            {
                mDesiredHSV[TEXPART_CHEST].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[TEXPART_BICEP].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[TEXPART_FOREARM].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[TEXPART_HAND].h = pCurrSpec->GetDefaultHue();
            }
        }
        break;
    case GROUP_LEGS:
        for (pCurrSpec = LowerBodySpec; *pCurrSpec->GetGeometryName() != 0; pCurrSpec++)
        {
            if (strcmp(pCurrSpec->GetGeometryName(), GetGroupName(bodyGroup)) == 0)
            {
                mDesiredHSV[TEXPART_THIGH].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[TEXPART_SHIN].h = pCurrSpec->GetDefaultHue();
                mDesiredHSV[TEXPART_SHOE].h = pCurrSpec->GetDefaultHue();
            }
        }
        break;
    }
}

/**
 * Steps a body group's selected part forwards or backwards, wrapping round,
 * then chooses its first textures and default hues, takes the skin tone from
 * a new head's face texture, lets the arms follow the color of the chest
 * again, and flags a rebuild.
 *
 * @param bodyGroup Body-part group whose geometry selection is cycled.
 * @param forwards Nonzero to advance; zero to rewind.
 */
void MySkater::NextGeometry(Sint32 bodyGroup, Sint32 forwards)
{
    if (forwards)
    {
        mSelectedPart[bodyGroup]++;
        if (mSelectedPart[bodyGroup] >= Group[bodyGroup].Num)
        {
            mSelectedPart[bodyGroup] = 0;
        }
    }
    else
    {
        mSelectedPart[bodyGroup]--;
        if (mSelectedPart[bodyGroup] < 0)
        {
            mSelectedPart[bodyGroup] = Group[bodyGroup].Num - 1;
        }
    }
    UpdateGeometry(bodyGroup);
    UpdateDefaultHue(bodyGroup);
    if (bodyGroup == GROUP_HEAD)
    {
        Sint32 oldSkinTone = mSelectedSkinTone;
        mSelectedSkinTone = mpTexList[TEXPART_FACE]->TextureName[SKIN_TONE_DIGIT] - '1';
        if (oldSkinTone != mSelectedSkinTone)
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
    case TEXPART_FACE:
        pSpec = HeadSpec;
        bodyGroup = GROUP_HEAD;
        index = 0;
        break;
    case TEXPART_CAP:
        pSpec = HeadSpec;
        bodyGroup = GROUP_HEAD;
        index = 1;
        break;
    case TEXPART_CHEST:
        pSpec = UpperBodySpec;
        bodyGroup = GROUP_TORSO;
        index = 0;
        break;
    case TEXPART_BICEP:
        pSpec = UpperBodySpec;
        bodyGroup = GROUP_TORSO;
        index = 1;
        break;
    case TEXPART_FOREARM:
        pSpec = UpperBodySpec;
        bodyGroup = GROUP_TORSO;
        index = 2;
        break;
    case TEXPART_THIGH:
        pSpec = LowerBodySpec;
        bodyGroup = GROUP_LEGS;
        index = 0;
        break;
    case TEXPART_SHIN:
        pSpec = LowerBodySpec;
        bodyGroup = GROUP_LEGS;
        index = 1;
        break;
    case TEXPART_SHOE:
        pSpec = LowerBodySpec;
        bodyGroup = GROUP_LEGS;
        index = 2;
        break;
    }

    if (forwards)
    {
        if (texPart == TEXPART_FACE)
        {
            NextFace(pSpec, forwards);
        }
        else
        {
            mpTexList[texPart]++;
            if (mpTexList[texPart]->TextureName == 0)
            {
                mpTexList[texPart] = GetFirstTexture(pSpec, bodyGroup, index, 0);
            }
        }
    }
    else
    {
        if (texPart == TEXPART_FACE)
        {
            NextFace(pSpec, forwards);
        }
        else if (mpTexList[texPart] == GetFirstTexture(pSpec, bodyGroup, index, 0))
        {
            mpTexList[texPart] = GetFirstTexture(pSpec, bodyGroup, index, 1);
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
    strcpy(oldSubDir, FileIO_GetSubDir());
    FileIO_SetSubDir("skatedit\\");

    // A best guess: the slot of the face is kept in a variable, as in NextTexture.
    Sint32 texPart = TEXPART_FACE;
    while (1)
    {
        if (forwards)
        {
            mSelectedSkinTone++;
        }
        else
        {
            mSelectedSkinTone--;
        }

        if (mSelectedSkinTone < 0 || mSelectedSkinTone >= MAX_SKIN_TONE)
        {
            if (forwards)
            {
                mpTexList[texPart]++;
                if (mpTexList[texPart]->TextureName == 0)
                {
                    mpTexList[texPart] = GetFirstTexture(pSpec, GROUP_HEAD, 0, 0);
                }
                mSelectedSkinTone = mpTexList[texPart]->TextureName[SKIN_TONE_DIGIT] - '1';
                break;
            }

            if (mpTexList[texPart] == GetFirstTexture(pSpec, GROUP_HEAD, 0, 0))
            {
                mpTexList[texPart] = GetFirstTexture(pSpec, GROUP_HEAD, 0, 1);
            }
            else
            {
                mpTexList[texPart]--;
            }
            mSelectedSkinTone = MAX_SKIN_TONE;
        }
        else
        {
            char textureName[32];
            sprintf(textureName, "%s.bmp", mpTexList[texPart]->TextureName);
            textureName[SKIN_TONE_DIGIT] = mSelectedSkinTone + '1';
            if (FileIO_Exists(textureName))
            {
                break;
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
    for (Sint32 i = 0; i < NumParts; i++)
    {
        SModel *pModel = *ppModels++;
        pModel->Flags |= MODELFLAGS_INVISIBLE;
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
    SPSXRegion *pRegion = &PSXRegion[mSourceRegion];
    Sint32 Parts = pRegion->NumParts;
    SModel **ppModels = pRegion->ppModels;
    char buf[32];
    sprintf(buf, "%s_", p1);
    for (Sint32 i = 0; i < Parts; i++)
    {
        SModel *pModel = *ppModels++;
        char *s1 = strstr(Part[i].pName, buf);
        char *s2 = strstr(Part[i].pName, p2);
        if (s1 != 0 && s2 != 0 && Part[i].pName == s1)
        {
            pModel->Flags &= ~MODELFLAGS_INVISIBLE;
        }
    }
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
 * Shows every torso model belonging to the selected group.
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
 * Shows every leg model belonging to the selected group.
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
 * @return Corresponding source-model index, or NotFound.
 */
Sint32 MySkater::GetSourceIndex(Sint32 buildIndex)
{
    for (Sint32 sourceIndex = 0; sourceIndex < mModelRegionPartCount; sourceIndex++)
    {
        if (mStitchDatabase[sourceIndex].buildIndex == buildIndex)
        {
            return sourceIndex;
        }
    }
    return NotFound;
}

/**
 * For each source part, stores the number of stitch vertices in the
 * parts before it as initialSourceStitch and sets its build index
 * to NotFound.
 */
void MySkater::GetInternalStitches(void)
{
    Sint32 stitchCount = 0;
    for (Sint32 i = 0; i < PSXRegion[mSourceRegion].NumParts; i++)
    {
        SModel *pModel = PSXRegion[mSourceRegion].ppModels[i];
        mStitchDatabase[i].initialSourceStitch = stitchCount;
        mStitchDatabase[i].buildIndex = NotFound;
        stitchCount += Create_CountStitches(pModel);
    }
}

/**
 * Numbers the stitches of the built skater anew.
 *
 * A vertex with VERTEXFLAGS_GHOST is not a point of its own: its vx holds the
 * number of a stitch of another part, times eight. The parts of the built
 * skater have other places than in the source, so those numbers move by the
 * difference between where the stitches of that part start.
 */
void MySkater::PatchInternalStitches(void)
{
    Sint32 stitchCount = 0;
    for (Sint32 i = 0; i < PSXRegion[mBuildRegion].NumParts; i++)
    {
        Sint32 sourceIndex = GetSourceIndex(i);
        SModel *pModel = PSXRegion[mSourceRegion].ppModels[sourceIndex];
        mStitchDatabase[sourceIndex].initialBuildStitch = stitchCount;
        stitchCount += Create_CountStitches(pModel);
    }

    for (Sint32 i = 0; i < PSXRegion[mBuildRegion].NumParts; i++)
    {
        if (mStitchDatabase[GetSourceIndex(i)].buildIndex != NotFound)
        {
            SModel *pModel = PSXRegion[mBuildRegion].ppModels[i];
            SVECTOR *pVertex = pModel->Vertices;
            SVECTOR *pNormal = pVertex + pModel->NumVertices;
            Sint32 j;
            for (j = 0; j < pModel->NumVertices; j++)
            {
                if (pVertex->pad & VERTEXFLAGS_GHOST)
                {
                    Sint32 stitchedVertexIndex = pVertex->vx >> Vertex_StitchShift;
                    Sint32 stitchedPartIndex = 0;
                    for (Sint32 k = 0; k < PSXRegion[mSourceRegion].NumParts; k++)
                    {
                        if (mStitchDatabase[stitchedPartIndex].buildIndex != NotFound &&
                            stitchedVertexIndex < mStitchDatabase[k].initialSourceStitch)
                        {
                            break;
                        }
                        stitchedPartIndex = k;
                    }

                    Sint32 offset =
                        mStitchDatabase[stitchedPartIndex].initialBuildStitch -
                        mStitchDatabase[stitchedPartIndex].initialSourceStitch;
                    pVertex->vx += offset << Vertex_StitchShift;
                    pNormal->vx += offset << Vertex_StitchShift;
                }
                pVertex++;
                pNormal++;
            }
        }
    }
}

/**
 * Joins two vertices of the built skater.
 *
 * The first becomes a stitch, and the second takes its place from the number of
 * that stitch. Stitches are numbered over all parts, so the numbers of those
 * after the new one go up by one, unless the vertex was a stitch before.
 *
 * @param pNewStitchVertex  Vertex that becomes a stitch.
 * @param pNewGhostVertex  Vertex that takes its place from the stitch.
 * @param pNewStitchNormal  Normal of the stitch.
 * @param pNewGhostNormal  Normal of the vertex that takes its place from the stitch.
 * @return Number of the stitch.
 */
Sint32 MySkater::InsertStitch(SVECTOR *pNewStitchVertex, SVECTOR *pNewGhostVertex,
                           SVECTOR *pNewStitchNormal, SVECTOR *pNewGhostNormal)
{
    Sint32 stitchIndex = 0;
    Sint32 found = 0;
    SModel **ppModels = PSXRegion[mBuildRegion].ppModels;
    for (Sint32 n = 0; n < CREATE_PARTS; n++)
    {
        SModel *pModel = ppModels[n];
        SVECTOR *pVertex = pModel->Vertices;
        SVECTOR *pNormal = pVertex + pModel->NumVertices;
        Sint32 j;
        for (j = 0; j < pModel->NumVertices; j++)
        {
            if (pVertex == pNewStitchVertex)
            {
                found = 1;
            }
            if (pVertex->pad & VERTEXFLAGS_STITCH)
            {
                if (!found)
                    stitchIndex++;
            }
            else if (pVertex->pad & VERTEXFLAGS_GHOST)
            {
                if ((pVertex->vx >> Vertex_StitchShift) >= stitchIndex &&
                    !(pNewStitchVertex->pad & VERTEXFLAGS_STITCH))
                {
                    pVertex->vx += 1 << Vertex_StitchShift;
                    pNormal->vx += 1 << Vertex_StitchShift;
                }
            }
            pVertex++;
            pNormal++;
        }
    }

    pNewStitchVertex->pad |= VERTEXFLAGS_STITCH;
    pNewGhostVertex->vx = stitchIndex << Vertex_StitchShift;
    pNewGhostVertex->vy = 0;
    pNewGhostVertex->vz = 0;
    pNewGhostVertex->pad |= VERTEXFLAGS_GHOST;

    pNewStitchNormal->pad |= VERTEXFLAGS_STITCH;
    pNewGhostNormal->vx = stitchIndex << Vertex_StitchShift;
    pNewGhostNormal->vy = 0;
    pNewGhostNormal->vz = 0;
    pNewGhostNormal->pad |= VERTEXFLAGS_GHOST;

    return stitchIndex;
}

/**
 * Joins two parts of the built skater wherever a vertex of one is less than
 * CLOSE_ENOUGH away from one of the other on each axis. The places are compared in
 * the source parts, in the pose that a skater has.
 *
 * @param mySuper  Skater whose pose is used.
 * @param partIndexA  Place of the first part in the built skater.
 * @param partIndexB  Place of the second part in the built skater.
 */
void MySkater::CreateManualStitches(CSuper *mySuper, Sint32 partIndexA,
                                    Sint32 partIndexB)
{
    SMatrix *pTestTransform = Decomp_GetAnimTransform(mySuper);

    SModel *pBuildModelJ = PSXRegion[mBuildRegion].ppModels[partIndexA];
    SModel *pBuildModelK = PSXRegion[mBuildRegion].ppModels[partIndexB];
    SModel *pCreateModelJ = PSXRegion[mSourceRegion].ppModels[GetSourceIndex(partIndexA)];
    SModel *pCreateModelK = PSXRegion[mSourceRegion].ppModels[GetSourceIndex(partIndexB)];

    SVECTOR *pVertexBuildJ = pBuildModelJ->Vertices;
    SVECTOR *pVertexCreateJ = pCreateModelJ->Vertices;
    SVECTOR *pVertexNormalBuildJ = pVertexBuildJ + pBuildModelJ->NumVertices;

    for (Sint32 j = 0; j < pCreateModelJ->NumVertices; j++)
    {
        SVECTOR *pVertexBuildK = pBuildModelK->Vertices;
        SVECTOR *pVertexCreateK = pCreateModelK->Vertices;
        SVECTOR *pVertexNormalBuildK = pVertexBuildK + pBuildModelK->NumVertices;

        for (Sint32 k = 0; k < pCreateModelK->NumVertices; k++)
        {
            VECTOR xformedVertJ;
            VECTOR xformedVertK;
            long flag;

            M3dAsm_NewSetRotTransMatrix(&pTestTransform[GetSourceIndex(partIndexA)]);
            RotTrans(pVertexCreateJ, &xformedVertJ, &flag);
            M3dAsm_NewSetRotTransMatrix(&pTestTransform[GetSourceIndex(partIndexB)]);
            RotTrans(pVertexCreateK, &xformedVertK, &flag);

            if (abs(xformedVertJ.vx - xformedVertK.vx) < CLOSE_ENOUGH &&
                abs(xformedVertJ.vy - xformedVertK.vy) < CLOSE_ENOUGH &&
                abs(xformedVertJ.vz - xformedVertK.vz) < CLOSE_ENOUGH)
            {
                InsertStitch(pVertexBuildJ, pVertexBuildK,
                             pVertexNormalBuildJ, pVertexNormalBuildK);
            }

            pVertexCreateK++;
            pVertexBuildK++;
            pVertexNormalBuildK++;
        }

        pVertexCreateJ++;
        pVertexBuildJ++;
        pVertexNormalBuildJ++;
    }
}

/**
 * Decrements the usage count of each recorded build texture, then
 * clears the recorded count.
 */
void MySkater::DecrementBuildTextures(void)
{
    for (Sint32 i = 0; i < mChecksumCount; i++)
    {
        mpChecksumTexture[i]->Usage--;
    }
    mChecksumCount = 0;
}

/**
 * Lists the textures that the models of the built skater use, finds each in
 * the source region's texture table and adds one to its usage count.
 */
void MySkater::IncrementTextureUsage(void)
{
    SModel **ppModels = PSXRegion[mBuildRegion].ppModels;
    Uint32 *pPSX = PSXRegion[mSourceRegion].pPSX;
    Uint32 NumModels = PSXFile_ModelCount(PSXRegion[mSourceRegion].ppModels);
    Uint32 *ChecksumTable = Spool_SkipPackets(pPSX);
    ChecksumTable += NumModels + 1;
    Uint32 NumChecksums = ChecksumTable[-1];
    Texture **textures = (Texture **)ChecksumTable;

    mChecksumCount = 0;
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
    {
        SModel *pModel = *ppModels++;
        BuildChecksumList(pModel, mChecksumList, &mChecksumCount);
    }

    for (Sint32 i = 0; i < mChecksumCount; i++)
    {
        for (Sint32 j = 0; j < NumChecksums; j++)
        {
            if (mChecksumList[i] == textures[j]->Checksum)
            {
                mpChecksumTexture[i] = textures[j];
                textures[j]->Usage++;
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
 * @param checksum  Texture checksum, or ReplacedTexture to use GetChecksumToReplace(texPart).
 */
void MySkater::RememberPalette(Sint32 texPart, Uint32 checksum)
{
    Uint32 textureChecksum;
    if (checksum == ReplacedTexture)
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
            S_Pal *pPalette = Spool_FindTextureEntry(textureChecksum)->pPalette;
            paletteChecksum = pPalette->Checksum;
        }
    }
    mpPal[texPart] = Pal_FindPaletteEntry(paletteChecksum);
    if (mpPaletteBuffer[texPart] != 0)
    {
        Mem_Delete(mpPaletteBuffer[texPart]);
    }
    mpPaletteBuffer[texPart] = (HSV_VALUE *)Mem_New(Palette256ColorCount * sizeof(HSV_VALUE), SMALLHEAP, 1);
    Create_RememberPalette(mpPal[texPart], mpPaletteBuffer[texPart]);
    UpdatePalette(texPart);
}

/**
 * Adjusts the slot's desired HSV from pad 0 (Square/Circle hue,
 * L1/R1 saturation, L2/R2 value), clamps it, and applies it to the
 * slot's palette. The color of the chest is copied to the slot of the
 * shoes, which stands for the pelvis, and, while they still inherit it,
 * to the bicep and the forearm; the color of the bicep is copied to the
 * forearm while that inherits. Pressing an adjustment button on the
 * bicep stops both inheriting. On the forearm it stops nothing, so the
 * forearm loses its own color with the next change of the chest: a mistake
 * of the original.
 *
 * @param texPart Texture-part slot whose HSV transform is applied.
 */
void MySkater::UpdatePalette(Sint32 texPart)
{
    if (texPart == TEXPART_BICEP &&
        (Pad[0].Square.Pressed || Pad[0].Circle.Pressed ||
         Pad[0].LeftOne.Pressed || Pad[0].RightOne.Pressed ||
         Pad[0].LeftTwo.Pressed || Pad[0].RightTwo.Pressed))
    {
        mInheritBicep = 0;
    }
    // The forearm was meant here.
    if (texPart == TEXPART_BICEP &&
        (Pad[0].Square.Pressed || Pad[0].Circle.Pressed ||
         Pad[0].LeftOne.Pressed || Pad[0].RightOne.Pressed ||
         Pad[0].LeftTwo.Pressed || Pad[0].RightTwo.Pressed))
    {
        mInheritForearm = 0;
    }

    if (Pad[0].Square.Pressed)
        mDesiredHSV[texPart].h -= HUE_STEP;
    if (Pad[0].Circle.Pressed)
        mDesiredHSV[texPart].h += HUE_STEP;
    if (mDesiredHSV[texPart].h < 0)
        mDesiredHSV[texPart].h += HUE_CIRCLE;
    if (mDesiredHSV[texPart].h >= HUE_CIRCLE)
        mDesiredHSV[texPart].h -= HUE_CIRCLE;

    if (Pad[0].LeftOne.Pressed && mDesiredHSV[texPart].s > 0)
        mDesiredHSV[texPart].s -= SATURATION_STEP;
    if (Pad[0].RightOne.Pressed && mDesiredHSV[texPart].s < SATURATION_MAX)
        mDesiredHSV[texPart].s += SATURATION_STEP;
    if (Pad[0].LeftTwo.Pressed && mDesiredHSV[texPart].v > 0)
        mDesiredHSV[texPart].v -= VALUE_STEP;
    if (Pad[0].RightTwo.Pressed && mDesiredHSV[texPart].v < 255)
        mDesiredHSV[texPart].v += VALUE_STEP;

    if (mDesiredHSV[texPart].s < SATURATION_MIN)
        mDesiredHSV[texPart].s = SATURATION_MIN;
    if (mDesiredHSV[texPart].s > SATURATION_MAX)
        mDesiredHSV[texPart].s = SATURATION_MAX;
    if (mDesiredHSV[texPart].v < VALUE_MIN)
        mDesiredHSV[texPart].v = VALUE_MIN;
    if (mDesiredHSV[texPart].v > VALUE_MAX)
        mDesiredHSV[texPart].v = VALUE_MAX;

    HSV_VALUE *pPaletteBuffer = mpPaletteBuffer[texPart];
    Create_UpdatePalette(mpPal[texPart], pPaletteBuffer, mDesiredHSV[texPart].h,
                         mDesiredHSV[texPart].s, mDesiredHSV[texPart].v);

    if (texPart == TEXPART_CHEST)
    {
        mDesiredHSV[TEXPART_SHOE] = mDesiredHSV[TEXPART_CHEST];
        HSV_VALUE *pPaletteBuffer = mpPaletteBuffer[TEXPART_SHOE];
        if (pPaletteBuffer != 0)
        {
            Create_UpdatePalette(mpPal[TEXPART_SHOE], pPaletteBuffer, mDesiredHSV[TEXPART_SHOE].h,
                                 mDesiredHSV[TEXPART_SHOE].s, mDesiredHSV[TEXPART_SHOE].v);
        }

        if (mInheritBicep)
        {
            mDesiredHSV[TEXPART_BICEP] = mDesiredHSV[TEXPART_CHEST];
            pPaletteBuffer = mpPaletteBuffer[TEXPART_BICEP];
            if (pPaletteBuffer != 0)
            {
                Create_UpdatePalette(mpPal[TEXPART_BICEP], pPaletteBuffer, mDesiredHSV[TEXPART_BICEP].h,
                                     mDesiredHSV[TEXPART_BICEP].s, mDesiredHSV[TEXPART_BICEP].v);
            }
        }

        if (mInheritForearm)
        {
            mDesiredHSV[TEXPART_FOREARM] = mDesiredHSV[TEXPART_CHEST];
            pPaletteBuffer = mpPaletteBuffer[TEXPART_FOREARM];
            if (pPaletteBuffer != 0)
            {
                Create_UpdatePalette(mpPal[TEXPART_FOREARM], pPaletteBuffer, mDesiredHSV[TEXPART_FOREARM].h,
                                     mDesiredHSV[TEXPART_FOREARM].s, mDesiredHSV[TEXPART_FOREARM].v);
            }
        }
    }
    else if (texPart == TEXPART_BICEP && mInheritForearm)
    {
        mDesiredHSV[TEXPART_FOREARM] = mDesiredHSV[TEXPART_BICEP];
        HSV_VALUE *pPaletteBuffer = mpPaletteBuffer[TEXPART_FOREARM];
        if (pPaletteBuffer != 0)
        {
            Create_UpdatePalette(mpPal[TEXPART_FOREARM], pPaletteBuffer, mDesiredHSV[TEXPART_FOREARM].h,
                                 mDesiredHSV[TEXPART_FOREARM].s, mDesiredHSV[TEXPART_FOREARM].v);
        }
    }
}

/**
 * Gives a skater the animation order of the built one.
 *
 * @param pBuildSkater  Skater whose animation order is set.
 */
void MySkater::PatchAnimationOrder(CSuper *pBuildSkater)
{
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
    {
        pBuildSkater->SetAnimOrder(i, mAnimOrder[i]);
    }
}

/**
 * Build the create-a-skater preview actors, fonts, part menu, and prompts.
 */
CharacterEditor::CharacterEditor()
    : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mpSkater = &sMySkater;

    mpBuildSkater = new CSuper();
    mpBuildSkater->mpLight = &Skater_CreateLight;
    mpBuildSkater->mPos.vx = 150 * ONE;

    mpSourceSkater = new CSuper();
    mpSourceSkater->mpLight = &Skater_CreateLight;
    mpSourceSkater->mPos.vx = 0;

    Create_InitSystem();
    sprintf(mpSkater->mAnimName, "anims_cs");

    mBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);

    mpSkater->Init(mpSkater->mAnimName);

    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        mpSkater->mpOldList[i] = 0;
    }
    mpSkater->mInheritBicep = 1;
    mpSkater->mInheritForearm = 1;

    mpBuildSkater->InitItem(mpSkater->mAnimName);
    mpSourceSkater->InitItem("sk2def");
    mpBuildSkater->SetAnimSpeed(CSuper::AnimationFrameUnit);
    TimeScale = NormalTimeScale;
    mpBuildSkater->CycleAnim(0, 1);

    for (Sint32 i = 0; i < NUM_BODY_GROUPS; i++)
    {
        Group[i].Num = Create_CountString(Group[i].pSearch, mpSkater->mSourceRegion);
    }

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = -50;
    MikeCamera[0].Position.vz = -300;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    mFont1 = *FontManager::GetFont("s2font1.fnt");
    mFont1.JustX = JUST_LEFT;
    mFont1.JustY = JUST_BASELINE;
    mFont1.R = 128;
    mFont1.G = 128;
    mFont1.B = 128;
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = NormalTextScale;

    mFont2 = *FontManager::GetFont("s2skata2.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;
    mFont2.SpaceY = 0;
    mFont2.Scale = NormalTextScale;

    mFont3 = *FontManager::GetFont("s2font2.fnt");
    mFont3.JustX = JUST_LEFT;
    mFont3.JustY = JUST_BASELINE;
    mFont3.R = 128;
    mFont3.G = 128;
    mFont3.B = 128;
    mFont3.Shadow = false;
    mFont3.SpaceX = 0;

    mMenu = new VerticalMenu2(60, 47, 96, 144, 0, 0, 3);

    mProps = new TextMenuProperties;
    mProps->TheFont = *FontManager::GetFont("s2menu1.fnt");
    mProps->TheFont.JustX = JUST_RIGHT;
    mProps->TheFont.JustY = JUST_BASELINE;
    mProps->TheFont.R = 255;
    mProps->TheFont.G = 96;
    mProps->TheFont.B = 32;
    mProps->TheFont.Shadow = false;
    mProps->TheFont.SpaceX = 0;
    mProps->BigScale = NormalTextScale;
    mProps->NormalScale = NormalTextScale;

    mItem[MenuHead] = new TextMenuItem(MenuHead, "Head", *mProps);
    mItem[MenuFace] = new TextMenuItem(MenuFace, " face", *mProps);
    mItem[MenuCap] = new TextMenuItem(MenuCap, " cap", *mProps);
    mItem[MenuUpper] = new TextMenuItem(MenuUpper, "Upper", *mProps);
    mItem[MenuChest] = new TextMenuItem(MenuChest, " chest", *mProps);
    mItem[MenuBicep] = new TextMenuItem(MenuBicep, " bicep", *mProps);
    mItem[MenuForearm] = new TextMenuItem(MenuForearm, " forearm", *mProps);
    mItem[MenuLower] = new TextMenuItem(MenuLower, "Lower", *mProps);
    mItem[MenuThigh] = new TextMenuItem(MenuThigh, " thigh", *mProps);
    mItem[MenuShin] = new TextMenuItem(MenuShin, " shin", *mProps);
    mItem[MenuShoe] = new TextMenuItem(MenuShoe, " shoe", *mProps);

    for (Sint32 i = 0; i < MenuLineCount; i++)
    {
        mMenu->addItem(mItem[i]);
    }

    mMenu->activate();

    for (Sint32 i = 0; i < MenuLineCount; i++)
    {
        mItem[i]->setXY(mItem[i]->X, 47 + i * 13);
    }

    ScreenElement *pElement;
    pElement = new TextScreenElement(Stats[CreatedSkater].Name, &mFont1, 66, 33, StartAtHome, StartAtHome);
    addItem(pElement);
    pElement = new SpriteScreenElement("s2crskw1.bmp", 50, 17, -256, StartAtHome, JUST_TOP, JUST_LEFT);
    addItem(pElement);

    pElement = new PromptScreenElement("s2prmpt4.bmp", "select", &mFont3, 63, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt5.bmp", "change", &mFont3, 174, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt1.bmp", "accept", &mFont3, 276, PromptY, StartAtHome, HiddenPromptY);
    addItem(pElement);
    pElement = new PromptScreenElement("s2prmpt2.bmp", "back", &mFont3, 382, PromptY, StartAtHome, HiddenPromptY);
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

    for (Sint32 i = 0; i < MenuLineCount; i++)
    {
        delete mItem[i];
    }
}

/**
 * Per-frame update for the create-a-skater editor: run the build skater's
 * body AI, spin the model with L1/R1, rebuild geometry, step the highlighted
 * choice with left and right, and refresh the selected palette. X would step
 * forward too, but handlePress leaves the editor first.
 */
void CharacterEditor::update(void)
{
    static SVECTOR RotAngle;

    mpBuildSkater->InterleaveAI();

    if (Pad[0].LeftOne.Pressed)
        mpBuildSkater->mAngles.vy += TurnStep;
    if (Pad[0].RightOne.Pressed)
        mpBuildSkater->mAngles.vy -= TurnStep;

    mpSkater->Rebuild(mpSourceSkater, mpBuildSkater, 0);
    mpSkater->PatchAnimationOrder(mpBuildSkater);

    Sint32 prev = 0;
    Sint32 next = 0;
    if (Pad[0].Left.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        Pad[0].Left.Triggered = 0;
        prev = 1;
    }
    if (Pad[0].Right.Triggered || Pad[0].X.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        next = 1;
        Pad[0].Right.Triggered = 0;
        Pad[0].X.Triggered = 0;
    }
    mpSkater->mSkinToneChanged = 0;

    if (prev || next)
    {
        switch (mMenu->getHighlighted())
        {
        case MenuHead:
            mpSkater->NextGeometry(GROUP_HEAD, next);
            break;
        case MenuFace:
            mpSkater->NextTexture(TEXPART_FACE, next);
            break;
        case MenuCap:
            if (mpSkater->mpTexList[TEXPART_CAP] != 0)
            {
                mpSkater->NextTexture(TEXPART_CAP, next);
            }
            break;
        case MenuUpper:
            mpSkater->NextGeometry(GROUP_TORSO, next);
            break;
        case MenuChest:
            mpSkater->NextTexture(TEXPART_CHEST, next);
            break;
        case MenuBicep:
            mpSkater->NextTexture(TEXPART_BICEP, next);
            break;
        case MenuForearm:
            if (mpSkater->mpTexList[TEXPART_FOREARM] != 0)
            {
                mpSkater->NextTexture(TEXPART_FOREARM, next);
            }
            break;
        case MenuLower:
            mpSkater->NextGeometry(GROUP_LEGS, next);
            break;
        case MenuThigh:
            mpSkater->NextTexture(TEXPART_THIGH, next);
            break;
        case MenuShin:
            if (mpSkater->mpTexList[TEXPART_SHIN] != 0)
            {
                mpSkater->NextTexture(TEXPART_SHIN, next);
            }
            break;
        case MenuShoe:
            mpSkater->NextTexture(TEXPART_SHOE, next);
            break;
        default:
            break;
        }
    }

    PaletteSelected = NoPalette;
    switch (mMenu->getHighlighted())
    {
    case MenuHead:
    case MenuFace:
        PaletteSelected = TEXPART_FACE;
        break;
    case MenuCap:
        PaletteSelected = TEXPART_CAP;
        break;
    case MenuUpper:
    case MenuChest:
        PaletteSelected = TEXPART_CHEST;
        break;
    case MenuBicep:
        PaletteSelected = TEXPART_BICEP;
        break;
    case MenuForearm:
        if (mpSkater->mpTexList[TEXPART_FOREARM] != 0)
        {
            PaletteSelected = TEXPART_FOREARM;
        }
        break;
    case MenuLower:
    case MenuThigh:
        PaletteSelected = TEXPART_THIGH;
        break;
    case MenuShin:
        if (mpSkater->mpTexList[TEXPART_SHIN] != 0)
        {
            PaletteSelected = TEXPART_SHIN;
        }
        break;
    case MenuShoe:
    default:
        break;
    }
    // A mistake of the original: NoPalette looks in front of the list, where a 0 always stands.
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
    mFont2.draw(140, 55, mpSkater->GetFrontEndName(GROUP_HEAD, HeadSpec), 0);
    mFont2.draw(140, 68, mpSkater->mpTexList[TEXPART_FACE]->FrontEndName, 0);
    if (mpSkater->mpTexList[TEXPART_CAP] != 0)
    {
        mFont2.draw(140, 81, mpSkater->mpTexList[TEXPART_CAP]->FrontEndName, 0);
    }

    mFont2.draw(140, 94, mpSkater->GetFrontEndName(GROUP_TORSO, UpperBodySpec), 0);
    mFont2.draw(140, 107, mpSkater->mpTexList[TEXPART_CHEST]->FrontEndName, 0);
    mFont2.draw(140, 120, mpSkater->mpTexList[TEXPART_BICEP]->FrontEndName, 0);
    if (mpSkater->mpTexList[TEXPART_FOREARM] != 0)
    {
        mFont2.draw(140, 133, mpSkater->mpTexList[TEXPART_FOREARM]->FrontEndName, 0);
    }

    mFont2.draw(140, 146, mpSkater->GetFrontEndName(GROUP_LEGS, LowerBodySpec), 0);
    mFont2.draw(140, 159, mpSkater->mpTexList[TEXPART_THIGH]->FrontEndName, 0);
    if (mpSkater->mpTexList[TEXPART_SHIN] != 0)
    {
        mFont2.draw(140, 172, mpSkater->mpTexList[TEXPART_SHIN]->FrontEndName, 0);
    }
    mFont2.draw(140, 185, mpSkater->mpTexList[TEXPART_SHOE]->FrontEndName, 0);

    // The justification is saved and put back, though nothing changes it.
    Sint32 OldJust = mFont2.JustX;
    mFont2.JustX = OldJust;
    mMenu->draw();
    mMenu->processPress(Menu_GetPress());
    mMenu->update();

    M3d_RenderSetup(MikeCamera, pViewport, pDoubleBuffer->OrderingTable);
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
 * @return CREATE_ACCEPTED, CREATE_CANCELED, or CREATE_WAITING while the
 *         player goes on.
 */
Sint32 CharacterEditor::handlePress(void)
{
    if (Pad[0].Up.Triggered || Pad[0].Down.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    }
    if (Pad[0].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        return CREATE_ACCEPTED;
    }
    if (Pad[0].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        return CREATE_CANCELED;
    }
    return CREATE_WAITING;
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
    pSourceSkater->mPos.vx = 100 * ONE;

    MySkater *pMySkater = &sMySkater;
    if (forGame)
    {
        sprintf(pMySkater->mAnimName, "sk2anim");
    }
    else
    {
        sprintf(pMySkater->mAnimName, "anims_cs");
    }

    pMySkater->Init(pMySkater->mAnimName);
    pSourceSkater->InitItem("sk2def");

    // Have every chosen texture loaded again.
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        if (pMySkater->mpTexList[i] != 0)
        {
            pMySkater->mpOldList[i] = 0;
        }
    }

    pMySkater->Rebuild(pSourceSkater, 0, forGame == 0);

    Spool_StripAnim(pMySkater->mSourceRegion);

    // Animations that the front end needs.
    Sint16 FrontEndAnimations[4] = {0, EndOfAnimations, EndOfAnimations, 9999};
    if (forGame)
    {
        ExtraAnims_AddSkatersAnims();
        Spool_StripModel(pMySkater->mBuildRegion, DefaultAnimations);
    }
    else
    {
        Spool_StripModel(pMySkater->mBuildRegion, FrontEndAnimations);
    }
    PSXRegion[pMySkater->mBuildRegion].Usable = RegionAnimationsOnly;

    pMySkater->IncrementTextureUsage();
    ClearRegion(pMySkater->mSourceRegion, 1, 0);
    PSXRegion[pMySkater->mSourceRegion].Filename[0] = 0;

    delete pSourceSkater;
    pMySkater->Free2();

    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
}

/**
 * Builds the created skater for the front end, as Create_InitSkater does when
 * forGame is 0, but keeps the part names, the texture list and the palettes
 * until Create_FreeSkaterFrontEnd.
 *
 * What stands here for the case that forGame is set never runs.
 */
void Create_InitSkaterFrontEnd(void)
{
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();

    Sint32 forGame = 0;

    CSuper *pSourceSkater = new CSuper();
    pSourceSkater->mpLight = &Skater_CreateLight;
    pSourceSkater->mPos.vx = 100 * ONE;

    MySkater *pMySkater = &sMySkater;
    sprintf(pMySkater->mAnimName, "anims_cs");

    pMySkater->Init(pMySkater->mAnimName);
    pSourceSkater->InitItem("sk2def");

    // Have every texture loaded again. Clearing the list once would be enough.
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        if (pMySkater->mpTexList[i] != 0)
        {
            pMySkater->mpOldList[i] = 0;
        }
        pMySkater->mpOldList[i] = 0;
    }
    for (Sint32 i = 0; i < MAX_TEXPART; i++)
    {
        pMySkater->mpOldList[i] = 0;
    }

    pMySkater->Rebuild(pSourceSkater, 0, forGame == 0);

    Spool_StripAnim(pMySkater->mSourceRegion);

    // Animations that the front end needs.
    Sint16 FrontEndAnimations[4] = {0, EndOfAnimations, EndOfAnimations, 9999};
    if (forGame)
    {
        ExtraAnims_AddSkatersAnims();
        Spool_StripModel(pMySkater->mBuildRegion, DefaultAnimations);
    }
    else
    {
        Spool_StripModel(pMySkater->mBuildRegion, FrontEndAnimations);
    }
    PSXRegion[pMySkater->mBuildRegion].Usable = RegionAnimationsOnly;

    pMySkater->IncrementTextureUsage();
    ClearRegion(pMySkater->mSourceRegion, 1, 0);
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
    if (pMySkater->mFree)
        return;

    SModel **ppModels = PSXRegion[pMySkater->mBuildRegion].ppModels - 1;
    SModel **ppBuildModels = PSXRegion[pMySkater->mBuildRegion].ppModels;
    for (Sint32 i = 0; i < CREATE_PARTS; i++)
    {
        Mem_Delete(*ppBuildModels);
        *ppBuildModels++ = 0;
    }
    Mem_Delete(ppModels);
    pMySkater->DecrementBuildTextures();
    PSXRegion[pMySkater->mBuildRegion].pAnimFile = 0;
    PSXRegion[pMySkater->mBuildRegion].pColourPulseData = 0;
    PSXRegion[pMySkater->mBuildRegion].pTexWibData = 0;
    PSXRegion[pMySkater->mBuildRegion].Protected = 0;
    PSXRegion[pMySkater->mBuildRegion].Usable = RegionEmpty;
    PSXRegion[pMySkater->mBuildRegion].pHooks = 0;
    PSXRegion[pMySkater->mBuildRegion].ppModels = 0;
    PSXRegion[pMySkater->mBuildRegion].Filename[0] = 0;
    PSXRegion[pMySkater->mBuildRegion].TexturesInRAM = 0;
    PSXRegion[pMySkater->mBuildRegion].KeepTexturesInRAM = 0;
    PSXRegion[pMySkater->mBuildRegion].WhichHeap = BIGHEAP;
    Mem_Delete(PSXRegion[pMySkater->mBuildRegion].pPSX);
    PSXRegion[pMySkater->mBuildRegion].pPSX = 0;
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    pMySkater->mFree = 1;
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
 * Reports whether a selected character is the created skater.
 *
 * @param selectedSkater Selected character index.
 * @return Nonzero for the created skater.
 */
Sint32 Create_UseSkater(Sint32 selectedSkater)
{
    return selectedSkater == CreatedSkater;
}

/**
 * Run the character editor, including its update/draw loop and
 * the surrounding font, palette, texture, and sky cleanup.  The loop runs
 * until the player accepts or leaves the editor; either way the created
 * skater becomes the selected skater.
 *
 * @return 0 when the player accepted, or MENU_BACK when he went back.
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

    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 press;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();

        press = pEditor->handlePress();
        if (press == CREATE_ACCEPTED)
            break;
        if (press == CREATE_CANCELED)
            break;

        pEditor->update();
        pEditor->draw(0, 0);

        DrawSync(0);
        Pause(1);

        // Show each picture for at least two vertical blanks.
        while (Vblanks < GStartTime + NormalFrameBlanks)
        {
        }

        Db_DisplayDraw();
        PollHost();
    }

    delete pEditor;
    Db_SkyColor = oldSkyColor;

    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();

    SelectedSkater = CreatedSkater;

    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2menu1.fnt");
    FontManager::UnloadFont("s2skata2.fnt");

    if (press == CREATE_CANCELED)
        return MENU_BACK;
    return 0;
}

/**
 * On the first call only, initializes the editor skater from the anims_cs
 * animation file with default geometry, hues, and skin tone, then releases its
 * build and source regions and frees its PSH and texture data.
 */
void Create_InitSystem(void)
{
    if (GFirstTime)
    {
        MySkater *mpSkater = &sMySkater;
        sprintf(mpSkater->mAnimName, "anims_cs");
        mpSkater->Init(mpSkater->mAnimName);
        mpSkater->UpdateGeometry(GROUP_HEAD);
        mpSkater->UpdateGeometry(GROUP_TORSO);
        mpSkater->UpdateGeometry(GROUP_LEGS);
        mpSkater->UpdateDefaultHue(GROUP_HEAD);
        mpSkater->UpdateDefaultHue(GROUP_TORSO);
        mpSkater->UpdateDefaultHue(GROUP_LEGS);
        for (Sint32 i = 0; i < MAX_TEXPART; i++)
        {
            mpSkater->mpOldList[i] = 0;
        }
        mpSkater->mSelectedSkinTone = mpSkater->mpTexList[TEXPART_FACE]->TextureName[SKIN_TONE_DIGIT] - '1';
        mpSkater->mInheritBicep = 1;
        mpSkater->mInheritForearm = 1;
        GFirstTime = 0;
        Mem_Delete(PSXRegion[mpSkater->mBuildRegion].ppModels - 1);
        PSXRegion[mpSkater->mBuildRegion].ppModels = 0;
        ClearRegion(mpSkater->mBuildRegion, 1, 0);
        mpSkater->mBuildRegion = NoRegion;
        ClearRegion(mpSkater->mSourceRegion, 1, 0);
        mpSkater->mSourceRegion = NoRegion;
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
    Spooler::SpoolMgr->Spooool();
    FileIO_SetSubDir(oldSubDir);
}
