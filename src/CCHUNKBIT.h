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
    u32 mClutV0U0;
    u32 mTPageV1U1;
    u16 mV2U2;
    u16 mV3U3;
    u32 mB0G0R0;
    u32 mB1G1R1;
    u32 mB2G2R2;
    u32 mB3G3R3;
    u32 mTexWin;

    /** Build a textured chunk from three triangle corners. */
    CChunkBit(const struct CSVector &a, const struct CSVector &b,
              const struct CSVector &c);
    /** Detach and destroy a textured chunk. */
    ~CChunkBit();
    /** Set the packed colours for all four chunk vertices. */
    void SetRGB(u8 r, u8 g, u8 b);
    /** Set the chunk texture page, CLUT, and UV coordinates. */
    void SetUVs(u16 clut, u16 tpage,
                u8 u0, u8 v0,
                u8 u1, u8 v1,
                u8 u2, u8 v2);
    /** Transform the four model-local corners into world space. */
    void CalculateWorldCoords();
};

#endif // CCHUNKBIT_INC_H
