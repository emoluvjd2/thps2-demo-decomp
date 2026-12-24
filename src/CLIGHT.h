// Shared declaration of one dynamic non-rendered light.
#ifndef CLIGHT_INC_H
#define CLIGHT_INC_H

#include "TYPES.h"
#include "CNONRENDEREDBIT.h"
#include "CWOBBLYGLOW.h"

/** Dynamic non-rendered light owning an optional wobbling glow. */
struct CLight : CNonRenderedBit {
    s32 mInnerRadius;
    s32 mFringeRadius;
    u8 mr0;
    u8 mg0;
    u8 mb0;
    u8 mr1;
    u8 mg1;
    u8 mb1;
    u8 mOn;
    s32 mAmp;
    s32 mClipDist;
    CWobblyGlow *mpGlow;

    /** Construct one dynamic light from its node and glow parameters. */
    CLight(const CVector &Pos, s32 Node, s32 ClipDist,
           s32 InnerRadius, s32 FringeRadius, s32 Amp,
           u8 r0, u8 g0, u8 b0,
           u8 r1, u8 g1, u8 b1);
    /** Destroy the owned glow and the non-rendered-light base. */
    virtual ~CLight();
    /** Update visibility and the owned glow. */
    virtual void Move();
};

#endif // CLIGHT_INC_H
