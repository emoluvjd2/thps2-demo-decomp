// M3DUTILS.cpp -- Model-animation interpolation and attachment-point helpers.

#include "TYPES.h"
#include "M3DUTILS.h"
#include "M3D.h"
#include "DECOMP.h"
#include "ANIMFILE.h"
#include <INLINE_C.H>
#include "gte_extensions.h"

#include "globals.h"
#include "PSXREGION.h"
#include "TWEENBUFFER.h"
#include "M3DSUPER.h"
#include "M3DASM.h"
#include "M3DMATHS.h"
#include "CVECTOROPS.h"

/** Animation flags and fixed-point constants used by the model utilities. */
enum M3dUtilsConstants {
    // A part is three rotation rows and a translation row.
    M3DUTILS_ROWS_PER_PART = sizeof(SMatrix) / sizeof(CSVector),
    /** Model units are 16 to a world unit. */
    M3DUTILS_MODEL_SHIFT = 4,
    // Largest magnitude for which three squared components fit a signed word.
    TOOBIG = 26754,
    // The largest number that can be shifted by FRACBITS without losing bits.
    M3DUTILS_DIRECT_DIVIDE_LIMIT = (1 << (32 - FRACBITS)) - 1
};

/** Shared output for full poses and individual animated hooks. */
SMatrix TweenBuffer[MAX_PARTS] = {};

/**
 * Attach the hook array from a model packet to the item's active region.
 *
 * @param pSuper Item whose region owns the hooks.
 * @param pPacket Packet containing its hook-array payload.
 */
void M3dUtils_ReadHooksPacket(CSuper *pSuper, void *pPacket) {
    // The hook array follows the packet's four-byte header.
    Uint16 *pData = (Uint16 *)pPacket + 2;
    PSXRegion[pSuper->mRegion].pHooks = (SHook *)pData;
}

/**
 * Resolve a numbered skeletal hook into world space.
 *
 * Mirrored animations temporarily reverse the transform's first matrix
 * column. The selected hook is transformed through its animated part and the
 * item's model matrix, and the result is converted to 20.12 world coordinates
 * with its offset from the item's position divided by 16.
 *
 * @param pResult Receives the hook position.
 * @param pSuper Animated item that owns the hook.
 * @param Hook Index in the region's hook array.
 */
void M3dUtils_GetHookPosition(VECTOR *pResult, CSuper *pSuper, Sint32 Hook) {
    SMatrix *pAnimTransform;
    Sint32 Anim;
    Sint32 Part;
    Uint32 *pAnimFile;
    SHook *pHook;

    pHook = &PSXRegion[pSuper->mRegion].pHooks[Hook];
    Part = pHook->Part;
    pAnimFile = PSXRegion[pSuper->mRegion].pAnimFile;
    Anim = pSuper->mAnim;

    if (pSuper->mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) {
        pSuper->mTransform.m[0][0] = -pSuper->mTransform.m[0][0];
        pSuper->mTransform.m[1][0] = -pSuper->mTransform.m[1][0];
        pSuper->mTransform.m[2][0] = -pSuper->mTransform.m[2][0];
    }

    if (pSuper->mFlags & ITEMFLAGS_POSED) {
        pAnimTransform = &pSuper->mpPoseBuffer[Part];
    } else if (AnimFile_KeyGap(pAnimFile, Anim)) {
        // The frame lies between two keys.
        M3dUtils_InterpolateVectors(
            M3DUTILS_ROWS_PER_PART, AnimFile_KeyGap(pAnimFile, Anim) + 1, pAnimFile,
            M3d_GetItem(pSuper), Part, PSXRegion[pSuper->mRegion].NumParts);
        pAnimTransform = &TweenBuffer[Part];
    } else {
        pAnimTransform = &Decomp_GetAnimTransform(pSuper)[Part];
    }

    // The GTE leaves its result in MAC1 to MAC3 until the next operation.
    M3dAsm_TransformTwice(&pHook->Offset, pAnimTransform, &pSuper->mTransform);
    gte_stlvnl(pResult);
    pResult->vx <<= FRACBITS;
    pResult->vy <<= FRACBITS;
    pResult->vz <<= FRACBITS;

    // From model units to world units.
    pResult->vx = pSuper->mPos.vx + ((pResult->vx - pSuper->mPos.vx) >> M3DUTILS_MODEL_SHIFT);
    pResult->vy = pSuper->mPos.vy + ((pResult->vy - pSuper->mPos.vy) >> M3DUTILS_MODEL_SHIFT);
    pResult->vz = pSuper->mPos.vz + ((pResult->vz - pSuper->mPos.vz) >> M3DUTILS_MODEL_SHIFT);

    // Restore the model matrix after the temporary mirror operation.
    if (pSuper->mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) {
        pSuper->mTransform.m[0][0] = -pSuper->mTransform.m[0][0];
        pSuper->mTransform.m[1][0] = -pSuper->mTransform.m[1][0];
        pSuper->mTransform.m[2][0] = -pSuper->mTransform.m[2][0];
    }
}

