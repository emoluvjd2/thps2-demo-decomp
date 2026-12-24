// Shared transient-particle class declaration.
#ifndef THPS2_CGLASSBIT_H
#define THPS2_CGLASSBIT_H

#include "TYPES.h"
#include "CBIT.h"

/** Glass fragment: a coloured triangle that falls, bounces and fades. */
struct CGlassBit : CBit {
    struct CVector mPosA;
    struct CVector mPosB;
    struct CVector mPosC;
    s32 mGroundY;
    u8 mDefaultR;
    u8 mDefaultG;
    u8 mDefaultB;
    u8 mR;
    u8 mG;
    u8 mB;
    u8 mFadeRate;

    /** Construct a moving glass triangle with randomized corners. */
    CGlassBit(const CVector &Pos, const CVector &Vel, s32 GroundY,
              u8 r, u8 g, u8 b,
              s32 dx, s32 dy, s32 dz);
    ~CGlassBit();
    /** Advance fragment physics and its bounce/fade lifecycle. */
    void Move();
};

#endif // THPS2_CGLASSBIT_H
