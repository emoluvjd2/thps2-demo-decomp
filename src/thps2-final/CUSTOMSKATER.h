// Skaters built by the player.
#ifndef CUSTOMSKATER_INC_H
#define CUSTOMSKATER_INC_H

#include "TYPES.h"
#include "CAREER.h"
#include "CCLASS.h"
#include "CREATE_COLOR.h"
#include "CUSTOMSKATERSPOOLER.h"
#include "SCUSTOMSKATER.h"

struct CSuper;
struct SModel;
struct SPSXRegion;
struct tag_S_Pal;
struct PART_MAP;

/** The parts of the body whose models are chosen as one. */
enum EBodyGroup { BODYGROUP_HEAD, BODYGROUP_TORSO, BODYGROUP_LEGS, BODYGROUP_BOARD, NUM_BODY_GROUPS };

/** The textures of a built skater. */
enum ESkaterTexture { TEXPART_FACE, TEXPART_CAP, TEXPART_CHEST, TEXPART_BICEP, TEXPART_FOREARM, TEXPART_HAND, TEXPART_THIGH, TEXPART_SHIN, TEXPART_SHOE, MAX_TEXPART };

/** The parts that the animations of a skater move, in the order of the game's files sk2anim.psh and anims_fe.psh. */
enum {
    ANIMPART_PELVIS,
    ANIMPART_RIGHT_THIGH,
    ANIMPART_RIGHT_SHOE,
    ANIMPART_RIGHT_SHIN,
    ANIMPART_LEFT_THIGH,
    ANIMPART_LEFT_SHOE,
    ANIMPART_LEFT_SHIN,
    ANIMPART_STOMACH,
    ANIMPART_CHEST,
    ANIMPART_LEFT_HAND,
    ANIMPART_LEFT_FOREARM,
    ANIMPART_LEFT_BICEP,
    ANIMPART_RIGHT_HAND,
    ANIMPART_RIGHT_FOREARM,
    ANIMPART_RIGHT_BICEP,
    ANIMPART_HEAD,
    ANIMPART_BOARD,
    ANIMPART_FRONT_WHEEL,
    ANIMPART_BACK_WHEEL
};

/** The models of a skater. */
enum {
    CREATE_PARTS = 19,
    /** The first models of a built skater; the others have no fixed place. */
    MANUAL_PART_PELVIS = 0,
    MANUAL_PART_STOMACH = 1,
    MANUAL_PART_CHEST = 2,
    MANUAL_PART_HEAD = 3,
    FIRST_LIMB_MODEL = 4
};

/** One model of the parts file. */
struct SCustomSkaterPartInfo
{
    enum { MAX_CHECKSUMS_PER_PART = 5 };

    /** Part of the body it is for. */
    char PartName[16];
    /** Which of its body group's models it belongs to. */
    Sint32 GroupIndex;
    /** Place of the part in the animations, such as ANIMPART_HEAD. */
    Sint32 AnimOrder;
    Sint32 BodyGroup;
    /** Textures on the model. */
    Uint32 Checksums[MAX_CHECKSUMS_PER_PART];
    Sint32 ChecksumCount;
};

/** What the parts file of the built skaters holds. */
class CustomSkaterPartDatabase : public CClass
{
public:
    /** Most models in the parts file. */
    enum { MaxParts = 120 };
    /** Most models that a body group can choose from. */
    enum { MAX_GROUPS_PER_SECTION = 16 };
    /** For a part of the body, a model or a place in the animations that does not exist. */
    enum { NotFound = -1 };

    CustomSkaterPartDatabase(Sint32 checksumOffset, Sint32 smallModel);
    virtual ~CustomSkaterPartDatabase();
    /** Return the place of a named model among those of its body group, or NotFound. */
    Sint32 GetGroupIndex(char *pGroupName, Sint32 bodyGroup);
    void BuildPartNameTable(char *pPSHName);
    void BuildAnimOrderTable(char *pPSHName);
    void BuildTextureUsageTable(SPSXRegion *pRegion);
    /** Add the checksums of a model's textures to a list. */
    void build_checksum_list(SPSXRegion *pRegion, SModel *pModel, Uint32 *pChecksumList, Sint32 *pChecksumCount);

    SCustomSkaterPartInfo mPartInfoList[MaxParts];
    Sint32 mPartCount;
    char mGroupInfoList[MAX_GROUPS_PER_SECTION][NUM_BODY_GROUPS][16];
    Sint32 mGroupCount[NUM_BODY_GROUPS];
    Sint32 mSourceRegion;
    /** Names of the full-size models while those of the small ones are read. */
    char mFullGroupName[MAX_GROUPS_PER_SECTION][NUM_BODY_GROUPS][16];
    Sint32 mNumFullGroups[NUM_BODY_GROUPS];

private:
    Sint32 get_body_group(char *pPartName);
    Sint32 get_full_group_index(char *name, Sint32 bodyGroup);
    void use_full_group_indices();
};

