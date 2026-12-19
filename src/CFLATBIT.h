// Shared transient-particle class declaration.
#ifndef THPS2_CFLATBIT_H
#define THPS2_CFLATBIT_H

#include "CFT4BIT.h"

/** Flat textured particle with a rotation angle and separate X and Y scales. */
struct CFlatBit : CFT4Bit {
    short mAngle;
    short mAngVel;
    short mAngAcc;
    unsigned short mAngFric;
    unsigned int mPostScale;
    unsigned char mForcedPriority;
    unsigned char mSemiTransparencyRate;
    unsigned short mCLUT;

    /** Construct and attach a flat textured particle. */
    CFlatBit();
    ~CFlatBit();
};

#endif // THPS2_CFLATBIT_H
