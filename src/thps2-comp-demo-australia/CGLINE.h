// A line in the world with a color at each end.
#ifndef CGLINE_INC_H
#define CGLINE_INC_H

#include "TYPES.h"
#include "CBIT.h"

/** A line between two points, shaded from one color to another. */
struct CGLine : CBit
{
    Uint32 mCodeBGR0;
    Uint32 mPadBGR1;
    CVector mStart;
    CVector mEnd;

    /** Start a gray line and put it on the list of lines. */
    CGLine();
    /** Take the line off the list. */
    virtual ~CGLine();
};

#endif // CGLINE_INC_H
