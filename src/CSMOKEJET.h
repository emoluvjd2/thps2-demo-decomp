// Shared declaration of the textured smoke-jet effect.
#ifndef CSMOKEJET_INC_H
#define CSMOKEJET_INC_H

#include "TYPES.h"
#include "SMOKE.h"
#include "CTEXTUREDRIBBON.h"

/** One smoke-ribbon width target and the time remaining to reach it. */
struct SWidthWobble {
    s32 TChange;
    s32 TargetWidth;
};

/** Ten-point textured ribbon that animates and damages intersecting bodies. */
struct CSmokeJet : CTexturedRibbon {
    SWidthWobble mWidthWobble[SMOKE_POINT_COUNT];
    s32 mOrgX[SMOKE_POINT_COUNT];
    s32 mPhase[SMOKE_POINT_COUNT];
    s32 mFreq[SMOKE_POINT_COUNT];
    s32 mAmp[SMOKE_POINT_COUNT];
    u8 mScrollSpeed;
    u8 mDamageBaddies;
    u16 mDamage;
    u16 mDamageTimer;
    CSVector mAngles;
    s32 mLength;

    /** Construct and initialize a textured smoke jet. */
    CSmokeJet(
        const CVector &BasePos, const CSVector &Angles, s32 Length,
        u16 Duration, s32 Damage, s32 r, s32 g, s32 b,
        u8 ScrollSpeed, u32 Checksum);
    ~CSmokeJet();
    /** Reposition every point along the smoke jet. */
    void SetPos(const CVector &Pos);
    /** Advance the smoke jet and apply collision-driven damage. */
    void Move();
};

#endif // CSMOKEJET_INC_H
