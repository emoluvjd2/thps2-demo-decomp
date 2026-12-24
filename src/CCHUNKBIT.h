// Shared declaration for textured shatter chunks.
#ifndef CCHUNKBIT_INC_H
#define CCHUNKBIT_INC_H

#include "TYPES.h"
#include "CBIT.h"
#include "CSVECTOR.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

/** Four-corner textured chunk in model-local and world space. */
struct CChunkBit : CBit {
    SVECTOR mPosA;
    SVECTOR mPosB;
    SVECTOR mPosC;
    SVECTOR mPosD;
    struct CVector mWorldPosA;
    struct CVector mWorldPosB;
    struct CVector mWorldPosC;
    struct CVector mWorldPosD;
    struct CSVector mAngles;
    Uint32 mClutV0U0;
    Uint32 mTPageV1U1;
    Uint16 mV2U2;
    Uint16 mV3U3;
    Uint32 mB0G0R0;
    Uint32 mB1G1R1;
    Uint32 mB2G2R2;
    Uint32 mB3G3R3;
    Uint32 mTexWin;

    /** Build a textured chunk from three triangle corners. */
    CChunkBit(const struct CSVector &a, const struct CSVector &b,
              const struct CSVector &c);
    /** Detach and destroy a textured chunk. */
    ~CChunkBit();
    /** Set the packed colours for all four chunk vertices. */
    void SetRGB(Uint8 r, Uint8 g, Uint8 b);
    /** Set the chunk texture page, CLUT, and UV coordinates. */
    void SetUVs(Uint16 clut, Uint16 tpage,
                Uint8 u0, Uint8 v0,
                Uint8 u1, Uint8 v1,
                Uint8 u2, Uint8 v2);
    /** Transform the four model-local corners into world space. */
    void CalculateWorldCoords();
};

#endif // CCHUNKBIT_INC_H
