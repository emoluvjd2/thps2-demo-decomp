// Shared declaration for history-backed ribbon effects.
#ifndef CRIBBON_INC_H
#define CRIBBON_INC_H

#include "TYPES.h"
#include "CNONRENDEREDBIT.h"
#include "CLINKED2ENDEDBIT.h"

/** One animated segment owned by a ribbon effect. */
struct CRibbonBit : CLinked2EndedBit {
    CRibbonBit();
    ~CRibbonBit();
    /** Advance the ribbon segment's animation frame. */
    void Move();
};

/** History-backed chain of animated ribbon segments. */
struct CRibbon : CNonRenderedBit {
    s32 mNumBits;
    s32 mPointsPerBit;
    s32 mNumPoints;
    s32 mCurrent;
    CVector *mPoints;
    CRibbonBit **mBits;

    /** Construct a ribbon from position history and animated segments. */
    CRibbon(const CVector &pos, s32 numbits, s32 pointsperbit,
            char *pMiddleAnimName, char *pEndAnimName, s32 scale,
            s32 semitrans);
    /** Destroy the ribbon's animated segments and position history. */
    ~CRibbon();
    /** Apply one tint to every animated ribbon segment. */
    void SetTint(u8 r, u8 g, u8 b);
    /** Apply one scale to every animated ribbon segment. */
    void SetScale(s32 Scale);
    /** Advance the ribbon history to the supplied position. */
    void SetPos(CVector &pos);
};

#endif // CRIBBON_INC_H
