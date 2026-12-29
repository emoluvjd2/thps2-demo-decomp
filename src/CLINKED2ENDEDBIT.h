#ifndef CLINKED2ENDEDBIT_INC_H
#define CLINKED2ENDEDBIT_INC_H

#include "CFT4BIT.h"

/** Textured particle whose ends follow separate world positions. */
struct CLinked2EndedBit : CFT4Bit {
    /** Ribbon texture orientation and endpoint reuse in mBitFlags. */
    enum {
        FLIP = 1, FLIP90 = 2,
        STARTSEG = 16, LOOPSEG = 32
    };

    CVector mEndPosA;
    CVector mEndPosB;

    /** Start as a member of the list of these bits. */
    CLinked2EndedBit();
    /** Leave the list. */
    ~CLinked2EndedBit();
};

#endif // CLINKED2ENDEDBIT_INC_H
