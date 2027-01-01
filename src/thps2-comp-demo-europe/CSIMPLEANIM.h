#ifndef THPS2_CSIMPLEANIM_H
#define THPS2_CSIMPLEANIM_H

#include "TYPES.h"
#include "CFLATBIT.h"

/** Flat particle with an animation that ends, loops or stops at its last frame. */
struct CSimpleAnim : CFlatBit
{
    Sint32 mDie;
    Sint32 mDieFrame;

    /** Destroy the particle. */
    ~CSimpleAnim();
    /** Advance the animation; with mDie set the particle dies at mDieFrame. */
    void Move();
};

#endif // THPS2_CSIMPLEANIM_H
