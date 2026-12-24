#ifndef TEXTURE_INC_H
#define TEXTURE_INC_H

#include "TYPES.h"
#include "PAL.h"

/** Linked runtime texture descriptor managed by the spooler. */
typedef struct Texture {
    Uint8 u0;
    Uint8 v0;
    Uint16 clut;
    Uint8 u1;
    Uint8 v1;
    Uint16 tpage;
    Uint8 u2;
    Uint8 v2;
    Uint8 u3;
    Uint8 v3;
    Uint32 TexWin;
    Uint16 Usage;
    Uint8 InVRAM : 4;
    Uint8 IsTiling : 4;
    Uint32 Checksum;
    S_Pal *pPalette;
    Uint16 x;
    Uint16 y;
    struct Texture *pNext;
    struct Texture *pPrevious;
} STexture;

#endif // TEXTURE_INC_H
