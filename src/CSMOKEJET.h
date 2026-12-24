// Shared declaration of the textured smoke-jet effect.
#ifndef CSMOKEJET_INC_H
#define CSMOKEJET_INC_H

#include "TYPES.h"
#include "SMOKE.h"
#include "CTEXTUREDRIBBON.h"

/** One smoke-ribbon width target and the time remaining to reach it. */
struct SWidthWobble {
    Sint32 TChange;
    Sint32 TargetWidth;
};

/** Ten-point textured ribbon that animates and damages intersecting bodies. */
struct CSmokeJet : CTexturedRibbon {
    SWidthWobble mWidthWobble[SMOKE_POINT_COUNT];
    Sint32 mOrgX[SMOKE_POINT_COUNT];
    Sint32 mPhase[SMOKE_POINT_COUNT];
    Sint32 mFreq[SMOKE_POINT_COUNT];
    Sint32 mAmp[SMOKE_POINT_COUNT];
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
    ~CSmokeJet();
    /** Reposition every point along the smoke jet. */
    void SetPos(const CVector &Pos);
    /** Advance the smoke jet and apply collision-driven damage. */
    void Move();
};

#endif // CSMOKEJET_INC_H
