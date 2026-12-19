// Shared declaration for the generated line effect.
#ifndef CGLINE_INC_H
#define CGLINE_INC_H

#include "CBIT.h"

/** Two-colour world-space line state. */
struct CGLine : CBit {
    unsigned int mCodeBGR0;
    unsigned int mPadBGR1;
    CVector mStart;
    CVector mEnd;

    /** Construct and attach a generated line. */
    CGLine();
    /** Detach and destroy a generated line. */
    virtual ~CGLine();
};

#endif // CGLINE_INC_H