/**
 * Resolve an explicit skeletal hook into world space.
 *
 * Unlike the indexed hook path, dynamic hooks do not apply animation
 * mirroring.
 *
 * @param pResult Receives the hook position.
 * @param pSuper Animated item that owns the hook.
 * @param pHook Hook offset and owning part.
 */
void M3dUtils_GetDynamicHookPosition(VECTOR *pResult, CSuper *pSuper, SHook *pHook) {
    SMatrix *pAnimTransform;
    Sint32 Anim;
    Sint32 Part;
    Uint32 *pAnimFile;

    Part = pHook->Part;
    pAnimFile = PSXRegion[pSuper->mRegion].pAnimFile;
    Anim = pSuper->mAnim;

    if (pSuper->mFlags & ITEMFLAGS_POSED) {
        pAnimTransform = &pSuper->mpPoseBuffer[Part];
    } else if (AnimFile_KeyGap(pAnimFile, Anim)) {
        // The frame lies between two keys.
        M3dUtils_InterpolateVectors(
            M3DUTILS_ROWS_PER_PART, AnimFile_KeyGap(pAnimFile, Anim) + 1, pAnimFile,
            M3d_GetItem(pSuper), Part, PSXRegion[pSuper->mRegion].NumParts);
        pAnimTransform = &TweenBuffer[Part];
    } else {
        pAnimTransform = &Decomp_GetAnimTransform(pSuper)[Part];
    }

    // The GTE leaves its result in MAC1 to MAC3 until the next operation.
    M3dAsm_TransformTwice(&pHook->Offset, pAnimTransform, &pSuper->mTransform);
    gte_stlvnl(pResult);
    pResult->vx <<= FRACBITS;
    pResult->vy <<= FRACBITS;
    pResult->vz <<= FRACBITS;

    // From model units to world units.
    pResult->vx = pSuper->mPos.vx + ((pResult->vx - pSuper->mPos.vx) >> M3DUTILS_MODEL_SHIFT);
    pResult->vy = pSuper->mPos.vy + ((pResult->vy - pSuper->mPos.vy) >> M3DUTILS_MODEL_SHIFT);
    pResult->vz = pSuper->mPos.vz + ((pResult->vz - pSuper->mPos.vz) >> M3DUTILS_MODEL_SHIFT);
}

/**
 * Build interpolated bone transforms when the active animation requires them.
 *
 * The animation directory stores one less than the keyframe spacing. A
 * spacing of one has no intermediate frames to interpolate.
 *
 * @param pSuper Animated item whose pose is being prepared.
 */
void M3dUtils_InBetween(CSuper *pSuper)
{
    Uint32 *pAnimFile;
    Sint32 NumParts;
    Sint32 Interval;

    pAnimFile = PSXRegion[pSuper->mRegion].pAnimFile;
    Interval = AnimFile_KeyGap(pAnimFile, pSuper->mAnim) + 1;

    if (Interval != 1)
    {
        NumParts = PSXRegion[pSuper->mRegion].NumParts;
        M3dUtils_InterpolateVectors(
            NumParts * M3DUTILS_ROWS_PER_PART,
            Interval, pAnimFile, M3d_GetItem(pSuper), 0,
            NumParts);
    }
}

