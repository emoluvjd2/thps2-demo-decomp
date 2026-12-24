// Shared transient-particle class declaration.
#ifndef THPS2_CSPARK_H
#define THPS2_CSPARK_H

#include "TYPES.h"
#include "CPIXEL.h"

/** Pixel spark with gravity, a floor height and a fading colour. */
struct CSpark : CPixel {
    Uint8 mFadeR;
    Uint8 mFadeG;
    Uint8 mFadeB;
    Sint32 mFloorY;

    CSpark(struct CVector &position, Sint32 velocity, Sint32 gravity, Sint32 life);
    ~CSpark();
    /** Advance the spark and fade its colour channels. */
    void Move();
};

#endif // THPS2_CSPARK_H
