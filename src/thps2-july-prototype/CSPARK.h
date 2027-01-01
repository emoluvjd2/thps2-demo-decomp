// Declaration of the sparks that fall and fade.
#ifndef THPS2_CSPARK_H
#define THPS2_CSPARK_H

#include "TYPES.h"
#include "CPIXEL.h"

/** Pixel spark with gravity, a floor height and a fading color. */
struct CSpark : CPixel
{
    Uint8 mFadeR;
    Uint8 mFadeG;
    Uint8 mFadeB;
    /** Height the spark does not fall below, or 0 for none. */
    Sint32 mFloorY;

    /** Start a spark at a position with a random direction. */
    CSpark(CVector &pos, Sint32 vel, Sint32 gravity, Sint32 life);
    /** Take the spark off the screen. */
    ~CSpark();
    /** Advance the spark and fade its color channels. */
    void Move();
};

#endif // THPS2_CSPARK_H
