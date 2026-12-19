// Shared transient-particle class declaration.
#ifndef THPS2_CSPARK_H
#define THPS2_CSPARK_H

#include "CPIXEL.h"

/** Pixel spark with gravity, a floor height and a fading colour. */
struct CSpark : CPixel {
    unsigned char mFadeR;
    unsigned char mFadeG;
    unsigned char mFadeB;
    int mFloorY;

    CSpark(struct CVector &position, int velocity, int gravity, int life);
    ~CSpark();
    /** Advance the spark and fade its colour channels. */
    void Move();
};

#endif // THPS2_CSPARK_H
