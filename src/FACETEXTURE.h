#ifndef THPS2_FACETEXTURE_H
#define THPS2_FACETEXTURE_H

#include "TYPES.h"

/** Absolute face UVs with the palette and texture page packed for the GPU. */
typedef struct SAbsTex {
    Uint8 u0, v0;
    Uint16 clut;
    Uint8 u1, v1;
    Uint16 tpage;
    Uint8 u2, v2;
    Uint8 u3, v3;
} SAbsTex;

/** Relative UVs. The loader resolves the first word through the checksum table. */
typedef struct SRelTex {
    Uint32 Checksum;
    Uint8 u0, v0;
    Uint8 u1, v1;
    Uint8 u2, v2;
    Uint8 u3, v3;
} SRelTex;

/** Both texture representations occupy the same three words of a model face. */
typedef union UTex {
    SAbsTex Abs;
    SRelTex Rel;
} UTex;

#endif
