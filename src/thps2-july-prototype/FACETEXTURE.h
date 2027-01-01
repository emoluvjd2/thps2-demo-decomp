#ifndef THPS2_FACETEXTURE_H
#define THPS2_FACETEXTURE_H

#include "TYPES.h"

/** Absolute face UVs with the palette and texture page packed for the GPU. */
struct SAbsTex
{
    Uint8 u0, v0;
    Uint16 clut;
    Uint8 u1, v1;
    Uint16 tpage;
    Uint8 u2, v2;
    Uint8 u3, v3;
};

/**
 * A face as the file has it: its texture, and UVs that count from the texture's
 * corner. In the file Checksum is a number in the list of checksums; the loader puts
 * the address of the texture there.
 */
struct SRelTex
{
    Uint32 Checksum;
    Uint8 u0, v0;
    Uint8 u1, v1;
    Uint8 u2, v2;
    Uint8 u3, v3;
};

/** Both texture representations occupy the same three words of a model face. */
union UTex
{
    SAbsTex Abs;
    SRelTex Rel;
};

#endif
