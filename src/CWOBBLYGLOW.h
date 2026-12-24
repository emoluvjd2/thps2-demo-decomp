// Shared declaration of one oscillating radial glow.
#ifndef CWOBBLYGLOW_INC_H
#define CWOBBLYGLOW_INC_H

#include "TYPES.h"
#include "CGLOW.h"

struct CVector;

/** Glow whose radial sections oscillate independently over time. */
struct CWobblyGlow : CGlow {
    Sint32 mInc[8];
    Sint32 mT[8];
    Sint32 mAmplitude;
    Sint32 mInnerRadius;

    /** Construct and seed an oscillating glow. */
    CWobblyGlow(
        const CVector &Pos, Sint32 InnerRadius, Sint32 FringeRadius, Sint32 Amp,
        Uint8 r0, Uint8 g0, Uint8 b0,
        Uint8 r1, Uint8 g1, Uint8 b1);
    /** Destroy the oscillating glow and its radial base. */
    ~CWobblyGlow() {}
    /** Advance every section's wobble phase and radius. */
    void Move();
};

#endif // CWOBBLYGLOW_INC_H
