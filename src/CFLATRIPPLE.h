#ifndef THPS2_CFLATRIPPLE_H
#define THPS2_CFLATRIPPLE_H

#include "TYPES.h"
#include "SLINESEG.h"
#include "CPOLYLINE.h"

/** Expanding flat-ripple effect state. */
struct CFlatRipple : CPolyLine
{
    u8 mR;
    u8 mG;
    u8 mB;
    s32 mMaxRadius;
    s32 mRadius;
    s32 mGrowRate;
    s32 mAngle;

    /** Build a flat ripple and initialize its ring segments. */
    CFlatRipple(
        const CVector &position, s32 maxRadius,
        u8 red, u8 green, u8 blue,
        s32 numSegments, s32 growRate);
    /** Destroy the ripple and its inherited line-segment storage. */
    virtual ~CFlatRipple();
    /** Expand, fade, and rebuild this ripple for one frame. */
    virtual void Move();
};

#endif // THPS2_CFLATRIPPLE_H
