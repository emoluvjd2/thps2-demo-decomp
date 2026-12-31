// The heads, clothes and shoes the skater editor offers.

#include "CREATETEXTURESETDATABASE.h"
#include "FILEIO.h"
#include "MEM.h"
#include "STRLIB.h"
#include <STDIO.H>
#include <STRINGS.H>

/** Skin tone before the first head is read, and the one of the hidden heads. */
enum { NoSkinTone = -1, HiddenHeadSkinTone = 2 };

/** Most legs that the file can list with whether they show the socks. */
enum { MaxLegs = 12 };

/** Read the texture sets from the disc. */
CreateTextureSetDatabase::CreateTextureSetDatabase()
{
    mTextureSetCount = 0;
    initialize_database("cretex.bin");
}

/** Destroy the texture sets and their textures. */
CreateTextureSetDatabase::~CreateTextureSetDatabase()
{
}

/** Return the set with an ID, or null. */
SCreateTextureSet *CreateTextureSetDatabase::GetTextureSet(Sint32 ID)
{
    for (Sint32 i = 0; i < mTextureSetCount; i++)
    {
        SCreateTextureSet *set = &mTextureSet[i];
        if (set->mID == ID) return set;
    }
    return 0;
}

/** Return the ID of the first set for a part, or -1. The logos are found among the torsos. */
Sint32 CreateTextureSetDatabase::FirstTextureSetID(Sint32 bodyGroup)
{
    for (Sint32 i = 0; i < mTextureSetCount; i++)
    {
        if (mTextureSet[i].mBodyGroup == bodyGroup) return mTextureSet[i].mID;
        if (bodyGroup == UPPER_LOGO && mTextureSet[i].mBodyGroup == TORSO_BODY_GROUP) return mTextureSet[i].mID;
    }
    return NoTextureSet;
}

/**
 * Go back from a set, itself included, to the nearest one of its type that has
 * this base. Without one the set itself is returned.
 */
Sint32 CreateTextureSetDatabase::RootTextureSetID(Sint32 parentID, Sint32 currID)
{
    Sint32 place = NoTextureSet;
    SCreateTextureSet *set;

    for (Sint32 i = 0; i < mTextureSetCount; i++)
    {
        set = &mTextureSet[i];
        if (set->mID == currID)
        {
            place = i;
            break;
        }
    }

    for (Sint32 i = place; i >= 0; i--)
    {
        SCreateTextureSet *last = &mTextureSet[i];
        if (last->mBodyGroup == set->mBodyGroup && last->mParentID == parentID) return i;
    }
    return place;
}

/**
 * Step to the next or previous set of the same type that is not hidden and
 * either has this base or is the base of the current set. The search goes on
 * at the other end of the list once; without a result the current set stays.
 */
Sint32 CreateTextureSetDatabase::NextTextureSetID(Sint32 parentID, Sint32 currID, Sint32 incrementVal)
{
    Sint32 current = NoTextureSet;
    SCreateTextureSet *set;
    Sint32 i;

    for (i = 0; i < mTextureSetCount; i++)
    {
        set = &mTextureSet[i];
        if (set->mID == currID)
        {
            current = i;
            break;
        }
    }

    Sint32 ends = 0;
    i = current;
    while (true)
    {
        i += incrementVal;
        if (i < 0)
        {
            i = mTextureSetCount - 1;
            ends++;
        }
        if (i >= mTextureSetCount)
        {
            i = 0;
            ends++;
        }
        if (ends >= 2) break;
        SCreateTextureSet *next = &mTextureSet[i];
        if (next->mBodyGroup == set->mBodyGroup && (next->mParentID == parentID || next->mID == set->mParentID) && next->mHidden == 0) return i;
    }
    return current;
}

/**
 * Read the texture sets from a file. It holds one list after the other, each
 * ending with an empty string: the heads, the torsos, which legs show the
 * socks, the legs, the socks and the shoes. Three hidden heads that are not in
 * the file are added at the end.
 */
