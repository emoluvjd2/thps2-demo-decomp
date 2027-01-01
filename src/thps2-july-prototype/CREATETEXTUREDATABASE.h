// The textures the skater editor can put on a skater.
#ifndef CREATETEXTUREDATABASE_INC_H
#define CREATETEXTUREDATABASE_INC_H

#include "TYPES.h"
#include "CCLASS.h"

/** One texture file of the skater editor. */
struct SCreateTexture
{
    /** Number of textures the database held when this one was added. */
    Sint32 mID;
    /** Nothing uses this one. */
    Sint32 mChecksum;
    char mpFilename[16];
    /** The texture carries a logo, so only the first half of its palette is recolored. */
    Sint32 mHasLogo;
    /** Never used. */
    Sint32 unused[4];
};

/** The textures by name, in alphabetical order. */
class CreateTextureDatabase : public CClass
{
public:
    /** Create an empty database. */
    CreateTextureDatabase();
    /** Free every texture record. */
    virtual ~CreateTextureDatabase();
    /** Return the texture with this name, adding it when it is new. The name is changed to lower case. */
    SCreateTexture *GetTexture(char *pFilename);
    /** Print the name of every texture. */
    void Print();

private:
    /** Insert a copy of a texture record and return the copy. */
    SCreateTexture *add_texture(SCreateTexture *p);

    enum { MaxTextures = 512 };
    SCreateTexture *mTexture[MaxTextures];
    Sint32 mTextureCount;
};

#endif // CREATETEXTUREDATABASE_INC_H
