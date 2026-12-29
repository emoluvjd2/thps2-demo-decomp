#ifndef SANIMFRAME_INC_H
#define SANIMFRAME_INC_H

#include "TYPES.h"
#include "TEXTURE.h"

/** One frame in a PSX sprite animation. */
struct SAnimFrame {
    Sint8 OffX;
    Sint8 OffY;
    Uint8 Width;
    Uint8 Height;
    STexture *pTexture;
};

/** Finds the loaded animation-frame sequence with the requested name. */
SAnimFrame *Spool_FindAnim(char *pName);

#endif // SANIMFRAME_INC_H
