#ifndef THPS2_CFLATRIPPLE_H
#define THPS2_CFLATRIPPLE_H

#include "TYPES.h"
#include "SLINESEG.h"
#include "CPOLYLINE.h"

/** Expanding flat-ripple effect state. */
struct CFlatRipple : CPolyLine
{
    Uint8 mR;
    Uint8 mG;
    Uint8 mB;
    Sint32 mMaxRadius;
    Sint32 mRadius;
    Sint32 mGrowRate;
    Sint32 mAngle;

    /** Build a flat ripple and initialize its ring segments. */
    CFlatRipple(
        const CVector &position, Sint32 maxRadius,
        Uint8 red, Uint8 green, Uint8 blue,
        Sint32 numSegments, Sint32 growRate);
    /** Destroy the ripple and its inherited line-segment storage. */
    virtual ~CFlatRipple();
    /** Expand, fade, and rebuild this ripple for one frame. */
    virtual void Move();
};

#endif // THPS2_CFLATRIPPLE_H
