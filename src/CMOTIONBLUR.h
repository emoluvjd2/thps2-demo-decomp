// Shared declaration for the motion-blur particle.
#ifndef CMOTIONBLUR_INC_H
#define CMOTIONBLUR_INC_H

#include "TYPES.h"
#include "CFLATBIT.h"

/** Flat textured particle used for motion-blur effects. */
struct CMotionBlur : CFlatBit {
    /** Start a blur that shrinks and fades by a fixed amount in every frame. */
    CMotionBlur(const CVector &pos, CVector &vel, char *pAnimName,
                Sint32 initialscale, Sint32 scaledecay, Sint32 transdecay);
    /** Destroy a motion-blur particle. */
    ~CMotionBlur();
    /** Move, shrink and fade the blur. */
    void Move();
};

#endif // CMOTIONBLUR_INC_H