/**
 * Interpolate animation vectors between the keyframes around the current frame.
 *
 * A zero weight copies the source rows directly. For other weights the GTE
 * blends each row and writes the low 16 bits of each result to `TweenBuffer`.
 *
 * An animation file starts with its animation count, followed by one
 * eight-byte row per animation: the frame-data offset, then the 16-bit frame
 * count and the 16-bit key interval less one.
 *
 * @param NumVectors Number of three-component rows to write.
 * @param Interval Frames between animation keys.
 * @param pAnimFile Animation file holding the directory and keyframe data.
 * @param pItem Animated item (a CSuper) whose animation and frame are used.
 * @param Part First model part to interpolate.
 * @param NumParts Number of parts in each keyframe.
 */
void M3dUtils_InterpolateVectors(Sint32 NumVectors, Sint32 Interval,
    Uint32 *pAnimFile, Item *pItem, Sint32 Part, Sint32 NumParts) {
    CSVector dAnim;    // not used: the differences go straight to the GTE
    const SMatrix *pAnims;
    Sint32 Alpha;
    Sint32 Frame0;
    Sint32 Frame1;
    Sint32 Frame;
    Sint32 NumFrames;
    Sint32 i;

    const CSuper *pSuper = M3d_GetSuper(pItem);
    Sint32 Anim = pSuper->mAnim;
    NumFrames = AnimFile_FrameCount(pAnimFile, Anim);
    pAnims = AnimFile_Matrices(pAnimFile, Anim);
    Frame = pSuper->mFrame;
    Frame0 = Frame - Frame % Interval;
    Frame1 = Frame0 + Interval;

    // Alpha is elapsed time divided by the span, with 12 fractional bits.
    if (Frame1 >= NumFrames) {
        if (pSuper->mAnimMode == CSuper::CYCLE) {
            // Interpolate from the last key back to the first.
            Frame1 = 0;
            Alpha = (Frame - Frame0) * ONE / (NumFrames - Frame0);
        } else {
            // Reuse the last two keys even when Frame falls beyond the last
            // key. With only one key there is nothing to blend.
            Frame0 -= Interval;
            if (Frame0 < 0)
                Frame0 = 0;
            Frame1 -= Interval;
            if (Frame1 == 0)
                Alpha = 0;
            else
                Alpha = (Frame - Frame0) * ONE / (Frame1 - Frame0);
        }
    } else {
        Alpha = (Frame - Frame0) * ONE / (Frame1 - Frame0);
    }

    CSVector *pTween = (CSVector *)&TweenBuffer[Part];
    const CSVector *pAnim0 =
        (const CSVector *)(pAnims + NumParts * Frame0 / Interval + Part);

    if (Alpha == 0) {
        for (i = 0; i < NumVectors; i++)
            *pTween++ = *pAnim0++;
    } else {
        const CSVector *pAnim1 =
            (const CSVector *)(pAnims + NumParts * Frame1 / Interval + Part);

        // The final non-looping interval can have a weight above 1.0.
        gte_lddp(Alpha);
        for (i = 0; i < NumVectors; i++) {
            // Snapshot the first frame, then form each component delta.
            Sint32 p0x = pAnim0->vx;
            Sint32 p0y = pAnim0->vy;
            Sint32 p0z = pAnim0->vz;
            Sint32 dx = pAnim1->vx - p0x;
            Sint32 dy = pAnim1->vy - p0y;
            Sint32 dz = pAnim1->vz - p0z;

            // IR1-3 use the signed low halves of the deltas. For example,
            // a step from 30000 to -30000 gives a delta of 5536 in IR1.
            // MAC1-3 start with the signed components of the first key.
            gte_ldmac1(p0x);
            gte_ldmac2(p0y);
            gte_ldmac3(p0z);
            gte_ldir1(dx);
            gte_ldir2(dy);
            gte_ldir3(dz);
            // GPL sf=1: MAC = (MAC << 12) + IR * IR0, result >> 12.
            gte_gpl12();

            pAnim0++;
            pAnim1++;
            gte_stmacsv(pTween);
            pTween++;
        }
    }
}

