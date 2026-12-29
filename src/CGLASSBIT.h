// Declaration of the splinters of broken glass.
#ifndef THPS2_CGLASSBIT_H
#define THPS2_CGLASSBIT_H

#include "TYPES.h"
#include "CBIT.h"

/** Glass fragment: a colored triangle that falls, bounces and fades. */
struct CGlassBit : CBit {
    CVector mPosA;
    CVector mPosB;
    CVector mPosC;
    Sint32 mGroundY;
    Uint8 mDefaultR;
    Uint8 mDefaultG;
    Uint8 mDefaultB;
    Uint8 mR;
    Uint8 mG;
    Uint8 mB;
    Uint8 mFadeRate;

    /** Construct a moving glass triangle with randomized corners. */
    CGlassBit(const CVector &Pos, const CVector &Vel, Sint32 GroundY,
              Uint8 r, Uint8 g, Uint8 b,
              Sint32 dx, Sint32 dy, Sint32 dz);
    /** Take the fragment off the list of glass bits. */
    ~CGlassBit();
    /** Advance fragment physics and its bounce/fade lifecycle. */
    void Move();
};

#endif // THPS2_CGLASSBIT_H
