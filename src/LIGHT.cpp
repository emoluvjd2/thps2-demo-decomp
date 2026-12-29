// LIGHT.cpp -- Lights of a level: each has a wobbly glow while the skater is near.

#include "TYPES.h"
#include "globals.h"

#include "CBIT.h"

#include "CGLOW.h"

#include "CWOBBLYGLOW.h"

#include "CLIGHT.h"

#include "BIT.h"

#include "CBODY.h"

#include "MECHLIST.h"

/**
 * Create a switched-on light with its glow radii, wobble amplitude, and
 * center and fringe colors. The glow itself is spawned later by Move.
 *
 * @param Pos  World position of the light.
 * @param Node  Index of the trigger node that placed the light; stored in
 *              mLifetime.
 * @param ClipDist  Distance, in whole units, beyond which the light has no glow.
 * @param InnerRadius  Inner glow radius.
 * @param FringeRadius  Fringe (outer falloff) radius.
 * @param Amp  Wobble amplitude.
 * @param r0  Center color red.
 * @param g0  Center color green.
 * @param b0  Center color blue.
 * @param r1  Fringe color red.
 * @param g1  Fringe color green.
 * @param b1  Fringe color blue.
 */
CLight::CLight(const CVector &Pos, Sint32 Node, Sint32 ClipDist,
               Sint32 InnerRadius, Sint32 FringeRadius, Sint32 Amp,
               Uint8 r0, Uint8 g0, Uint8 b0,
               Uint8 r1, Uint8 g1, Uint8 b1)
{
    mPos = Pos;
    mClipDist = ClipDist;
    mType = BITTYPE_LIGHT;
    mLifetime = Node;
    SwitchOn();
    mInnerRadius = InnerRadius;
    mFringeRadius = FringeRadius;
    mr0 = r0;
    mg0 = g0;
    mb0 = b0;
    mr1 = r1;
    mg1 = g1;
    mb1 = b1;
    mAmp = Amp;
}

/**
 * Delete the light's glow, if it has one.
 */
CLight::~CLight()
{
    delete mpGlow;
}

/**
 * Keep the light's glow in step with the skater.  The distance to the first
 * body in MechList is approximated from the X and Z separations (the larger
 * plus half the smaller, in whole units).  Within the clip distance a
 * protected wobbly glow is spawned if there is none and its angle is set from
 * the distance; out of range, or with the light switched off, the glow is
 * deleted.
 */
void CLight::Move()
{
    Sint32 dx;
    Sint32 dz;
    Sint32 Dist;

    if (mOn)
    {
        dx = (mPos.vx - MechList->mPos.vx) >> FRACBITS;
        if (dx < 0)
            dx = -dx;
        dz = (mPos.vz - MechList->mPos.vz) >> FRACBITS;
        if (dz < 0)
            dz = -dz;
        if (dx < dz)
        {
            Dist = dz + dx / 2;
        }
        else
        {
            Dist = dx + dz / 2;
        }
        if (Dist < mClipDist)
        {
            if (mpGlow == 0)
            {
                UseCacheForBits = 0;
                mpGlow = new CWobblyGlow(
                    mPos, mInnerRadius, mFringeRadius, mAmp,
                    mr0, mg0, mb0, mr1, mg1, mb1);
                UseCacheForBits = 1;
                mpGlow->mProtected = 1;
            }
            mpGlow->mAngle = Dist * 10 / 16;
            return;
        }
    }

    if (mpGlow != 0)
    {
        delete mpGlow;
        mpGlow = 0;
    }
}