/**
 * Convert a rotation matrix to the engine's three signed Euler angles.
 *
 * @param pAngles Receives the X, Y, and Z angles.
 * @param pMatrix Rotation matrix to decompose.
 */
void M3dUtils_AnglesFromMatrix(SVECTOR *pAngles, MATRIX *pMatrix) {
    Sint32 r02 = pMatrix->m[0][2];
    Sint32 r10 = pMatrix->m[1][0];
    Sint32 r11 = pMatrix->m[1][1];
    Sint32 r12 = pMatrix->m[1][2];
    Sint32 r22 = pMatrix->m[2][2];

    pAngles->vx = ratan2(
        -r12, M3dMaths_SquareRoot0(r02 * r02 + r22 * r22));
    pAngles->vy = ratan2(r02, r22);
    pAngles->vz = ratan2(r10, r11);
}

/**
 * Finds the nearest points on two line segments and returns their separation.
 *
 * The endpoint tests precede the fixed-point division. The direct division
 * can wrap even for an interior point, so a parameter can be negative. The
 * GTE performs the cross products, projections, interpolation and the final
 * squared-distance calculation.
 *
 * Long, nearly parallel segments can make ExtraShift reach 16 or 17. The
 * PlayStation then shifts by 0 or 2 bits instead of 32 or 34, and the
 * result is wrong: a mistake of the original.
 *
 * @param L1Start Start of the first segment.
 * @param L1End End of the first segment.
 * @param L2Start Start of the second segment.
 * @param L2End End of the second segment.
 * @param PointL1 Receives the closest point on the first segment.
 * @param t1 Receives the first segment's fixed-point parameter.
 * @param PointL2 Receives the closest point on the second segment.
 * @param t2 Receives the second segment's fixed-point parameter.
 * @return Distance between the two selected points, in whole units.
 */
