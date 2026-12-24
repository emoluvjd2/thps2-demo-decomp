// Shared declaration for the motion-blur particle.
#ifndef CMOTIONBLUR_INC_H
#define CMOTIONBLUR_INC_H

#include "TYPES.h"
#include "CFLATBIT.h"

/** Flat textured particle used for motion-blur effects. */
struct CMotionBlur : CFlatBit {
    /** Construct a blur from its position, velocity, animation, and fades. */
    CMotionBlur(const CVector &position, CVector &velocity,
                char *animation, Sint32 initialScale,
                Sint32 scaleDecay, Sint32 tintDecay);
    /** Destroy a motion-blur particle. */
    ~CMotionBlur();
    /** Advance the blur and apply its shrink/fade lifecycle. */
    void Move();
};

#endif // CMOTIONBLUR_INC_H
