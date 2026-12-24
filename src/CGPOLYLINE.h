// Shared declaration for Gouraud-colour polyline effects.
#ifndef CGPOLYLINE_INC_H
#define CGPOLYLINE_INC_H

#include "TYPES.h"
#include "CBIT.h"
#include "SLINESEG.h"

/** Gouraud-colour line segments carried by the transient-bit system. */
struct CGPolyLine : CBit {
    s32 mNumSegs;
    SLineSeg *mSegs;
    CVector mStart;
    u8 mStartR;
    u8 mStartG;
    u8 mStartB;
    u8 mCode;
    u8 mForcedPriority;

    /** Allocate and initialize a Gouraud line-segment array. */
    CGPolyLine(s32 numSegments);
    /** Release the line-segment array and detach this effect. */
    virtual ~CGPolyLine();
    /** Enable semitransparency on all segments and the starting colour. */
    void SetSemiTransparent();
};

#endif // CGPOLYLINE_INC_H
