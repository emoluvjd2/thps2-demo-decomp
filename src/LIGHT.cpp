// LIGHT.cpp -- Level lights that spawn a wobbly glow near the skater.
// Object: LIGHT.CPP, text 0x8002F7F0-0x8002F964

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
 * Address:   0x8002F7F0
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
CLight::CLight(const CVector &Pos, int Node, int ClipDist,
               int InnerRadius, int FringeRadius, int Amp,
               unsigned char r0, unsigned char g0, unsigned char b0,
               unsigned char r1, unsigned char g1, unsigned char b1)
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
 *
 * Address:   0x8002F8F0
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
 *
 * Address:   0x8002F964
 */
void CLight::Move()
{
    if (mOn == 0)
        goto cleanup;
    {
        int dx = (mPos.vx -
                  MechList->mPos.vx) >> 12;
        if (dx < 0)
            dx = -dx;
        int dz = (mPos.vz -
                  MechList->mPos.vz) >> 12;
        if (dz < 0)
            dz = -dz;
        int Dist;
        if (dx < dz)
        {
            Dist = dz + dx / 2;
        }
        else
        {
            Dist = dx + dz / 2;
        }
        if (Dist >= mClipDist)
            goto cleanup;
        if (mpGlow == 0)
        {
            UseCacheForBits = 0;
            CWobblyGlow *obj = new CWobblyGlow(
                mPos, mInnerRadius, mFringeRadius, mAmp,
                mr0, mg0, mb0, mr1, mg1, mb1);
            mpGlow = obj;
            UseCacheForBits = 1;
            obj->mProtected = 1;
        }
        mpGlow->mAngle = Dist * 10 / 16;
    }
    return;

cleanup:
    {
        if (mpGlow != 0)
        {
            delete mpGlow;
            mpGlow = 0;
        }
    }
    return;
}
