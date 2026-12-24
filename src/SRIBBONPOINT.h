// Ribbon-point record shared by the ribbon effects.
#ifndef SRIBBONPOINT_INC_H
#define SRIBBONPOINT_INC_H

#include "TYPES.h"
#include "globals.h"

/** One point in a rendered ribbon, including its three screen histories. */
struct SRibbonPoint {
    struct CVector Pos;
    u8 r;
    u8 g;
    u8 b;
    u16 Width;
    u16 WidthB;
    u8 rB;
    u8 gB;
    u8 bB;
    s32 Last1Scr;
    s32 Last2Scr;
    s32 Last3Scr;
};

#endif // SRIBBONPOINT_INC_H
