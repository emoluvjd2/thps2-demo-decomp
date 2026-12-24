// Shared declaration for flat-colour polyline effects.
#ifndef CPOLYLINE_INC_H
#define CPOLYLINE_INC_H

#include "TYPES.h"
#include "CBIT.h"
#include "SLINESEG.h"

/** Flat-colour line segments carried by the transient-bit system. */
struct CPolyLine : CBit {
    Uint8 mForcedPriority;
    Sint32 mNumSegs;
    SLineSeg *mSegs;
    struct CVector mStart;

    /** Allocate and initialize a line-segment array. */
    CPolyLine(Sint32 numSegments);
    /** Release the line-segment array and detach this effect. */
    virtual ~CPolyLine();
    /** Enable semitransparency on every packed segment command. */
    void SetSemiTransparent();
};

#endif // CPOLYLINE_INC_H
