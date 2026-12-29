#ifndef THPS2_CMOTIONBLURIMMORTAL_H
#define THPS2_CMOTIONBLURIMMORTAL_H

#include "CMOTIONBLUR.h"

/** Motion blur that persists through scale and color decay. */
struct CMotionBlurImmortal : CMotionBlur {
    /** Destroy the blur. */
    ~CMotionBlurImmortal();
    /** Advance the immortal blur without retiring it on shrink or fade. */
    void Move();
};

#endif // THPS2_CMOTIONBLURIMMORTAL_H
