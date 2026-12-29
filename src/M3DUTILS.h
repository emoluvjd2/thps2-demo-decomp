// Animation of articulated models, their hooks, and vector helpers.
#ifndef M3DUTILS_INC_H
#define M3DUTILS_INC_H

#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

#include "globals.h"

struct CSuper;

/** Read a region's model-hook packet. */
void M3dUtils_ReadHooksPacket(CSuper *pSuper, void *pPacket);
/**
 * Resolve a numbered model hook into world space.
 * @param pResult A CVector: only its three components are written.
 */
void M3dUtils_GetHookPosition(VECTOR *pResult, CSuper *pSuper, Sint32 Hook);
/**
 * Resolve an explicit model hook into world space.
 * @param pResult A CVector: only its three components are written.
 */
void M3dUtils_GetDynamicHookPosition(
    VECTOR *pResult, CSuper *pSuper, SHook *pHook);
/** Build the current interpolated model pose. */
void M3dUtils_InBetween(CSuper *pSuper);
/** Interpolate packed animation vectors into TweenBuffer. */
void M3dUtils_InterpolateVectors(Sint32 NumVectors, Sint32 Interval,
    Uint32 *pAnimFile, Item *pItem, Sint32 Part, Sint32 NumParts);
/** Convert a rotation matrix to Euler angles. */
void M3dUtils_AnglesFromMatrix(SVECTOR *pAngles, MATRIX *pMatrix);
/** Find the closest points on two fixed-point line segments, and return how far apart they are. */
Sint32 M3dUtils_LineLineClosestPoints(CVector *L1Start, CVector *L1End,
    CVector *L2Start, CVector *L2End, CVector *PointL1, Sint32 *t1,
    CVector *PointL2, Sint32 *t2);
/** Normalize a fixed-point vector in place. */
void M3dUtils_NormaliseVector(CVector *pV);

#endif // M3DUTILS_INC_H
