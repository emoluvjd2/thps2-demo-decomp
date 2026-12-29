// Shared declaration for textured shatter chunks.
#ifndef CCHUNKBIT_INC_H
#define CCHUNKBIT_INC_H

#include "TYPES.h"
#include "CBIT.h"
#include "CSVECTOR.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

/** Piece of something that broke: four corners, in the space of the piece and in the world. */
struct CChunkBit : CBit {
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
    /** Nothing uses this: a face has three corners. */
    Uint16 mV3U3;
    Uint32 mB0G0R0;
    Uint32 mB1G1R1;
    Uint32 mB2G2R2;
    Uint32 mB3G3R3;
    Uint32 mTexWin;

    /** Build a textured chunk from three triangle corners. */
    CChunkBit(const CSVector &a, const CSVector &b,
              const CSVector &c);
    /** Detach and destroy a textured chunk. */
    ~CChunkBit();
    /** Set the colors of the four faces: one as given, the others darker by chance. */
    void SetRGB(Uint8 r, Uint8 g, Uint8 b);
    /** Set the texture that every face shows. */
    void SetUVs(Uint16 Clut, Uint16 TPage,
                Uint8 u0, Uint8 v0,
                Uint8 u1, Uint8 v1,
                Uint8 u2, Uint8 v2);
    /** Set the texture window. */
    void SetTexWin(Uint32 TexWin) { mTexWin = TexWin; }
    /** Transform the four model-local corners into world space. */
    void CalculateWorldCoords();
};

#endif // CCHUNKBIT_INC_H
