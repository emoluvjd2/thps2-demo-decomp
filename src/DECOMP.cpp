// DECOMP.cpp -- Animation stream decompression and bone-matrix calculation.

#include "TYPES.h"
#include "DECOMP.h"
#include "ANIMFILE.h"
#include "MEM.h"
#include "M3DUTILS.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "gte_extensions.h"
#include "PSXREGION.h"
#include "PSXFILE.h"
#include "CSUPER.h"

// TweenBuffer, which M3dUtils_InBetween fills with interpolated matrices.
#include "TWEENBUFFER.h"

// M3dMaths_RotMatrixYXZ, which builds a rotation matrix from Euler angles.
#include "M3DMATHS.h"

/** One bone's Euler angles and pivot for one decompressed animation frame. */
struct SEulerPivot {
    Sint16 vx;
    Sint16 vy;
    Sint16 vz;
    Sint16 px;
    Sint16 py;
    Sint16 pz;
};

/** Pose layout, root marker and the three stream modes without signed deltas. */
enum {
    DECOMP_COMPONENTS_PER_BONE = sizeof(SEulerPivot) / sizeof(Sint16),
    DECOMP_NO_ROOT_MODEL = 0xFFFF,
    DECOMP_ABSOLUTE = 0,
    DECOMP_REPEAT = 14,
    DECOMP_ZERO = 15
};

/** Set a bone matrix's rotation from the bone's Euler angles. */
static inline void Decomp_SetRotation(SEulerPivot *pEulerPivot, SMatrix *pMat)
{
    M3dMaths_RotMatrixYXZ((SVECTOR *)pEulerPivot,
                          (MATRIX *)pMat);
}

/** Read the index'th 32-bit word at pMat, for loading into the GTE. */
static inline Sint32 Decomp_PackedWord(const void *pMat, Sint32 index = 0)
{
    return ((const Sint32 *)pMat)[index];
}

/** Locate the Euler-frame storage packed after an object's matrix array. */
static inline SEulerPivot *Decomp_EulerFrames(
    SMatrix *matrices, Uint32 NumModels)
{
    return (SEulerPivot *)(matrices + NumModels);
}

/**
 * Decode one component across the clip, advancing StepSize shorts per frame.
 * The first byte holds the key interval minus one in its
 * high nibble and the compression mode in its low nibble.  Modes 0-13 start
 * with a 16-bit key value; mode 0 stores each later key as a 16-bit value and
 * modes 1-13 store it as a signed delta of mode + 1 bits, packed most
 * significant bit first and padded to a whole byte at the end.  Values
 * between keys are linearly interpolated, with a shorter final segment when
 * the stream length does not divide evenly.  Mode 14 repeats one 16-bit value;
 * mode 15 fills the stream with zeroes.
 *
 * @param pSource  Start of the compressed component stream.
 * @param pDest  First destination component to populate.
 * @param StepSize  Stride, in 16-bit elements, between destination values.
 * @param StreamLength  Number of values to decode.
 * @return The first unread byte in the compressed stream.
 */
