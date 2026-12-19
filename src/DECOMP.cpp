// DECOMP.cpp -- Animation stream decompression and bone-matrix calculation.
// Object: DECOMP.CPP, text 0x80023B38-0x80023ED0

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
    short vx;
    short vy;
    short vz;
    short px;
    short py;
    short pz;
};

/** Components per bone and the missing-root marker. */
enum {
    DECOMP_COMPONENTS_PER_BONE = sizeof(SEulerPivot) / sizeof(short),
    DECOMP_NO_ROOT_MODEL = 0xFFFF
};

/** Set a bone matrix's rotation from the bone's Euler angles. */
static inline void Decomp_SetRotation(SEulerPivot *pEulerPivot, SMatrix *pMat)
{
    M3dMaths_RotMatrixYXZ((SVECTOR *)pEulerPivot, (MATRIX *)pMat);
}

/** Read the index'th 32-bit word at pMat, for loading into the GTE. */
static inline int Decomp_PackedWord(const void *pMat, int index = 0)
{
    return ((const int *)pMat)[index];
}

/** Locate the Euler-frame storage packed after an object's matrix array. */
static inline SEulerPivot *Decomp_EulerFrames(
    SMatrix *matrices, unsigned int NumModels)
{
    return (SEulerPivot *)(matrices + NumModels);
}

// Functions

/**
 * Decode one compressed animation component stream into every StepSize'th
 * element of pDest.  The first byte holds the key interval minus one in its
 * high nibble and the compression mode in its low nibble.  Modes 0-13 start
 * with a 16-bit key value; mode 0 stores each later key as a 16-bit value and
 * modes 1-13 store it as a signed delta of mode + 1 bits, packed most
 * significant bit first and padded to a whole byte at the end.  Values
 * between keys are linearly interpolated, with a shorter final segment when
 * the stream length does not divide evenly.  Mode 14 repeats one 16-bit value;
 * mode 15 fills the stream with zeroes.
 *
 * Address: 0x80023B38
 *
 * @param pSource  Start of the compressed component stream.
 * @param pDest  First destination component to populate.
 * @param StepSize  Stride, in 16-bit elements, between destination values.
 * @param StreamLength  Number of values to decode.
 * @return The first unread byte in the compressed stream.
 */