/** One built skater: its parts, textures and region. */
class CustomSkater : public CClass
{
public:
    CustomSkater(Sint32 checksumOffset, Sint32 smallModel, Uint32 *pPalettes);
    virtual ~CustomSkater();
    /** Start with a model that has no parts. */
    void Init(Sint32 slot);
    /** Put a texture set on the skater, with the models it is for. */
    void SetTextures(Sint32 newBodyGroupIndex, Sint32 newBodyGroupVal, Sint32 skinTone);
    void SynchronizeFace(Sint32 torso, Sint32 legs, Sint32 socks, Sint32 skinTone);
    /** Keep the textures in use and let the parts file go. */
    void PrepareForGame();
    /** Delete the colors kept for changing the palettes. */
    void ClearPalettes();
    /** Return the region that holds the skater's model. */
    Sint32 GetRegion();
    /** Return the name of the skater's model. */
    char *GetRegionName();
    /** List the textures in use and find the one under the board. */
    void CalcBoardChecksum(Uint32 *pChecksum, Sint32 *pNumChecksums);
    void PatchAnimationOrder(CSuper *pSuper);
    /** Put the chosen parts together again. */
    void update_model();
    /** Give a body the skater's weight and build. */
    void Fatten(CSuper *pSuper);
    /** Put a loaded texture on a part of the skater. */
    void HandleSpooledData(Uint8 *pData, Uint32 checksum, Sint32 texPart, char *filename, Sint32 setID, Sint32 logoFlag);
    /** Copy the chosen colors to and from the career. */
    void SaveColors(Sint32 slot);
    void LoadColors(Sint32 slot);
    /** Return the average color of a texture. */
    void GetRepresentativeHSV(Sint32 texPart, Sint32 *pH, Sint32 *pS, Sint32 *pV, Sint32 logoFlag);
    /**
     * Set the hue a texture is changed to, and factors for its saturation and value;
     * SATURATION_FULL is one. A hue of NoColorChange leaves the texture as it is.
     */
    void SetHSV(Sint32 texPart, Sint32 h, Sint32 s, Sint32 v, Sint32 logoFlag);
    /** Recolor a texture. */
    void UpdateColor(Sint32 texPart, Sint32 logoFlag);

    /** Load the next texture the skaters wait for; return whether all are loaded. */
    static Sint32 UpdateSpooling();
    static void ResetSpooling();

    static CustomSkaterSpooler mSpooler;

    /** Whether the skater is in the editor, where textures load in the background. */
    Sint32 mForEditor;
    /** The model has changed since the skater last got its build. */
    Sint32 mChanged;
    /** Ordinary, kid or big-headed build. */
    Sint32 mBuild;
    /** Build when the skater last got it. Nothing reads it. */
    Sint32 mOldBuild;
    /** Never used. */
    Sint32 mUnusedBuild;
    Sint32 mChecksumOffset;
    Sint32 mAnimOrder[CREATE_PARTS];
    Sint32 mSkinTone;
    /** Texture under the board. */
    Uint32 mBoardChecksum;
    /** Which of its body group's models are in use. */
    Sint32 mSelectedGroup[NUM_BODY_GROUPS];
    /** Picture of the shoes that goes with the legs: 1 for long pants, 0 for short ones. */
    Sint32 mShoeType;
    Sint32 mCompositeRegion;
    HSV_VALUE *mpPalettes;
    HSV_VALUE *mpSelectedPalettes[MAX_TEXPART];
    /** Never used. */
    Sint32 mUnusedPalettes[36];
    tag_S_Pal *mpSelectedPal[MAX_TEXPART];
    /** Change of the hue in degrees, and factors for saturation and value; SATURATION_FULL is one. */
    HSV_VALUE mDesiredHSV[MAX_TEXPART];
    /** Second texture that takes the picture of the chest. */
    tag_S_Pal *mpPelvisPal;
    Uint32 mPelvisChecksum;
    Uint32 mTextureUsage[32];
    Sint32 mUsageCount;
    CustomSkaterPartDatabase *mpCustomSkaterPartDatabase;
    Sint32 mSlot;
    char mpTextureNames[MAX_TEXPART][16];
    /** Color chosen for each part of the clothes. */
    Uint8 mColor[SCustomInfo::ColorCount];

private:
    void clear_models();
    Sint32 get_next_model_index(Sint32 part, Sint32 *pNextModel);
    void set_up_part_map(PART_MAP *partMap);
    void set_selected_parts();
    Uint32 find_texture_by_size(char *inPart, bool findLargestTexture);
    Uint32 find_unique_texture(char *inPart, char *notInPart, char *notInPart2);
    Uint32 get_checksum_to_replace(Sint32 texPart, Sint32 forceCheck);
    void replace_texture(Uint32 checksum, char *filename, Sint32 skinTone, Sint32 texPart, Sint32 setID, Sint32 logoFlag);
    void replace_shoe_texture(Uint32 checksum, char *filename, Sint32 shoeType, Sint32 setID);
    void set_selected_palette(Sint32 texPart, Uint32 textureChecksum);
    bool get_fixed_hue(char *name, Sint32 *pHue, Sint32 *pSaturation, Sint32 *pValue);
    void HandleNextHSV(Sint32 texPart, Sint32 logoFlag);
};

/** Loads the parts and textures of the built skaters. */
class CustomSkaterManager : public CClass
{
public:
    CustomSkaterManager();
    virtual ~CustomSkaterManager();
    /** Load the parts of one built skater. */
    void LoadForEditor(Sint32 slot, Sint32 smallModel, Sint32 checksumOffset);
    /** Load the parts of every skater the player has built. */
    void LoadForSelection(Sint32 unused);

    CustomSkater *mpSkater[CustomSkaterCount];
    Sint32 mNumSkaters;
    char *mpFile;
    Sint32 mRegion[CustomSkaterCount];
};

#endif // CUSTOMSKATER_INC_H