Uint8 *DecompressStream(
    Uint8 *pSource, Sint16 *pDest, Sint32 StepSize, Sint32 StreamLength)
{
    Uint8 Type;
    Sint32 Interval;
    Sint32 Segs;
    Sint32 RemainderLength;
    Sint32 Bits;
    Sint32 Val;
    Sint32 Off;

    Type = *pSource++;
    Interval = (Type >> 4) + 1;
    Type &= 0xF;

    if (Interval >= 2) {
        Segs = (StreamLength - 1) / Interval;
        RemainderLength = StreamLength - 1 - Segs * Interval;
    } else {
        Segs = StreamLength - 1;
        RemainderLength = 0;
    }

    switch (Type) {
    case DECOMP_ABSOLUTE: {
        // Absolute keys are signed little-endian halfwords.
        Sint16 v = *pSource++;
        v += *pSource++ << 8;
        *pDest = v;
        pDest += StepSize;

        for (Sint32 i = 0; i < Segs; ++i) {
            Sint16 NewVal = *pSource++;
            NewVal += *pSource++ << 8;
            Sint16 Inc = (NewVal - v) / Interval;
            for (Sint32 j = 0; j < Interval - 1; ++j) {
                v += Inc;
                *pDest = v;
                pDest += StepSize;
            }
            v = NewVal;
            *pDest = v;
            pDest += StepSize;
        }

        if (RemainderLength) {
            Sint16 NewVal = *pSource++;
            NewVal += *pSource++ << 8;
            Sint16 Inc = (NewVal - v) / RemainderLength;
            for (Sint32 j = 0; j < RemainderLength - 1; ++j) {
                v += Inc;
                *pDest = v;
                pDest += StepSize;
            }
            *pDest = NewVal;
        }
    }
    break;

    case 1: case 2: case 3: case 4: case 5: case 6: case 7:
    case 8: case 9: case 10: case 11: case 12: case 13:
        Bits = Type + 1;
        Val = *pSource++;
        Val += *pSource++ << 8;
        Off = 0;
        *pDest = Val;
        pDest += StepSize;

        // Shift each delta to the top of an unsigned word, then extend its sign.
        for (Sint32 i = 0; i < Segs; ++i) {
            Sint32 k = pSource[0];
            k = (k << 8) | pSource[1];
            k = (k << 8) | pSource[2];
            k = k << (Off + 8);
            k >>= 32 - Bits;
            Sint16 NewVal = Val + k;
            Sint32 d = Off + Bits;
            pSource += d >> 3;
            Off = d & 7;
            Sint16 Inc = k / Interval;
            for (Sint32 j = 0; j < Interval - 1; ++j) {
                Val += Inc;
                *pDest = Val;
                pDest += StepSize;
            }
            Val = NewVal;
            *pDest = Val;
            pDest += StepSize;
        }

        if (RemainderLength) {
            Sint32 k = pSource[0];
            k = (k << 8) | pSource[1];
            k = (k << 8) | pSource[2];
            k = k << (Off + 8);
            k >>= 32 - Bits;
            Sint16 NewVal = Val + k;
            Sint32 d = Off + Bits;
            pSource += d >> 3;
            Off = d & 7;
            Sint16 Inc = k / RemainderLength;
            for (Sint32 j = 0; j < RemainderLength - 1; ++j) {
                Val += Inc;
                *pDest = Val;
                pDest += StepSize;
            }
            *pDest = NewVal;
        }
        if (Off)
            ++pSource;
        break;

    case DECOMP_REPEAT:
        // Repeat one value for the entire stream.
        Val = *pSource++;
        Val += *pSource++ << 8;
        for (Sint32 i = 0; i < StreamLength; ++i) {
            *pDest = Val;
            pDest += StepSize;
        }
        break;

    case DECOMP_ZERO:
        for (Sint32 i = 0; i < StreamLength; ++i) {
            *pDest = 0;
            pDest += StepSize;
        }
        break;
    }

    return pSource;
}

/**
 * Return the bone matrices for an object's current animation frame.
 *
 * For an uncompressed animation file (packet 0x2A) the frame's stored matrices
 * are returned directly, unless the animation's keys are more than one frame
 * apart, in which case M3dUtils_InBetween interpolates them into TweenBuffer.
 *
 * For a compressed file (0x2C) the object is given, on first use, one buffer
 * holding its bone matrices followed by every frame's Euler angles and pivots,
 * and a calculation order that lists the root model and then each parent's
 * children.  The current animation's streams are decompressed into that
 * buffer whenever the animation changes, and the matrices are rebuilt
 * whenever the frame changes: each bone's rotation comes from its own Euler
 * angles, and its translation is its pivot rotated by the parent's rotation
 * plus the parent's translation.
 *
 * @param pSuper  Object whose current animation pose is required.
 * @return The object's decompressed matrices, an uncompressed frame, or the tween buffer.
 */