void CreateTextureSetDatabase::initialize_database(char *pFilename)
{
    SCreateTextureSet set;

    mTextureSetCount = 0;
    Sint32 base_id = 0;
    char *file = FileIO_OpenLoad(pFilename, BIGHEAP);
    char *p = file;

    /** One head in the file. */
    struct HeadData
    {
        /** Nothing reads or writes it. */
        Sint32 mUnused;
        char *geomName;
        char *headTexture;
        char *capTexture;
        char *frontEndName;
        Sint32 mHidden;
    } head_data;
    // Best guess: here and below, a second name for the entry was used to make the set.
    HeadData *head = &head_data;
    Sint32 skin = NoSkinTone;
    bool first = true;
    Sint32 hidden_head_base_id = NoTextureSet;

    while (true)
    {
        head_data.geomName = p;
        if (*p == 0)
        {
            p++;
            break;
        }
        p += strlen(p) + 1;
        head_data.headTexture = p;
        p += strlen(p) + 1;
        head_data.capTexture = p;
        p += strlen(p) + 1;
        head_data.frontEndName = p;
        p += strlen(p) + 1;
        head_data.mHidden = *p++;
        if (*head_data.capTexture == 0) head_data.capTexture = 0;

        Sint32 new_skin = head_data.headTexture[SKIN_TONE_DIGIT] - '0';
        if (skin != new_skin)
        {
            first = true;
            skin = new_skin;
        }

        set.mID = mTextureSetCount;
        set.mParentID = NoBaseSet;
        set.mHasExtraPart = 0;
        set.mBodyGroup = HEAD_BODY_GROUP;
        strcpy(set.mpGeomName, head->geomName);
        strcpy(set.mpDescription, head->frontEndName);
        set.mTextureCount = 0;
        if (head->headTexture != 0) set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture(head->headTexture);
        if (head->capTexture != 0)
        {
            char name[32];
            sprintf(name, "%s", head->capTexture);
            set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture(name);
            set.mHasExtraPart = 1;
        }
        if (first)
        {
            base_id = set.mID;
            first = false;
        }
        else
        {
            set.mParentID = base_id;
        }
        if (skin == HiddenHeadSkinTone) hidden_head_base_id = base_id;
        set.mHidden = head_data.mHidden;
        add_texture_set(&set);
    }

    /** One torso in the file. */
    struct TorsoData
    {
        Sint32 logoFlag;
        char *geomName;
        char *chestTexture;
        char *bicepTexture;
        char *forearmTexture;
        char *frontEndName;
    } torso_data;
    TorsoData *torso = &torso_data;

    base_id = mTextureSetCount;
    while (true)
    {
        torso_data.geomName = p;
        if (*p == 0)
        {
            p++;
            break;
        }
        p += strlen(p) + 1;
        torso_data.logoFlag = *p++;
        torso_data.chestTexture = p;
        p += strlen(p) + 1;
        torso_data.bicepTexture = p;
        p += strlen(p) + 1;
        torso_data.forearmTexture = p;
        p += strlen(p) + 1;
        // The file has one more text here, which is not used.
        p += strlen(p) + 1;
        torso_data.frontEndName = p;
        p += strlen(p) + 1;
        if (*torso_data.forearmTexture == 0) torso_data.forearmTexture = 0;

        set.mID = mTextureSetCount;
        set.mParentID = NoBaseSet;
        set.mHasExtraPart = 0;
        if (torso->logoFlag != 0)
        {
            set.mParentID = base_id;
        }
        else
        {
            base_id = set.mID;
        }
        set.mBodyGroup = TORSO_BODY_GROUP;
        strcpy(set.mpGeomName, torso->geomName);
        strcpy(set.mpDescription, torso->frontEndName);
        set.mTextureCount = 0;
        if (torso->chestTexture != 0)
        {
            char name[32];
            sprintf(name, "%s", torso->chestTexture);
            SCreateTexture *texture = mTextureDatabase.GetTexture(name);
            set.mpTexture[set.mTextureCount++] = texture;
            if (torso->logoFlag != 0) texture->mHasLogo = 1;
        }
        if (torso->bicepTexture != 0)
        {
            char name[32];
            sprintf(name, "%s", torso->bicepTexture);
            set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture(name);
        }
        if (torso->forearmTexture != 0)
        {
            char name[32];
            sprintf(name, "%s", torso->forearmTexture);
            set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture(name);
            set.mHasExtraPart = 1;
        }
        set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture("handopn1.bmp");
        set.mHidden = 0;
        add_texture_set(&set);
    }

    char *legs_name[MaxLegs];
    Sint32 legs_show_socks[MaxLegs];
    Sint32 num_legs = 0;
    while (true)
    {
        legs_name[num_legs] = p;
        LowerCase(p);
        if (*legs_name[num_legs] == 0) break;
        p += strlen(p) + 1;
        legs_show_socks[num_legs] = *p++;
        num_legs++;
    }
    p++;
    // Go through the list. Nothing is done with the entries: a best guess at what is
    // left of a printout.
    for (Sint32 i = 0; i < num_legs; i++)
        ;

    /** One pair of legs in the file. */
    struct LegsData
    {
        char *geomName;
        char *thighTexture;
        char *frontEndName;
    } legs_data;
    LegsData *legs = &legs_data;

    while (true)
    {
        legs_data.geomName = p;
        if (*p == 0)
        {
            p++;
            break;
        }
        p += strlen(p) + 1;
        legs_data.thighTexture = p;
        p += strlen(p) + 1;
        legs_data.frontEndName = p;
        p += strlen(p) + 1;

        set.mParentID = NoBaseSet;
        set.mHasExtraPart = 0;
        set.mBodyGroup = LOWER_BODY_GROUP;
        set.mID = mTextureSetCount;
        strcpy(set.mpGeomName, legs->geomName);
        strcpy(set.mpDescription, legs->frontEndName);
        set.mTextureCount = 0;
        if (legs->thighTexture != 0)
        {
            char name[32];
            sprintf(name, "%s", legs->thighTexture);
            set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture(name);
        }
        for (Sint32 i = 0; i < num_legs; i++)
        {
            if (strcmp(legs_name[i], legs->geomName) == 0) set.mHasExtraPart = legs_show_socks[i];
        }
        set.mHidden = 0;
        add_texture_set(&set);
    }

    /** One pair of socks in the file. */
    struct SocksData
    {
        char *shinTexture;
        char *frontEndName;
    } socks_data;
    SocksData *socks = &socks_data;

    while (true)
    {
        socks_data.shinTexture = p;
        if (*p == 0) break;
        p += strlen(p) + 1;
        socks_data.frontEndName = p;
        p += strlen(p) + 1;

        set.mParentID = NoBaseSet;
        set.mHasExtraPart = 0;
        set.mBodyGroup = SHIN_BODY_GROUP;
        set.mID = mTextureSetCount;
        strcpy(set.mpGeomName, "DUMMY");
        strcpy(set.mpDescription, socks->frontEndName);
        set.mTextureCount = 0;
        char name[32];
        sprintf(name, "%s", socks->shinTexture);
        set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture(name);
        set.mHidden = 0;
        add_texture_set(&set);
    }

    p++;

    /** One pair of shoes in the file. */
    struct ShoesData
    {
        char *shoeTexture;
        char *frontEndName;
    } shoes_data;
    ShoesData *shoes = &shoes_data;

    while (true)
    {
        shoes_data.shoeTexture = p;
        if (*p == 0) break;
        p += strlen(p) + 1;
        shoes_data.frontEndName = p;
        p += strlen(p) + 1;

        set.mParentID = NoBaseSet;
        set.mHasExtraPart = 0;
        set.mBodyGroup = SHOE_BODY_GROUP;
        set.mID = mTextureSetCount;
        strcpy(set.mpGeomName, "DUMMY");
        strcpy(set.mpDescription, shoes->frontEndName);
        set.mTextureCount = 0;
        char name[32];
        sprintf(name, "%s", shoes->shoeTexture);
        set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture(name);
        set.mHidden = 0;
        add_texture_set(&set);
    }

    Mem_Delete(file);

    enum { HiddenHeadCount = 3 };
    for (Sint32 i = 0; i < HiddenHeadCount; i++)
    {
        set.mID = mTextureSetCount;
        set.mParentID = NoBaseSet;
        set.mHasExtraPart = 0;
        set.mBodyGroup = HEAD_BODY_GROUP;
        set.mTextureCount = 0;
        switch (i)
        {
        case 0:
            strcpy(set.mpGeomName, "slick");
            strcpy(set.mpDescription, "connor");
            set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture("connor_2.bmp");
            break;
        case 1:
            strcpy(set.mpGeomName, "caphelmet");
            strcpy(set.mpDescription, "hudson");
            set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture("hudson_2.bmp");
            set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture("helmet_0.bmp");
            set.mHasExtraPart = 1;
            break;
        case 2:
            strcpy(set.mpGeomName, "afrowhite");
            strcpy(set.mpDescription, "earl");
            set.mpTexture[set.mTextureCount++] = mTextureDatabase.GetTexture("robert_2.bmp");
            break;
        }
        set.mParentID = hidden_head_base_id;
        set.mHidden = 1;
        add_texture_set(&set);
    }
}

/** Add a set at the end. */
void CreateTextureSetDatabase::add_texture_set(SCreateTextureSet *pSet)
{
    SCreateTextureSet *last = &mTextureSet[mTextureSetCount];
    *last = *pSet;
    mTextureSetCount++;
}
