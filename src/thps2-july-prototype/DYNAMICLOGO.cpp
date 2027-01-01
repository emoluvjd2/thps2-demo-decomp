// DYNAMICLOGO.cpp -- Company logos on billboards, which change with the skater.

#include "TYPES.h"
#include <STRING.H>
#include "DYNAMICLOGO.h"
#include "FILEIO.h"
#include "MAIN.h"
#include "PLAYERS.h"
#include "CAMERA.h"
#include "SPOOL.h"
#include "STATS.h"
#include "TEXTURE.h"
#include "CAMERAAPI.h"
#include "SKATERVAB.h"

enum {
    /** Widths a logo comes in: 32, 64, 96 and 128. Any other width counts as 32. */
    LogoSizeCount = 4,
    /** Room for the logos of two players and the null at the end. */
    LogoListSize = 100
};

/** Company logos of the McSqueeb costume. Nothing uses the list. */
static char *McSqueebLogos[] = {
    "DXMICK01.bmp",
    "DXMICK02.bmp",
    "DXMICK03.bmp",
    "DXMICK04.bmp",
    0,
};

/** Smaller and larger of two values. */
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))

/** Test whether the digit before a file name's extension gives a size. */
static bool IsSize(char *name, Sint32 size)
{
    while (*name != 0 && *name != '.')
        name++;
    return name[-1] == '1' + size;
}

/**
 * Find the next logo of a size in a list that ends in a null and is gone
 * through in a circle.  The current logo is tried last, so it is returned when
 * it is the only one of that size.  Returns null without a current logo, or
 * when no logo has the size.
 */
char **DynamicLogo_FindNext(char **pCurrent, char **pStart, Sint32 size)
{
    if (pCurrent != 0)
    {
        char **start = pCurrent;
        do
        {
            pCurrent++;
            if (*pCurrent == 0) pCurrent = pStart;
            if (IsSize(*pCurrent, size)) return pCurrent;
        } while (pCurrent != start);
    }
    return 0;
}

/**
 * Replace the level's billboards by the logos of the skaters in the game.  Two
 * players' logos take turns.  Each size starts at a random logo of the list.  The
 * very first logo of the list is passed over, a mistake of the original, unless
 * no other one has its size.
 */
void DynamicLogo_Replace(void)
{
    char *both[LogoListSize];
    char **first[LogoSizeCount];
    char **current[LogoSizeCount];
    char subDir[16];
    char **logos;

    if (GNumberOfPlayers == 1)
    {
        logos = Stats[Get_Selected_Skater(0)].LogoList;
    }
    else
    {
        char **dest = both;
        char **a = Stats[Get_Selected_Skater(0)].LogoList;
        char **b = Stats[Get_Selected_Skater(1)].LogoList;
        Sint32 count = 0;
        while ((*a != 0 || *b != 0) && count < LogoListSize - 2)
        {
            if (*a != 0)
            {
                *dest++ = *a++;
                count++;
            }
            if (*b != 0)
            {
                *dest++ = *b++;
                count++;
            }
        }
        *dest = 0;
        logos = both;
    }

    for (Sint32 i = 0; i < LogoSizeCount; i++)
    {
        current[i] = 0;
        current[i] = first[i] = DynamicLogo_FindNext(logos, logos, i);
        Sint32 skip = Camera_Rnd(10);
        for (Sint32 j = 0; j < skip; j++)
            current[i] = DynamicLogo_FindNext(current[i], first[i], i);
    }

    for (Uint32 *checksum = DynamicLogoChecksums; *checksum != 0; checksum++)
    {
        Texture *texture = Spool_FindTextureEntry(*checksum);
        if (texture != 0)
        {
            Uint8 minU = min(min(min(texture->u0, texture->u1), texture->u2), texture->u3);
            Uint8 maxU = max(max(max(texture->u0, texture->u1), texture->u2), texture->u3);
            // Only the width is used. That the upper and lower edges were worked out
            // as well is a best guess.
            Uint8 minV = min(min(min(texture->v0, texture->v1), texture->v2), texture->v3);
            Uint8 maxV = max(max(max(texture->v0, texture->v1), texture->v2), texture->v3);
            Sint32 size = 0;
            switch (maxU - minU + 1)
            {
            case 32: size = 0; break;
            case 64: size = 1; break;
            case 96: size = 2; break;
            case 128: size = 3; break;
            }
            char **logo = DynamicLogo_FindNext(current[size], first[size], size);
            if (logo != 0)
            {
                current[size] = logo;
                strcpy(subDir, FileIO_GetSubDir());
                FileIO_SetSubDir("logos\\");
                ReplaceTexture(*checksum, *logo);
                FileIO_SetSubDir(subDir);
            }
        }
    }
}
