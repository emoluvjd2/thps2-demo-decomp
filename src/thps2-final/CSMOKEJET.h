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
struct SWidthWobble
{
    Sint32 TChange;
    Sint32 TargetWidth;
};

/**
 * Ten-point textured ribbon that blows smoke and can hurt what stands in it.
 * No level has one: nothing makes a smoke jet, and a scripted actor only
 * deletes the one it never got.
 */
struct CSmokeJet : CTexturedRibbon
{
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

    /** Remove the jet with its ribbon. */
    ~CSmokeJet();
};

#endif // CSMOKEJET_INC_H
