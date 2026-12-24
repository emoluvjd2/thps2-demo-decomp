// Shared transient-particle class declaration.
#ifndef THPS2_CSPARK_H
#define THPS2_CSPARK_H

#include "TYPES.h"
#include "CPIXEL.h"

/** Pixel spark with gravity, a floor height and a fading colour. */
struct CSpark : CPixel {
    u8 mFadeR;
    u8 mFadeG;
    u8 mFadeB;
    s32 mFloorY;

    CSpark(struct CVector &position, s32 velocity, s32 gravity, s32 life);
    ~CSpark();
    /** Advance the spark and fade its colour channels. */
    void Move();
};

#endif // THPS2_CSPARK_H
