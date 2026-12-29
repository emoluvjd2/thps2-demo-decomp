#ifndef THPS2_CGENPOLY_H
#define THPS2_CGENPOLY_H

#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "CBIT.h"
#include "CSVECTOR.h"
#include "CVECTOR.h"

/** General world-space particle polygon. */
struct CGenPoly : CBit {
    Uint16 mGouraud;
    Uint16 mPad;
    SVECTOR mPosA;
    SVECTOR mPosB;
    SVECTOR mPosC;
    SVECTOR mPosD;
    CVector mWorldPosA;
    CVector mWorldPosB;
    CVector mWorldPosC;
    CVector mWorldPosD;
    CSVector mAngles;
    Uint32 mClutV0U0;
    Uint32 mTPageV1U1;
    Uint16 mV2U2;
    Uint16 mV3U3;
    Uint32 mB0G0R0;
    Uint32 mPadB1G1R1;
    Uint32 mPadB2G2R2;
    Uint32 mPadB3G3R3;
    Uint32 mTexWin;

    /** Destroy the polygon. */
    ~CGenPoly();
};

#endif // THPS2_CGENPOLY_H