Sint32 M3dUtils_LineLineClosestPoints(CVector *L1Start, CVector *L1End,
    CVector *L2Start, CVector *L2End, CVector *PointL1, Sint32 *t1,
    CVector *PointL2, Sint32 *t2) {
    CVector DL1;
    CVector DL2;
    CVector DStart;
    CVector L1StartInt;
    CVector L2StartInt;
    CVector V;
    CVector SquaredVec;
    CVector CrossProd;
    CVector ApproachVec;
    SVECTOR VShifted;
    Sint32 Numerator;
    Sint32 Denominator;
    Sint32 Shift;
    Sint32 ExtraShift;

    DL1 = (*L1End - *L1Start) >> FRACBITS;
    DL2 = (*L2End - *L2Start) >> FRACBITS;
    DStart = (*L1Start - *L2Start) >> FRACBITS;
    L1StartInt = *L1Start >> FRACBITS;
    L2StartInt = *L2Start >> FRACBITS;

    gte_ldopv1(&DL1);
    gte_ldopv2(&DL2);
    gte_op0();
    gte_stlvnl(&V);

    Shift = 0;
    while (V.vx > TOOBIG ||
           V.vx < -TOOBIG ||
           V.vy > TOOBIG ||
           V.vy < -TOOBIG ||
           V.vz > TOOBIG ||
           V.vz < -TOOBIG) {
        V >>= 1;
        Shift++;
    }

    gte_ldlvl(&V);
    gte_sqr0();
    gte_stlvnl(&SquaredVec);

    gte_ldopv1(&DL2);
    gte_ldopv2(&DStart);
    gte_op0();
    gte_stlvnl(&CrossProd);

    CrossProd >>= Shift;
    ExtraShift = 0;
    while (CrossProd.vx > TOOBIG ||
           CrossProd.vx < -TOOBIG ||
           CrossProd.vy > TOOBIG ||
           CrossProd.vy < -TOOBIG ||
           CrossProd.vz > TOOBIG ||
           CrossProd.vz < -TOOBIG) {
        CrossProd >>= 1;
        ExtraShift++;
    }

    gte_ldlvl(&CrossProd);
    setVector(&VShifted, V.vx >> ExtraShift, V.vy >> ExtraShift,
              V.vz >> ExtraShift);
    Denominator = (SquaredVec.vx + SquaredVec.vy + SquaredVec.vz) >>
                  (ExtraShift * 2);
    gte_ldsvrtrow0(&VShifted);
    gte_rtir_sf0();
    gte_stlvnl0(&Numerator);

    if (Numerator < 0) {
        *t1 = 0;
        *PointL1 = *L1Start;
    } else if (Numerator >= Denominator) {
        *t1 = ONE;
        *PointL1 = *L1End;
    } else {
        // A large denominator is shifted instead of the numerator. The other
        // division can give a negative result: bit 19 of the numerator
        // becomes the sign bit.
        if (Denominator > M3DUTILS_DIRECT_DIVIDE_LIMIT)
            *t1 = Numerator / (Denominator >> FRACBITS);
        else
            *t1 = (Numerator << FRACBITS) / Denominator;

        gte_ldlvnl(&L1StartInt);
        gte_ldlvl(&DL1);
        gte_lddp(*t1);
        gte_gpl12();
        gte_stlvnl(PointL1);
        *PointL1 <<= FRACBITS;
    }

    gte_ldopv1(&DL1);
    gte_ldopv2(&DStart);
    gte_op0();
    gte_stlvnl(&CrossProd);

    CrossProd >>= Shift;
    ExtraShift = 0;
    while (CrossProd.vx > TOOBIG ||
           CrossProd.vx < -TOOBIG ||
           CrossProd.vy > TOOBIG ||
           CrossProd.vy < -TOOBIG ||
           CrossProd.vz > TOOBIG ||
           CrossProd.vz < -TOOBIG) {
        CrossProd >>= 1;
        ExtraShift++;
    }

    gte_ldlvl(&CrossProd);
    setVector(&VShifted, V.vx >> ExtraShift, V.vy >> ExtraShift,
              V.vz >> ExtraShift);
    Denominator = (SquaredVec.vx + SquaredVec.vy + SquaredVec.vz) >>
                  (ExtraShift * 2);
    gte_ldsvrtrow0(&VShifted);
    gte_rtir_sf0();
    gte_stlvnl0(&Numerator);

    if (Numerator < 0) {
        *t2 = 0;
        *PointL2 = *L2Start;
    } else if (Numerator >= Denominator) {
        *t2 = ONE;
        *PointL2 = *L2End;
    } else {
        if (Denominator > M3DUTILS_DIRECT_DIVIDE_LIMIT)
            *t2 = Numerator / (Denominator >> FRACBITS);
        else
            *t2 = (Numerator << FRACBITS) / Denominator;

        gte_ldlvnl(&L2StartInt);
        gte_ldlvl(&DL2);
        gte_lddp(*t2);
        gte_gpl12();
        gte_stlvnl(PointL2);
        *PointL2 <<= FRACBITS;
    }

    ApproachVec = (*PointL1 - *PointL2) >> FRACBITS;
    gte_ldlvl(&ApproachVec);
    gte_sqr0();
    gte_stlvnl(&SquaredVec);

    return M3dMaths_SquareRoot0(
        SquaredVec.vx + SquaredVec.vy + SquaredVec.vz);
}

/**
 * Normalizes a fixed-point vector after reducing it to the GTE input range. A
 * vector of no length becomes the X axis.
 *
 * @param pV Vector to normalize in place.
 */
void M3dUtils_NormaliseVector(CVector *pV) {
    CVector VSqd;
    Sint32 Magnitude;

    while (pV->vx > TOOBIG ||
           pV->vx < -TOOBIG ||
           pV->vy > TOOBIG ||
           pV->vy < -TOOBIG ||
           pV->vz > TOOBIG ||
           pV->vz < -TOOBIG) {
        *pV >>= 1;
    }

    gte_ldlvl(pV);
    gte_sqr0();
    gte_stlvnl(&VSqd);

    Magnitude = M3dMaths_SquareRoot0(VSqd.vx + VSqd.vy + VSqd.vz);

    if (Magnitude != 0) {
        pV->vx = (pV->vx << FRACBITS) / Magnitude;
        pV->vy = (pV->vy << FRACBITS) / Magnitude;
        pV->vz = (pV->vz << FRACBITS) / Magnitude;
    } else {
        setVector(pV, ONE, 0, 0);
    }
}