unsigned char *DecompressStream(
    unsigned char *pSource, short *pDest, int StepSize, int StreamLength)
{
    unsigned char Type;
    int Interval;
    int Segs;
    int RemainderLength;
    int Bits;
    int Val;                                 /* decoded value */
    int Off;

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
    case 0: {
        /* 16-bit linear interpolation, 2 bytes per segment endpoint */
        short v;
        {
            int i;
            v = *pSource++;
            v = v + (*pSource++ << 8);
            *pDest = v;
            pDest = pDest + StepSize;
            for (i = 0; i < Segs; i++) {
                short NewVal;
                short Inc;
                {
                    int j;
                    NewVal = *pSource++;
                    NewVal += *pSource++ << 8;
                    Inc = (NewVal - v) / Interval;
                    for (j = 0; j < Interval - 1; j++) {
                        v = v + Inc;
                        *pDest = v;
                        pDest = pDest + StepSize;
                    }
                    v = NewVal;
                    *pDest = v;
                    pDest = pDest + StepSize;
                }
            }
        }
        if (RemainderLength != 0) {
            {
                short NewVal;
                short Inc;
                int j;
                NewVal = *pSource++;
                NewVal = NewVal + (*pSource++ << 8);
                Inc = (NewVal - v) / RemainderLength;
                for (j = 0; j < RemainderLength - 1; j++) {
                    v = v + Inc;
                    *pDest = v;
                    pDest = pDest + StepSize;
                }
                *pDest = NewVal;
            }
        }
        break;
    }

    case 1: case 2: case 3: case 4: case 5: case 6: case 7:
    case 8: case 9: case 10: case 11: case 12: case 13: {
        /* bit-packed delta interpolation, bit width = Type + 1 */
        Bits = Type + 1;
        Val = *pSource++;
        Val = Val + (*pSource++ << 8);
        int i;
        Off = 0;
        *pDest = Val;
        pDest = pDest + StepSize;
        for (i = 0; i < Segs; i++) {
            int k;
            short NewVal;
            int d;
            short Inc;
            {
                int j;
                k = pSource[0];
                k = (k << 8) | pSource[1];
                k = (k << 8) | pSource[2];
                k <<= Off + 8;
                k >>= 32 - Bits;
                NewVal = Val + k;
                d = Off + Bits;
                pSource = pSource + (d >> 3);
                Off = d & 7;
                Inc = k / Interval;
                for (j = 0; j < Interval - 1; j++) {
                    Val = Val + Inc;
                    *pDest = Val;
                    pDest = pDest + StepSize;
                }
                Val = NewVal;
                *pDest = Val;
                pDest = pDest + StepSize;
            }
        }
        if (RemainderLength != 0) {
            int k;
            short NewVal;
            int d;
            short Inc;
            {
                int j;
                k = pSource[0];
                k = (k << 8) | pSource[1];
                k = (k << 8) | pSource[2];
                k <<= Off + 8;
                k >>= 32 - Bits;
                NewVal = Val + k;
                d = Off + Bits;
                pSource = pSource + (d >> 3);
                Off = d & 7;
                Inc = k / RemainderLength;
                for (j = 0; j < RemainderLength - 1; j++) {
                    Val = Val + Inc;
                    *pDest = Val;
                    pDest = pDest + StepSize;
                }
                *pDest = NewVal;
            }
        }
        if (Off != 0) {
            pSource = pSource + 1;
        }
        break;
    }

    case 14: {
        /* repeat single 16-bit value */
        Val = *pSource++;
        Val = Val + (*pSource++ << 8);
        int i;
        for (i = 0; i < StreamLength; i++) {
            *pDest = Val;
            pDest = pDest + StepSize;
        }
        break;
    }

    case 15: {
        /* fill zeros */
        int i;
        for (i = 0; i < StreamLength; i++) {
            *pDest = 0;
            pDest = pDest + StepSize;
        }
        break;
    }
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
 * Address: 0x80023ED0
 *
 * @param pSuper  Object whose current animation pose is required.
 * @return The object's decompressed matrices, an uncompressed frame, or the tween buffer.
 */
SMatrix *Decomp_GetAnimTransform(CSuper *pSuper)
{
    SPSXRegion *pRegion;
    unsigned int *pAnimFile;
    unsigned int NumModels;
    unsigned int NumItems;
    int AnimNumber;

    pRegion = &PSXRegion[pSuper->mRegion];

    pAnimFile = pRegion->pAnimFile;
    NumModels = PSXFile_ModelCount(pRegion->ppModels);
    NumItems = PSXFile_ItemCount(pRegion->pPSX);
    AnimNumber = pSuper->mAnim;

    const Uint32 *packet = pAnimFile - PSXPacket_HeaderWords;
    switch (packet[PSXPacket_Type]) {
    case PSXPacket_UncompressedAnimation:
    {
        if (AnimFile_KeyGap(pAnimFile, AnimNumber) != 0) {
            M3dUtils_InBetween(pSuper);
            return TweenBuffer;
        }
        return AnimFile_Matrices(pAnimFile, AnimNumber) + pSuper->mFrame * NumItems;
    }

    case PSXPacket_CompressedAnimation:
    {
        int NewBuffer;
        unsigned int *pAnimHeader;
        int NewAnim;

        NewBuffer = 0;

        if (pSuper->mpDecompressedFrame == 0) {
            unsigned int *pHeader;
            int NumAnims;
            int MaxFrames;
            unsigned int CalculationOrderSize;
            unsigned short *pParent;
            unsigned short *pChild;
            int c;

            NumAnims = pAnimFile[AnimFile_NumAnims];
            pHeader = pAnimFile + AnimFile_HeaderWords;
            MaxFrames = 0;
            for (int i = 0; i < NumAnims; ++i) {
                ++pHeader; // Skip the byte offset.
                const unsigned int NumFrames = *pHeader;
                if (MaxFrames < NumFrames) {
                    MaxFrames = NumFrames;
                }
                ++pHeader;
            }

            CalculationOrderSize = NumModels * sizeof(unsigned short);

            pSuper->mpDecompressedFrame = (SMatrix *)Mem_New(
                NumModels * sizeof(SMatrix) + MaxFrames * NumModels * sizeof(SEulerPivot),
                1, 1);

            pSuper->mpCalculationOrder =
                (unsigned short *)Mem_New(CalculationOrderSize, 0, 1);
            pSuper->mRoot = DECOMP_NO_ROOT_MODEL;

            {
                int i = 0;
                if (NumModels != 0) {
                    do {
                        if (pRegion->pHierarchy[i] == i) {
                            pSuper->mRoot = i;
                        }
                        i++;
                    } while (i < NumModels);
                }
            }

            pSuper->mpCalculationOrder[0] = pSuper->mRoot;
            pParent = pSuper->mpCalculationOrder;
            pChild = pParent + 1;
            for (c = NumModels - 1; c != 0; pParent++) {
                unsigned short *pHi = pRegion->pHierarchy;
                {
                    int i;

                    i = 0;
                    if (NumModels != 0) {
                        do {
                            if (i != pSuper->mRoot && *pHi == *pParent) {
                                *pChild++ = i;
                                c--;
                            }
                            i++;
                            pHi++;
                        } while (i < NumModels);
                    }
                }
            }

            NewBuffer = 1;
        }

        {
            NewAnim = 0;
            pAnimHeader = pAnimFile +
                (AnimNumber * AnimEntry_Words + AnimFile_HeaderWords);

            if (pSuper->mDecompressedAnim != AnimNumber || NewBuffer != 0) {
                {
                    int NumFrames;
                    int StepSize;
                    unsigned char *pCompressedStream;
                    SEulerPivot *pEulerPivot;
                    {
                        int m;

                        pEulerPivot = Decomp_EulerFrames(
                            pSuper->mpDecompressedFrame, NumModels);
                        m = 0;
                        pCompressedStream = reinterpret_cast<Uint8 *>(pAnimFile) +
                            pAnimHeader[AnimEntry_DataOffset];
                        // Compressed clips use the entire word for the frame count.
                        NumFrames = pAnimHeader[AnimEntry_FrameInfo];
                        StepSize = NumModels * DECOMP_COMPONENTS_PER_BONE;
                        if (NumModels != 0) {
                            do {
                                pCompressedStream = DecompressStream(pCompressedStream, &pEulerPivot->vx, StepSize, NumFrames);
                                pCompressedStream = DecompressStream(pCompressedStream, &pEulerPivot->vy, StepSize, NumFrames);
                                pCompressedStream = DecompressStream(pCompressedStream, &pEulerPivot->vz, StepSize, NumFrames);
                                pCompressedStream = DecompressStream(pCompressedStream, &pEulerPivot->px, StepSize, NumFrames);
                                pCompressedStream = DecompressStream(pCompressedStream, &pEulerPivot->py, StepSize, NumFrames);
                                pCompressedStream = DecompressStream(pCompressedStream, &pEulerPivot->pz, StepSize, NumFrames);
                                m++;
                                pEulerPivot++;
                            } while (m < NumModels);
                        }
                    }
                }

                NewAnim = 1;
                pSuper->mDecompressedAnim = AnimNumber;
            }
        }

        {
            if (pSuper->mDecompressedFrame != pSuper->mFrame || NewAnim != 0) {
                SEulerPivot *pEulerPivots;
                SMatrix *pMat;
                SEulerPivot *pRootEuler;
                unsigned short *pModel;

                pEulerPivots = Decomp_EulerFrames(
                    pSuper->mpDecompressedFrame, NumModels);
                {
                    int i;

                    pMat = &pSuper->mpDecompressedFrame[pSuper->mRoot];
                    pEulerPivots += NumModels * pSuper->mFrame;
                    pRootEuler = &pEulerPivots[pSuper->mRoot];

                    Decomp_SetRotation(pRootEuler, pMat);
                    pMat->t[0] = pRootEuler->px;
                    pMat->t[1] = pRootEuler->py;
                    pMat->t[2] = pRootEuler->pz;
                    pModel = pSuper->mpCalculationOrder + 1;

                    for (i = 1; i < NumModels; i++) {
                        SMatrix *pParentMat;
                        SEulerPivot *pEulerPivot;

                        pMat = &pSuper->mpDecompressedFrame[*pModel];
                        pEulerPivot = &pEulerPivots[*pModel];
                        pParentMat = &pSuper->mpDecompressedFrame[pRegion->pHierarchy[*pModel++]];

                        Decomp_SetRotation(pEulerPivot, pMat);

                        // Rotate the child's pivot by the parent's 3.12 fixed-point
                        // rotation with GTE MVMVA ((R * V0) >> 12, saturated to 16
                        // bits); the parent's translation is added below.
                        //
                        // The pivot is loaded into the GTE as whole words.  When the
                        // record starts on a word boundary its pivot shorts do not,
                        // so they are copied into an SVECTOR first; otherwise they
                        // are loaded in place.
                        {
                            if (((unsigned int)pEulerPivot & 3) == 0) {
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
                        }
                        gte_rtv0(); // (RotMatrix * V0) >> 12
                        gte_stsv(&pMat->t[0]);

                        // Add parent translation
                        pMat->t[0] += pParentMat->t[0];
                        pMat->t[1] += pParentMat->t[1];
                        pMat->t[2] += pParentMat->t[2];
                    }
                }

                pSuper->mDecompressedFrame = pSuper->mFrame;
            }
        }
        return pSuper->mpDecompressedFrame;
    }

    }
}
