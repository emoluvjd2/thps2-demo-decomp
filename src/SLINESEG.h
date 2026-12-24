#ifndef SLINESEG_INC_H
#define SLINESEG_INC_H

#include "TYPES.h"
#include "globals.h"

/** One coloured endpoint in a rendered polyline. */
typedef struct SLineSeg {
    struct CVector End;
    u8 r;
    u8 g;
    u8 b;
    u8 code;

    enum { SemiTransparent = 2 };

    /** Enable semitransparency in this segment's GPU command. */
    void SetSemiTransparent()
    {
        code |= SemiTransparent;
    }
} SLineSeg;

#endif // SLINESEG_INC_H
