// Shared transient-particle class declaration.
#ifndef THPS2_CFLATBIT_H
#define THPS2_CFLATBIT_H

#include "TYPES.h"
#include "CFT4BIT.h"

/** Flat textured particle with a rotation angle and separate X and Y scales. */
struct CFlatBit : CFT4Bit {
    Sint16 mAngle;
    Sint16 mAngVel;
    Sint16 mAngAcc;
    Uint16 mAngFric;
    Uint32 mPostScale;
    Uint8 mForcedPriority;
    Uint8 mSemiTransparencyRate;
    Uint16 mCLUT;

    /** Construct and attach a flat textured particle. */
    CFlatBit();
    ~CFlatBit();
    /** Set the sprite rotation in 4096 units per turn. */
    void SetAngle(Sint16 angle)
    {
        mAngle = angle;
    }
};

#endif // THPS2_CFLATBIT_H
