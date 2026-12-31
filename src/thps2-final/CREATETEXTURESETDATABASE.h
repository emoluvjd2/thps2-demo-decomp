// The heads, clothes and shoes the skater editor offers.
#ifndef CREATETEXTURESETDATABASE_INC_H
#define CREATETEXTURESETDATABASE_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "CREATETEXTUREDATABASE.h"

/** The part of a skater a texture set is for. */
enum ETextureSetType {
    HEAD_BODY_GROUP = 0,
    TORSO_BODY_GROUP = 1,
    /** A logo for a torso; the logos are kept as torso sets with a base. */
    UPPER_LOGO = 2,
    LOWER_BODY_GROUP = 4,
    SHIN_BODY_GROUP = 5,
    SHOE_BODY_GROUP = 6
};

/** ID of a texture set that is not there, and the base of one that is no variation. */
enum { NoTextureSet = -1, NoBaseSet = -1 };

/** Place of the digit for the skin tone, counted from 1, in the name of the texture of a head. */
enum { SKIN_TONE_DIGIT = 7 };

/** Skin tones that a head can have. */
enum { MAX_SKIN_TONE = 3 };

/** One choice for a part of a skater: a model and the textures on it. */
struct SCreateTextureSet
{
    Sint32 mID;
    /** The set this one is a variation of, or NoBaseSet. */
    Sint32 mParentID;
    /** Name of the model. */
    char mpGeomName[16];
    char mpDescription[24];
    SCreateTexture *mpTexture[4];
    Sint8 mTextureCount;
    /** The head has a second texture, the torso forearms of its own, or the legs show the socks. */
    Uint8 mHasExtraPart;
    /** The editor steps over the set. */
    Uint8 mHidden;
    Uint8 mBodyGroup;
};

/** Every texture set, read from a file. */
class CreateTextureSetDatabase : public CClass
{
public:
    CreateTextureSetDatabase();
    virtual ~CreateTextureSetDatabase();
    /** Return the set with an ID, or null. */
    SCreateTextureSet *GetTextureSet(Sint32 ID);
    /** Return the ID of the first set for a part, or NoTextureSet. */
    Sint32 FirstTextureSetID(Sint32 bodyGroup);
    /** Go back from a set, itself included, to the nearest one of its type with this base. */
    Sint32 RootTextureSetID(Sint32 parentID, Sint32 currID);
    /** Step to the next or previous set with this base that the editor may show. */
    Sint32 NextTextureSetID(Sint32 parentID, Sint32 currID, Sint32 incrementVal);

private:
    /** Read the texture sets from a file and add the hidden heads. */
    void initialize_database(char *pFilename);
    /** Add a set at the end. */
    void add_texture_set(SCreateTextureSet *pSet);

    enum { MaxTextureSets = 384 };
    SCreateTextureSet mTextureSet[MaxTextureSets];
    Sint32 mTextureSetCount;
    CreateTextureDatabase mTextureDatabase;
};

#endif // CREATETEXTURESETDATABASE_INC_H
