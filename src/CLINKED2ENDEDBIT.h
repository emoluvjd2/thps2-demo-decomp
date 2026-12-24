#ifndef CLINKED2ENDEDBIT_INC_H
#define CLINKED2ENDEDBIT_INC_H

#include "CFT4BIT.h"

/** Textured particle whose ends follow separate world positions. */
struct CLinked2EndedBit : CFT4Bit {
    /** Ribbon texture orientation and endpoint reuse in mBitFlags. */
    enum {
        FlipAcrossRibbon = 1, SwapRibbonAxes = 2,
        StartRibbonLoop = 16, CloseRibbonLoop = 32
    };

    struct CVector mEndPosA;
    struct CVector mEndPosB;

    /** Construct and attach a linked two-ended transient bit. */
    CLinked2EndedBit();
    ~CLinked2EndedBit();
};

#endif // CLINKED2ENDEDBIT_INC_H