SMatrix *Decomp_GetAnimTransform(CSuper *pSuper)
{
    SPSXRegion *pRegion;
    Uint32 *pAnimFile;
    Uint32 NumModels;
    Uint32 NumItems;
    Sint32 AnimNumber;

    pRegion = &PSXRegion[pSuper->mRegion];

    pAnimFile = pRegion->pAnimFile;
    NumModels = PSXFile_ModelCount(pRegion->ppModels);
    NumItems = PSXFile_ItemCount(pRegion->pPSX);
    AnimNumber = pSuper->mAnim;

    const Uint32 *packet = pAnimFile - PSXPacket_HeaderWords;
    switch (packet[PSXPacket_Type]) {
    case PSXPacket_UncompressedAnimation:
        if (AnimFile_KeyGap(pAnimFile, AnimNumber) != 0) {
            M3dUtils_InBetween(pSuper);
            return TweenBuffer;
        }
        return AnimFile_Matrices(pAnimFile, AnimNumber) + pSuper->mFrame * NumItems;

    case PSXPacket_CompressedAnimation: {
        Sint32 NewBuffer = 0;
        Uint32 *pAnimHeader;
        Sint32 NewAnim;

        if (pSuper->mpDecompressedFrame == 0) {
            Uint32 *pHeader;
            Sint32 NumAnims;
            Sint32 MaxFrames;
            Uint16 *pParent;
            Uint16 *pChild;
            Sint32 c;

            NumAnims = pAnimFile[AnimFile_NumAnims];
            pHeader = pAnimFile + AnimFile_HeaderWords;
            MaxFrames = 0;
            for (Sint32 i = 0; i < NumAnims; ++i) {
                ++pHeader; // Skip the byte offset.
                if (MaxFrames < *pHeader)
                    MaxFrames = *pHeader;
                ++pHeader;
            }

            pSuper->mpDecompressedFrame = (SMatrix *)Mem_New(
                NumModels * sizeof(SMatrix) + MaxFrames * NumModels * sizeof(SEulerPivot),
                1, 1);
            pSuper->mpCalculationOrder = (Uint16 *)Mem_New(NumModels * sizeof(Uint16), 0, 1);

            // The root is its own parent. Visit each parent before its children.
            pSuper->mRoot = DECOMP_NO_ROOT_MODEL;
            for (Sint32 i = 0; i < NumModels; ++i) {
                if (pRegion->pHierarchy[i] == i)
                    pSuper->mRoot = i;
            }

            pSuper->mpCalculationOrder[0] = pSuper->mRoot;
            pParent = pSuper->mpCalculationOrder;
            pChild = pParent + 1;
            for (c = NumModels - 1; c != 0; ++pParent) {
                Uint16 *pHi = pRegion->pHierarchy;
                for (Sint32 i = 0; i < NumModels; ++i, ++pHi) {
                    if (i != pSuper->mRoot && *pHi == *pParent) {
                        *pChild++ = i;
                        --c;
                    }
                }
            }

            NewBuffer = 1;
        }

        pAnimHeader = pAnimFile + AnimFile_HeaderWords + AnimNumber * AnimEntry_Words;
        NewAnim = 0;
        if (pSuper->mDecompressedAnim != AnimNumber || NewBuffer) {
            // Decode one component at a time across all frames of this clip.
            // Compressed clips store the frame count in the entire timing word.
            Sint32 NumFrames = pAnimHeader[AnimEntry_FrameInfo];
            Sint32 StepSize = NumModels * DECOMP_COMPONENTS_PER_BONE;
            Uint8 *pCompressedStream = (Uint8 *)pAnimFile +
                pAnimHeader[AnimEntry_DataOffset];
            SEulerPivot *pEulerPivot = Decomp_EulerFrames(
                pSuper->mpDecompressedFrame, NumModels);
            for (Sint32 m = 0; m < NumModels; ++m, ++pEulerPivot) {
                pCompressedStream = DecompressStream(
                    pCompressedStream, &pEulerPivot->vx, StepSize, NumFrames);
                pCompressedStream = DecompressStream(
                    pCompressedStream, &pEulerPivot->vy, StepSize, NumFrames);
                pCompressedStream = DecompressStream(
                    pCompressedStream, &pEulerPivot->vz, StepSize, NumFrames);
                pCompressedStream = DecompressStream(
                    pCompressedStream, &pEulerPivot->px, StepSize, NumFrames);
                pCompressedStream = DecompressStream(
                    pCompressedStream, &pEulerPivot->py, StepSize, NumFrames);
                pCompressedStream = DecompressStream(
                    pCompressedStream, &pEulerPivot->pz, StepSize, NumFrames);
            }
            NewAnim = 1;
            pSuper->mDecompressedAnim = AnimNumber;
        }

        if (pSuper->mDecompressedFrame != pSuper->mFrame || NewAnim != 0) {
            SEulerPivot *pEulerPivots;
            SMatrix *pMat;
            SEulerPivot *pRootEuler;
            Uint16 *pModel;

            pEulerPivots = Decomp_EulerFrames(
                pSuper->mpDecompressedFrame, NumModels);
            pMat = &pSuper->mpDecompressedFrame[pSuper->mRoot];
            pEulerPivots += NumModels * pSuper->mFrame;
            pRootEuler = &pEulerPivots[pSuper->mRoot];

            Decomp_SetRotation(pRootEuler, pMat);
            pMat->t[0] = pRootEuler->px;
            pMat->t[1] = pRootEuler->py;
            pMat->t[2] = pRootEuler->pz;
            pModel = pSuper->mpCalculationOrder + 1;

            for (Sint32 i = 1; i < NumModels; ++i) {
                SMatrix *pParentMat;
                SEulerPivot *pEulerPivot;

                pMat = &pSuper->mpDecompressedFrame[*pModel];
                pEulerPivot = &pEulerPivots[*pModel];
                pParentMat = &pSuper->mpDecompressedFrame[pRegion->pHierarchy[*pModel++]];

                Decomp_SetRotation(pEulerPivot, pMat);

                // The GTE expects two aligned words. A word-aligned record
                // puts px six bytes from the start, so copy via an SVECTOR.
                if (((Uint32)pEulerPivot & 3) == 0) {
                    SVECTOR vec;
                    vec.vx = pEulerPivot->px;
                    vec.vy = pEulerPivot->py;
                    vec.vz = pEulerPivot->pz;
                    gte_ldvxy0(Decomp_PackedWord(&vec.vx));
                    gte_ldvz0(Decomp_PackedWord(&vec.vz));
                } else {
                    gte_ldvxy0(Decomp_PackedWord(&pEulerPivot->px));
                    gte_ldvz0(Decomp_PackedWord(&pEulerPivot->pz));
                }
                gte_ldrot0(Decomp_PackedWord(pParentMat, 0));
                gte_ldrot1(Decomp_PackedWord(pParentMat, 1));
                gte_ldrot2(Decomp_PackedWord(pParentMat, 2));
                gte_ldrot3(Decomp_PackedWord(pParentMat, 3));
                gte_ldrot4(Decomp_PackedWord(pParentMat, 4));
                gte_rtv0(); // (RotMatrix * V0) >> 12
                gte_stsv(&pMat->t[0]);

                // Add the parent translation after the GTE saturates the rotated pivot.
                pMat->t[0] += pParentMat->t[0];
                pMat->t[1] += pParentMat->t[1];
                pMat->t[2] += pParentMat->t[2];
            }

            pSuper->mDecompressedFrame = pSuper->mFrame;
        }
        return pSuper->mpDecompressedFrame;
    }
    }
}
