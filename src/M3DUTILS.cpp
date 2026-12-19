// Model-animation interpolation and attachment-point helpers.

#include "M3DUTILS.h"
#include "M3D.h"
#include "DECOMP.h"
#include "ANIMFILE.h"
#include <INLINE_C.H>
#include "gte_extensions.h"

#include "globals.h"
#include "PSXREGION.h"
#include "TWEENBUFFER.h"
#include "SLIGHT.h"
#include "MODELJOINTS.h"
#include "M3DSUPER.h"
#include "M3DASM.h"
#include "M3DMATHS.h"
#include "SQUAREDLENGTH.h"
#include "CVECTOROPS.h"

/** Animation flags and fixed-point constants used by the model utilities. */
enum M3dUtilsConstants {
    // A part is three rotation rows and a translation row.
    M3DUTILS_ROWS_PER_PART = sizeof(SMatrix) / sizeof(CSVector),
    M3DUTILS_FIXED_SHIFT = 12,
    // Largest magnitude for which three squared components fit a signed word.
    M3DUTILS_GTE_SAFE_COMPONENT = 26754,
    // A word has 20 integer bits before the 12-bit fixed-point shift.
    M3DUTILS_DIRECT_DIVIDE_LIMIT = (1 << (32 - M3DUTILS_FIXED_SHIFT)) - 1
};

/** Shared output for full poses and individual animated hooks. */
SMatrix TweenBuffer[M3DUTILS_MAX_TWEEN_PARTS] = {};

/**
 * Attach the hook array from a model packet to the item's active region.
 *
 * @param pSuper Item whose region owns the hooks.
 * @param pPacket Packet containing its hook-array payload.
 */
void M3dUtils_ReadHooksPacket(CSuper *pSuper, void *pPacket) {
    // The hook array follows the packet's four-byte header.
    unsigned short *pData = static_cast<unsigned short *>(pPacket) + 2;
    PSXRegion[pSuper->mRegion].pHooks = reinterpret_cast<SHook *>(pData);
}

/** Convert to 20.12, keeping the signed low word even when the shift wraps. */
static inline Sint32 ToFixed(Uint32 value)
{
    return value << M3DUTILS_FIXED_SHIFT;
}

/** Scale a hook offset by 1/16 using the PSX's signed shift and 32-bit wraparound. */
static inline Sint32 HookCoordinate(Uint32 coordinate, Uint32 origin)
{
    const Sint32 offset = coordinate - origin;
    return origin + (offset >> 4);
}

/**
 * Apply the part and model transforms. Read the MAC results before another
 * GTE operation and convert the displacement to world coordinates.
 */
static inline void TransformHookPosition(VECTOR *pResult, CSuper *pSuper,
                                         SHook *pHook, SMatrix *pAnimTransform)
{
    M3dAsm_TransformTwice(
        &pHook->Offset, pAnimTransform, &pSuper->mTransform);

    // Both hook callers pass a CVector through the original VECTOR * interface.
    // Recover it before access. There is no fourth word for SDK padding.
    CVector *position = reinterpret_cast<CVector *>(pResult);
    gte_stlvnl(position);

    position->vx = ToFixed(position->vx);
    position->vy = ToFixed(position->vy);
    position->vz = ToFixed(position->vz);

    position->vx = HookCoordinate(position->vx, pSuper->mPos.vx);
    position->vy = HookCoordinate(position->vy, pSuper->mPos.vy);
    position->vz = HookCoordinate(position->vz, pSuper->mPos.vz);
}

