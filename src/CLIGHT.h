// Shared declaration of one dynamic non-rendered light.
#ifndef CLIGHT_INC_H
#define CLIGHT_INC_H

#include "TYPES.h"
#include "CNONRENDEREDBIT.h"
#include "CWOBBLYGLOW.h"

/** Dynamic non-rendered light owning an optional wobbling glow. */
struct CLight : CNonRenderedBit {
    Sint32 mInnerRadius;
    Sint32 mFringeRadius;
    Uint8 mr0;
    Uint8 mg0;
    Uint8 mb0;
    Uint8 mr1;
    Uint8 mg1;
    Uint8 mb1;
    Uint8 mOn;
    Sint32 mAmp;
    Sint32 mClipDist;
    CWobblyGlow *mpGlow;

    /** Construct one dynamic light from its node and glow parameters. */
    CLight(const CVector &Pos, Sint32 Node, Sint32 ClipDist,
           Sint32 InnerRadius, Sint32 FringeRadius, Sint32 Amp,
           Uint8 r0, Uint8 g0, Uint8 b0,
           Uint8 r1, Uint8 g1, Uint8 b1);
    /** Destroy the owned glow and the non-rendered-light base. */
    virtual ~CLight();
    /** Switch the light on. */
    void SwitchOn() { mOn = 1; }
    /** Switch the light off. */
    void SwitchOff() { mOn = 0; }
    /** Update visibility and the owned glow. */
    virtual void Move();
};

#endif // CLIGHT_INC_H
