// Declaration of the textured smoke jet.
#ifndef CSMOKEJET_INC_H
#define CSMOKEJET_INC_H

#include "TYPES.h"
#include "SMOKE.h"
#include "CTEXTUREDRIBBON.h"

/**
 * The width that a point of the jet grows or shrinks to, and in which frame of
 * the wobble it gets another one.
 */
struct SWidthWobble {
    Sint32 TChange;
    Sint32 TargetWidth;
};

/** Ten-point textured ribbon that blows smoke and can hurt what stands in it. */
struct CSmokeJet : CTexturedRibbon {
    SWidthWobble mWidthWobble[SMOKE_NUMPOINTS];
    Sint32 mOrgX[SMOKE_NUMPOINTS];
    Sint32 mPhase[SMOKE_NUMPOINTS];
    Sint32 mFreq[SMOKE_NUMPOINTS];
    Sint32 mAmp[SMOKE_NUMPOINTS];
    Uint8 mScrollSpeed;
    Uint8 mDamageBaddies;
    Uint16 mDamage;
    Uint16 mDamageTimer;
    CSVector mAngles;
    Sint32 mLength;

    /** Construct and initialize a textured smoke jet. */
    CSmokeJet(
        const CVector &BasePos, const CSVector &Angles, Sint32 Length,
        Uint16 Duration, Sint32 Damage, Sint32 r, Sint32 g, Sint32 b,
        Uint8 ScrollSpeed, Uint32 Checksum);
    /** Remove the jet with its ribbon. */
    ~CSmokeJet();
    /** Reposition every point along the smoke jet. */
    void SetPos(const CVector &Pos);
    /** Advance the smoke jet and apply collision-driven damage. */
    void Move();
};

#endif // CSMOKEJET_INC_H
