#ifndef THPS2_CFLATRIPPLE_H
#define THPS2_CFLATRIPPLE_H

#include "TYPES.h"
#include "SLINESEG.h"
#include "CPOLYLINE.h"

/** A ring that grows flat on the ground and fades. */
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
        const CVector &Pos, Sint32 MaxRadius,
        Uint8 r, Uint8 g, Uint8 b,
        Sint32 NumSegs, Sint32 GrowRate);
    /** Destroy the ripple and its inherited line-segment storage. */
    virtual ~CFlatRipple();
    /** Expand, fade, and rebuild this ripple for one frame. */
    virtual void Move();
};

#endif // THPS2_CFLATRIPPLE_H
