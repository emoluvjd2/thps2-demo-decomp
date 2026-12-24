#ifndef SANIMFRAME_INC_H
#define SANIMFRAME_INC_H

#include "TYPES.h"
#include "TEXTURE.h"

/** One frame in a PSX sprite animation. */
typedef struct SAnimFrame {
    s8 OffX;
    s8 OffY;
    u8 Width;
    u8 Height;
    STexture *pTexture;
} SAnimFrame;

/** Finds the loaded animation-frame sequence with the requested name. */
SAnimFrame *Spool_FindAnim(char *name);

#endif // SANIMFRAME_INC_H
