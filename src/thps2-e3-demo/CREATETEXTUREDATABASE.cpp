// The textures the skater editor can put on a skater.

#include "CREATETEXTUREDATABASE.h"
#include "STRLIB.h"
#include <STDIO.H>
#include <STRINGS.H>

/** Create an empty database. */
CreateTextureDatabase::CreateTextureDatabase()
{
    mTextureCount = 0;
}

/** Destroy the database. */
CreateTextureDatabase::~CreateTextureDatabase()
{
}

/**
 * Return the texture with this name. A new name is added without a logo. The
 * name is changed to lower case.
 */
SCreateTexture *CreateTextureDatabase::GetTexture(char *pFilename)
{
    for (Sint32 i = 0; i < mTextureCount; i++)
    {
        LowerCase(pFilename);
        if (strcmp(mTexture[i].mpFilename, pFilename) == 0) return &mTexture[i];
    }

    SCreateTexture new_texture;
    strcpy(new_texture.mpFilename, pFilename);
    new_texture.mID = mTextureCount;
    new_texture.mHasLogo = 0;
    add_texture(&new_texture);
    return &mTexture[mTextureCount - 1];
}

/** Add a copy of a texture record at the end. */
void CreateTextureDatabase::add_texture(SCreateTexture *p)
{
    SCreateTexture *texture = &mTexture[mTextureCount];
    *texture = *p;
    LowerCase(texture->mpFilename);
    mTextureCount++;
}

/** Print the name of every texture. A best guess: nothing calls it, and only its texts are left. */
void CreateTextureDatabase::Print()
{
    printf("Texture database contains %d entries:\n", mTextureCount);
    for (Sint32 i = 0; i < mTextureCount; i++)
    {
        printf("\t%s\n", mTexture[i].mpFilename);
    }
}
