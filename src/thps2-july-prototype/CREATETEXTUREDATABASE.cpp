// The textures the skater editor can put on a skater.

#include "CREATETEXTUREDATABASE.h"
#include "MEM.h"
#include "STRLIB.h"
#include <STDIO.H>
#include <STRINGS.H>

/** Create an empty database. */
CreateTextureDatabase::CreateTextureDatabase()
{
    mTextureCount = 0;
}

/** Free every texture record. */
CreateTextureDatabase::~CreateTextureDatabase()
{
    for (Sint32 i = 0; i < mTextureCount; i++)
    {
        Mem_Delete(mTexture[i]);
        mTexture[i] = 0;
    }
}

/**
 * Return the texture with this name. A new name is added without a logo. The
 * name is changed to lower case.
 */
SCreateTexture *CreateTextureDatabase::GetTexture(char *pFilename)
{
    LowerCase(pFilename);

    for (Sint32 i = 0; i < mTextureCount; i++)
    {
        SCreateTexture *texture = mTexture[i];
        Sint32 order = strcmp(pFilename, texture->mpFilename);
        if (order == 0) return texture;
        // The list is sorted: the name is not further on.
        if (order <= 0) break;
    }

    SCreateTexture new_texture;
    strcpy(new_texture.mpFilename, pFilename);
    new_texture.mID = mTextureCount;
    new_texture.mHasLogo = 0;
    return add_texture(&new_texture);
}

/** Insert a copy of a texture record in alphabetical order and return the copy. */
SCreateTexture *CreateTextureDatabase::add_texture(SCreateTexture *p)
{
    Sint32 place = mTextureCount;

    LowerCase(p->mpFilename);

    for (Sint32 i = 0; i < mTextureCount; i++)
    {
        if (strcmp(p->mpFilename, mTexture[i]->mpFilename) <= 0)
        {
            place = i;
            break;
        }
    }

    for (Sint32 i = mTextureCount - 1; i >= place; i--)
        mTexture[i + 1] = mTexture[i];

    mTexture[place] = (SCreateTexture *)Mem_New(sizeof(SCreateTexture), BIGHEAP, 1);
    *mTexture[place] = *p;
    mTextureCount++;
    return mTexture[place];
}

/** Print the name of every texture. A best guess: nothing calls it, and only its texts are left. */
void CreateTextureDatabase::Print()
{
    printf("Texture database contains %d entries:\n", mTextureCount);
    for (Sint32 i = 0; i < mTextureCount; i++)
        printf("\t%s\n", mTexture[i]->mpFilename);
}
