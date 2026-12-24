#ifndef THPS2_FACETEXTURE_H
#define THPS2_FACETEXTURE_H

#include "TYPES.h"

/** Absolute face UVs with the palette and texture page packed for the GPU. */
typedef struct SAbsTex {
    u8 u0, v0;
    u16 clut;
    u8 u1, v1;
    u16 tpage;
    u8 u2, v2;
    u8 u3, v3;
} SAbsTex;

/** Relative UVs. The loader resolves the first word through the checksum table. */
typedef struct SRelTex {
    u32 Checksum;
    u8 u0, v0;
    u8 u1, v1;
    u8 u2, v2;
    u8 u3, v3;
} SRelTex;

/** Both texture representations occupy the same three words of a model face. */
typedef union UTex {
    SAbsTex Abs;
    SRelTex Rel;
} UTex;

#endif
