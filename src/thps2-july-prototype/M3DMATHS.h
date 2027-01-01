#ifndef M3DMATHS_H
#define M3DMATHS_H

#include "TYPES.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>
#include "CSVECTOR.h"
#include "CVECTOR.h"
#include "globals.h"

/** The axes of the world, to say along which one something mostly moves. */
enum { AXIS_X, AXIS_Y, AXIS_Z };

/** Approximate the square root of the unsigned input word using a table of 16-bit values. */
Sint32 M3dMaths_SquareRoot0(Sint32 x);

/** Divide the 64-bit product of two unsigned numbers by a third. */
Sint32 M3dMaths_MulDiv64(Sint32 m1, Sint32 m2, Sint32 d);

/** Copy the rotation words from one matrix to another. */
void M3dMaths_CopyMat(Uint16 *pSource, Uint16 *pDest);

/** Transpose the rotation words from one matrix into another. */
void M3dMaths_TransposeMat(Uint16 *pSource, Uint16 *pDest);

/** Transform the vector currently loaded in the GTE by a rotation matrix. */
void M3dMaths_TransformLastVec(Uint16 *pMat);

/** Multiply the input matrix by the current GTE rotation matrix. */
void M3dMaths_MulRotMatrix(MATRIX *pMatrixIn, MATRIX *pMatrixOut);

/** Multiply the input matrix by the current GTE light color matrix. */
void M3dMaths_MulLcmMatrix(MATRIX *pMatrixIn, MATRIX *pMatrixOut);

struct Item;

/** Initialize a GTE matrix rotation to the identity transform. */
void M3dMaths_SetIdentityRotation(MATRIX *pMatrix);

/** Build a Y-X-Z rotation matrix from packed Euler angles. */
void M3dMaths_RotMatrixYXZ(SVECTOR *pAngles, MATRIX *pMatrix);

/** Pass the angles of an item, a body or a bit to a routine that takes Sony's vector. */
#define M3dMaths_GteAngles(angles) ((SVECTOR *)&(angles))

/** Apply an item's fixed-point scale to a rotation matrix. */
void M3dMaths_ScaleMatrix(Item *pItem, MATRIX *pMatrix);

/** Return the magnitude of a number. */
static inline Sint32 Abs(Sint32 value)
{
    return (value ^ (value >> 31)) - (value >> 31);
}

#endif // M3DMATHS_H
