// LIGHT.cpp -- Level lights that spawn a wobbly glow near the skater.

#include "TYPES.h"
#include "globals.h"

#include "CBIT.h"
#include "CNONRENDEREDBIT.h"

#include "CGLOW.h"

#include "CWOBBLYGLOW.h"

#include "CLIGHT.h"

#include "BIT.h"

#include "CBODY.h"

// Externals
// MechList: the body list whose head supplies the skater position.
#include "MECHLIST.h"

// Functions

/**
 * Create a switched-on light with its glow radii, wobble amplitude, and
 * centre and fringe colours. The glow itself is spawned later by Move.
 *
 * @param Pos  World position of the light.
 * @param Node  Index of the trigger node that placed the light; stored in
 *              mLifetime.
 * @param ClipDist  Distance, in whole units, beyond which the light has no glow.
 * @param InnerRadius  Inner glow radius.
 * @param FringeRadius  Fringe (outer falloff) radius.
 * @param Amp  Wobble amplitude.
 * @param r0  Centre colour red.
 * @param g0  Centre colour green.
 * @param b0  Centre colour blue.
 * @param r1  Fringe colour red.
 * @param g1  Fringe colour green.
 * @param b1  Fringe colour blue.
 */
CLight::CLight(const CVector &Pos, Sint32 Node, Sint32 ClipDist,
               Sint32 InnerRadius, Sint32 FringeRadius, Sint32 Amp,
               Uint8 r0, Uint8 g0, Uint8 b0,
               Uint8 r1, Uint8 g1, Uint8 b1)
{
    mPos = Pos;
    mClipDist = ClipDist;
    mType = 2;
    mLifetime = Node;
    mOn = 1;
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
    if (mpGlow != 0)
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
    if (mOn)
    {
        Sint32 dx = (mPos.vx - MechList->mPos.vx) >> 12;
        if (dx < 0)
            dx = -dx;
        Sint32 dz = (mPos.vz - MechList->mPos.vz) >> 12;
        if (dz < 0)
            dz = -dz;
        Sint32 Dist;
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
