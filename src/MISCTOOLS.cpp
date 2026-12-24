// The demo retains the Slider and CClass destructors. The other methods,
// names and signatures are inferred from the N64 and Dreamcast versions.
#include "TYPES.h"
#include "MISCTOOLS.h"

/** Start with zero acceleration and zero rate of change of acceleration. */
Slider::Slider() : A0(0), DerivA(0)
{
}

/** Store both endpoints before computing the motion coefficients. */
void Slider::SetEndpoints(Sint32 x0, Sint32 x1, Sint32 v0, Sint32 v1)
{
    X0 = x0;
    X1 = x1;
    V0 = v0;
    V1 = v1;
}

/**
 * Solve for the acceleration and its derivative over the unit interval.
 * @param duration Number of samples. Zero means the motion is already over.
 */
void Slider::SetDuration(Sint32 duration)
{
    TMax = duration;
    T = 0;
    DerivA = 6 * (V0 + V1 + 2 * (X0 - X1));
    A0 = V1 - V0 - DerivA / 2;
}

/**
 * Evaluate the cubic in fixed point, rounding down after each product.
 * The endpoint at TMax is excluded. Completion leaves X unchanged.
 * @return True if the motion was already complete before this call.
 */
bool Slider::Step()
{
    if (T == TMax)
        return true;

    const Sint32 FractionBits = 12;
    const Sint32 Unit = 1 << FractionBits;
    const Fixed32 t = T * Unit / TMax;
    X = DerivA * t / 6 + A0 * (Unit / 2);
    X = ((X * t) >> FractionBits) + V0 * Unit;
    X = (((X * t) >> FractionBits) + X0 * Unit) >> FractionBits;
    ++T;
    return false;
}
