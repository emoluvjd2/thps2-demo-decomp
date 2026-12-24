// Shared declaration for smoke-trail ribbon effects.
#ifndef CSMOKETRAIL_INC_H
#define CSMOKETRAIL_INC_H

#include "TYPES.h"
#include "CRIBBON.h"

/** Ribbon whose segments fade away before the effect dies. */
struct CSmokeTrail : CRibbon {
    s32 mFadeAway;

    /** Build a smoke trail and tint its ribbon segments. */
    CSmokeTrail(CVector &pos, s32 numbits, s32 r, s32 g, s32 b);
    /** Destroy the smoke trail and its inherited ribbon storage. */
    ~CSmokeTrail();
    /** Fade active segments and retire the trail when they are gone. */
    void Move();
};

#endif // CSMOKETRAIL_INC_H
