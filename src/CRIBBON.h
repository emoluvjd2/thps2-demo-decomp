// Shared declaration for history-backed ribbon effects.
#ifndef CRIBBON_INC_H
#define CRIBBON_INC_H

#include "TYPES.h"
#include "CNONRENDEREDBIT.h"
#include "CLINKED2ENDEDBIT.h"

/** One animated segment owned by a ribbon effect. */
struct CRibbonBit : CLinked2EndedBit {
    /** Make one segment. */
    CRibbonBit();
    /** Take the segment out of the list of drawn ones. */
    ~CRibbonBit();
    /** Advance the ribbon segment's animation frame. */
    void Move();
};

/** History-backed chain of animated ribbon segments. */
struct CRibbon : CNonRenderedBit {
    /** Segments, and the positions between the ends of one segment. */
    Sint32 mNumBits;
    Sint32 mPointsPerBit;
    /** Positions kept, and the place of the newest. */
    Sint32 mNumPoints;
    Sint32 mCurrent;
    CVector *mPoints;
    CRibbonBit **mBits;

    /** Construct a ribbon from position history and animated segments. */
    CRibbon(const CVector &pos, Sint32 numbits, Sint32 pointsperbit,
            char *pMiddleAnimName, char *pEndAnimName, Sint32 scale,
            Sint32 semitrans);
    /** Destroy the ribbon's animated segments and position history. */
    ~CRibbon();
    /** Apply one tint to every animated ribbon segment. */
    void SetTint(Uint8 r, Uint8 g, Uint8 b);
    /** Apply one scale to every animated ribbon segment. */
    void SetScale(Sint32 Scale);
    /** Advance the ribbon history to the supplied position. */
    void SetPos(CVector &pos);
};

#endif // CRIBBON_INC_H
