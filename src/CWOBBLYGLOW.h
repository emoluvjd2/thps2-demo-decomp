// Shared declaration of one oscillating radial glow.
#ifndef CWOBBLYGLOW_INC_H
#define CWOBBLYGLOW_INC_H

#include "TYPES.h"
#include "CGLOW.h"

struct CVector;

/** Glow whose radial sections oscillate independently over time. */
struct CWobblyGlow : CGlow {
    s32 mInc[8];
    s32 mT[8];
    s32 mAmplitude;
    s32 mInnerRadius;

    /** Construct and seed an oscillating glow. */
    CWobblyGlow(
        const CVector &Pos, s32 InnerRadius, s32 FringeRadius, s32 Amp,
        u8 r0, u8 g0, u8 b0,
        u8 r1, u8 g1, u8 b1);
    /** Destroy the oscillating glow and its radial base. */
    ~CWobblyGlow() {}
    /** Advance every section's wobble phase and radius. */
    void Move();
};

#endif // CWOBBLYGLOW_INC_H
