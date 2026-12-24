// Shared transient-particle class declaration.
#ifndef THPS2_CFLATBIT_H
#define THPS2_CFLATBIT_H

#include "TYPES.h"
#include "CFT4BIT.h"

/** Flat textured particle with a rotation angle and separate X and Y scales. */
struct CFlatBit : CFT4Bit {
    s16 mAngle;
    s16 mAngVel;
    s16 mAngAcc;
    u16 mAngFric;
    u32 mPostScale;
    u8 mForcedPriority;
    u8 mSemiTransparencyRate;
    u16 mCLUT;

    /** Construct and attach a flat textured particle. */
    CFlatBit();
    ~CFlatBit();
    /** Set the sprite rotation in 4096 units per turn. */
    void SetAngle(s16 angle)
    {
        mAngle = angle;
    }
};

#endif // THPS2_CFLATBIT_H