/** Resolve one hook's transform from a stored pose, a tween or a full frame. */
static inline SMatrix *ResolveHookTransform(CSuper *pSuper,
    unsigned int *pAnimFile, int Anim, int Part)
{
    if (pSuper->mFlags & M3dItem_UsePoseBuffer)
        return &pSuper->mpPoseBuffer[Part];

    const int gap = AnimFile_KeyGap(pAnimFile, Anim);
    if (gap) {
        M3dUtils_InterpolateVectors(
            M3DUTILS_ROWS_PER_PART, gap + 1, pAnimFile,
            M3d_GetItem(pSuper), Part,
            PSXRegion[pSuper->mRegion].NumParts);
        return &TweenBuffer[Part];
    }
    return &Decomp_GetAnimTransform(pSuper)[Part];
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
void M3dUtils_GetHookPosition(VECTOR *pResult, CSuper *pSuper, int Hook) {
    SMatrix *pAnimTransform;
    int Anim;
    int Part;
    unsigned int *pAnimFile;
    SHook *pHook;

    pHook = &PSXRegion[pSuper->mRegion].pHooks[Hook];
    Part = pHook->Part;
    pAnimFile = PSXRegion[pSuper->mRegion].pAnimFile;
    Anim = pSuper->mAnim;

    if (pSuper->mExtraFlags & CSuper::Mirrored)
        M3d_MirrorTransform(pSuper);

    pAnimTransform = ResolveHookTransform(pSuper, pAnimFile, Anim, Part);
    TransformHookPosition(pResult, pSuper, pHook, pAnimTransform);

    // Restore the model matrix after the temporary mirror operation.
    if (pSuper->mExtraFlags & CSuper::Mirrored)
        M3d_MirrorTransform(pSuper);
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
    int Anim;
    int Part;
    unsigned int *pAnimFile;

    Part = pHook->Part;
    pAnimFile = PSXRegion[pSuper->mRegion].pAnimFile;
    Anim = pSuper->mAnim;
    pAnimTransform = ResolveHookTransform(pSuper, pAnimFile, Anim, Part);
    TransformHookPosition(pResult, pSuper, pHook, pAnimTransform);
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
    unsigned int *pAnimFile;
    int NumParts;
    int Interval;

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

/** Compute the frame weight between two distinct keys with 12 fractional bits. */
static inline int KeyframeWeight(int frame, int first, int next)
{
    return (frame - first) * ONE / (next - first);
}

/** Locate one part's transform in a keyframe, viewed as packed vectors. */
static inline const CSVector *KeyframePart(const SMatrix *pAnims, int Frame,
    int Interval, int Part, int NumParts)
{
    return (const CSVector *)(pAnims + NumParts * Frame / Interval + Part);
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
void M3dUtils_InterpolateVectors(int NumVectors, int Interval,
    unsigned int *pAnimFile, Item *pItem, int Part, int NumParts) {
    // MAIN.SYM records dAnim here. The blend uses the GTE directly.
    CSVector dAnim;
    const SMatrix *pAnims;
    int Alpha;
    int Frame0;
    int Frame1;
    int Frame;
    int NumFrames;
    int i;

    const CSuper *pSuper = M3d_GetSuper(pItem);
    int Anim = pSuper->mAnim;
    NumFrames = AnimFile_FrameCount(pAnimFile, Anim);
    pAnims = AnimFile_Matrices(pAnimFile, Anim);
    Frame = pSuper->mFrame;
    Frame0 = Frame - Frame % Interval;
    Frame1 = Frame0 + Interval;

    if (Frame1 >= NumFrames) {
        if (pSuper->mAnimMode == CSuper::AnimCycle) {
            // Interpolate from the last key back to the first.
            Frame1 = 0;
            Alpha = KeyframeWeight(Frame, Frame0, NumFrames);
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
                Alpha = KeyframeWeight(Frame, Frame0, Frame1);
        }
    } else {
        Alpha = KeyframeWeight(Frame, Frame0, Frame1);
    }

    const CSVector *pAnim0 =
        KeyframePart(pAnims, Frame0, Interval, Part, NumParts);
    CSVector *pTween = (CSVector *)&TweenBuffer[Part];

    if (Alpha == 0) {
        for (i = 0; i < NumVectors; i++)
            *pTween++ = *pAnim0++;
    } else {
        const CSVector *pAnim1 =
            KeyframePart(pAnims, Frame1, Interval, Part, NumParts);

        // The final non-looping interval can have a weight above 1.0.
        gte_lddp(Alpha);
        for (i = 0; i < NumVectors; i++) {
            // Snapshot the first frame, then form each component delta.
            int p0x = pAnim0->vx;
            int p0y = pAnim0->vy;
            int p0z = pAnim0->vz;
            int dx = pAnim1->vx - p0x;
            int dy = pAnim1->vy - p0y;
            int dz = pAnim1->vz - p0z;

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
            // Keep the low 16 bits of each component, including overflow.
            int x, y, z;
            gte_stmac1(x);
            gte_stmac2(y);
            gte_stmac3(z);
            pTween->vx = x;
            pTween->vy = y;
            pTween->vz = z;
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
    int r02 = pMatrix->m[0][2];
    int r10 = pMatrix->m[1][0];
    int r11 = pMatrix->m[1][1];
    int r12 = pMatrix->m[1][2];
    int r22 = pMatrix->m[2][2];

    pAngles->vx = ratan2(
        -r12, M3dMaths_SquareRoot0(SquaredLength(r02, r22)));
    pAngles->vy = ratan2(r02, r22);
    pAngles->vz = ratan2(r10, r11);
}

/**
 * Convert an interior segment parameter to 20.12. For large denominators the
 * demo shifts the divisor instead. The direct path can return a negative
 * value when bit 19 of the numerator becomes the sign bit.
 */
static inline void SetSegmentParameter(int *t, int numerator, int denominator)
{
    if (denominator > M3DUTILS_DIRECT_DIVIDE_LIMIT)
        *t = numerator / (denominator >> M3DUTILS_FIXED_SHIFT);
    else
        *t = ToFixed(numerator) / denominator;
}

/**
 * Finds the nearest points on two line segments and returns their separation.
 *
 * The endpoint tests precede the fixed-point division. The direct division
 * can wrap even for an interior point, so a parameter can be negative.
 * The GTE performs the cross products, projections,
 * interpolation, and final squared-distance calculation.
 *
 * The PS1 uses the low five bits of each denominator shift count. Long,
 * nearly parallel segments can make ExtraShift reach 16 or 17. Shifting
 * a 32-bit value by 32 or 34 in C++ is undefined.
 *
 * @param L1Start Start of the first segment.
 * @param L1End End of the first segment.
 * @param L2Start Start of the second segment.
 * @param L2End End of the second segment.
 * @param PointL1 Receives the closest point on the first segment.
 * @param t1 Receives the first segment's fixed-point parameter.
 * @param PointL2 Receives the closest point on the second segment.
 * @param t2 Receives the second segment's fixed-point parameter.
 * @return Distance between the two selected points.
 */
int M3dUtils_LineLineClosestPoints(CVector *L1Start, CVector *L1End,
    CVector *L2Start, CVector *L2End, CVector *PointL1, int *t1,
    CVector *PointL2, int *t2) {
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
    int Numerator;
    int Denominator;
    int Shift;
    int ExtraShift;

    DL1 = (*L1End - *L1Start) >> M3DUTILS_FIXED_SHIFT;
    DL2 = (*L2End - *L2Start) >> M3DUTILS_FIXED_SHIFT;
    DStart = (*L1Start - *L2Start) >> M3DUTILS_FIXED_SHIFT;
    L1StartInt = *L1Start >> M3DUTILS_FIXED_SHIFT;
    L2StartInt = *L2Start >> M3DUTILS_FIXED_SHIFT;

    {
        gte_ldopv1(&DL1);
        gte_ldopv2(&DL2);
        gte_op0();
        gte_stlvnl(&V);
    }

    Shift = 0;
    while (V.vx > M3DUTILS_GTE_SAFE_COMPONENT ||
           V.vx < -M3DUTILS_GTE_SAFE_COMPONENT ||
           V.vy > M3DUTILS_GTE_SAFE_COMPONENT ||
           V.vy < -M3DUTILS_GTE_SAFE_COMPONENT ||
           V.vz > M3DUTILS_GTE_SAFE_COMPONENT ||
           V.vz < -M3DUTILS_GTE_SAFE_COMPONENT) {
        V >>= 1;
        Shift++;
    }

    {
        gte_ldlvl(&V);
        gte_sqr0();
        gte_stlvnl(&SquaredVec);
    }

    {
        gte_ldopv1(&DL2);
        gte_ldopv2(&DStart);
        gte_op0();
        gte_stlvnl(&CrossProd);
    }

    CrossProd >>= Shift;
    ExtraShift = 0;
    while (CrossProd.vx > M3DUTILS_GTE_SAFE_COMPONENT ||
           CrossProd.vx < -M3DUTILS_GTE_SAFE_COMPONENT ||
           CrossProd.vy > M3DUTILS_GTE_SAFE_COMPONENT ||
           CrossProd.vy < -M3DUTILS_GTE_SAFE_COMPONENT ||
           CrossProd.vz > M3DUTILS_GTE_SAFE_COMPONENT ||
           CrossProd.vz < -M3DUTILS_GTE_SAFE_COMPONENT) {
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
        SetSegmentParameter(t1, Numerator, Denominator);

        gte_ldlvnl(&L1StartInt);
        gte_ldlvl(&DL1);
        gte_lddp(*t1);
        gte_gpl12();
        gte_stlvnl(PointL1);
        *PointL1 <<= M3DUTILS_FIXED_SHIFT;
    }

    {
        gte_ldopv1(&DL1);
        gte_ldopv2(&DStart);
        gte_op0();
        gte_stlvnl(&CrossProd);
    }

    CrossProd >>= Shift;
    ExtraShift = 0;
    while (CrossProd.vx > M3DUTILS_GTE_SAFE_COMPONENT ||
           CrossProd.vx < -M3DUTILS_GTE_SAFE_COMPONENT ||
           CrossProd.vy > M3DUTILS_GTE_SAFE_COMPONENT ||
           CrossProd.vy < -M3DUTILS_GTE_SAFE_COMPONENT ||
           CrossProd.vz > M3DUTILS_GTE_SAFE_COMPONENT ||
           CrossProd.vz < -M3DUTILS_GTE_SAFE_COMPONENT) {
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
        SetSegmentParameter(t2, Numerator, Denominator);

        gte_ldlvnl(&L2StartInt);
        gte_ldlvl(&DL2);
        gte_lddp(*t2);
        gte_gpl12();
        gte_stlvnl(PointL2);
        *PointL2 <<= M3DUTILS_FIXED_SHIFT;
    }

    ApproachVec = (*PointL1 - *PointL2) >> M3DUTILS_FIXED_SHIFT;
    {
        gte_ldlvl(&ApproachVec);
        gte_sqr0();
        gte_stlvnl(&SquaredVec);
    }

    return M3dMaths_SquareRoot0(
        SumSquaredComponents(SquaredVec.vx, SquaredVec.vy, SquaredVec.vz));
}

/**
 * Normalizes a fixed-point vector after reducing it to the GTE input range.
 *
 * @param pV Vector to normalize in place.
 */
void M3dUtils_NormaliseVector(CVector * pV) {
    CVector VSqd;
    int Magnitude;

    while (pV->vx > M3DUTILS_GTE_SAFE_COMPONENT ||
           pV->vx < -M3DUTILS_GTE_SAFE_COMPONENT ||
           pV->vy > M3DUTILS_GTE_SAFE_COMPONENT ||
           pV->vy < -M3DUTILS_GTE_SAFE_COMPONENT ||
           pV->vz > M3DUTILS_GTE_SAFE_COMPONENT ||
           pV->vz < -M3DUTILS_GTE_SAFE_COMPONENT) {
        *pV >>= 1;
    }

    gte_ldlvl(pV);
    gte_sqr0();
    gte_stlvnl(&VSqd);

    Magnitude = M3dMaths_SquareRoot0(
        SumSquaredComponents(VSqd.vx, VSqd.vy, VSqd.vz));

    if (Magnitude != 0) {
        pV->vx = ToFixed(pV->vx) / Magnitude;
        pV->vy = ToFixed(pV->vy) / Magnitude;
        pV->vz = ToFixed(pV->vz) / Magnitude;
    } else {
        setVector(pV, ONE, 0, 0);
    }
}
