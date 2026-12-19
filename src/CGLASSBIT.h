// Shared transient-particle class declaration.
#ifndef THPS2_CGLASSBIT_H
#define THPS2_CGLASSBIT_H

#include "CBIT.h"

/** Glass fragment: a coloured triangle that falls, bounces and fades. */
struct CGlassBit : CBit {
    struct CVector mPosA;
    struct CVector mPosB;
    struct CVector mPosC;
    int mGroundY;
    unsigned char mDefaultR;
    unsigned char mDefaultG;
    unsigned char mDefaultB;
    unsigned char mR;
    unsigned char mG;
    unsigned char mB;
    unsigned char mFadeRate;

    /** Construct a moving glass triangle with randomized corners. */
    CGlassBit(const CVector &Pos, const CVector &Vel, int GroundY,
              unsigned char r, unsigned char g, unsigned char b,
              int dx, int dy, int dz);
    ~CGlassBit();
    /** Advance fragment physics and its bounce/fade lifecycle. */
    void Move();
};

#endif // THPS2_CGLASSBIT_H
