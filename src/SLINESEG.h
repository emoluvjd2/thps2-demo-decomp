#ifndef SLINESEG_INC_H
#define SLINESEG_INC_H

#include "TYPES.h"
#include "globals.h"
#include "GPUCODES.h"

/** One colored endpoint in a rendered polyline. */
struct SLineSeg {
    CVector End;
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 code;

    /** Enable semitransparency in this segment's GPU command. */
    void SetSemiTransparent()
    {
        code |= SemiTransparentCode;
    }
};

#endif // SLINESEG_INC_H
