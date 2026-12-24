#ifndef TEXTURE_INC_H
#define TEXTURE_INC_H

#include "TYPES.h"
#include "PAL.h"

/** Linked runtime texture descriptor managed by the spooler. */
typedef struct Texture {
    u8 u0;
    u8 v0;
    u16 clut;
    u8 u1;
    u8 v1;
    u16 tpage;
    u8 u2;
    u8 v2;
    u8 u3;
    u8 v3;
    u32 TexWin;
    u16 Usage;
    u8 InVRAM : 4;
    u8 IsTiling : 4;
    u32 Checksum;
    S_Pal *pPalette;
    u16 x;
    u16 y;
    struct Texture *pNext;
    struct Texture *pPrevious;
} STexture;

#endif // TEXTURE_INC_H
