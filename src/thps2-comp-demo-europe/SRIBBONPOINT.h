// Ribbon-point record shared by the ribbon effects.
#ifndef SRIBBONPOINT_INC_H
#define SRIBBONPOINT_INC_H

#include "TYPES.h"
#include "globals.h"

/** One point in a rendered ribbon, with its places on the screen in the last frames. */
struct SRibbonPoint
{
    CVector Pos;
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint16 Width;
    Uint16 WidthB;
    Uint8 rB;
    Uint8 gB;
    Uint8 bB;
    Sint32 Last1Scr;
    Sint32 Last2Scr;
    /** Nothing uses this one. */
    Sint32 Last3Scr;
};

#endif // SRIBBONPOINT_INC_H
