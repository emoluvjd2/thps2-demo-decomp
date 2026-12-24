// Shared declaration for Gouraud-colour polyline effects.
#ifndef CGPOLYLINE_INC_H
#define CGPOLYLINE_INC_H

#include "TYPES.h"
#include "CBIT.h"
#include "SLINESEG.h"

/** Gouraud-colour line segments carried by the transient-bit system. */
struct CGPolyLine : CBit {
    Sint32 mNumSegs;
    SLineSeg *mSegs;
    CVector mStart;
    Uint8 mStartR;
    Uint8 mStartG;
    Uint8 mStartB;
    Uint8 mCode;
    Uint8 mForcedPriority;

    /** Allocate and initialize a Gouraud line-segment array. */
    CGPolyLine(Sint32 numSegments);
    /** Release the line-segment array and detach this effect. */
    virtual ~CGPolyLine();
    /** Enable semitransparency on all segments and the starting colour. */
    void SetSemiTransparent();
};

#endif // CGPOLYLINE_INC_H
