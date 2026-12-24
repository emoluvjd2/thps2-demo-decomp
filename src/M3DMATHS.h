#ifndef M3DMATHS_H
#define M3DMATHS_H

#include "TYPES.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

/** Approximate the square root of the unsigned input word using a table of 16-bit values. */
s32 M3dMaths_SquareRoot0(s32 value);

/** Divide the unsigned 64-bit product using a wrapping 32-bit remainder. */
s32 M3dMaths_MulDiv64(s32 value, s32 multiplier, s32 divisor);

/** Copy the rotation words from one matrix to another. */
void M3dMaths_CopyMat(u16 *source, u16 *destination);

/** Transpose the rotation words from one matrix into another. */
void M3dMaths_TransposeMat(
    u16 *source, u16 *destination);

/** Transform the vector currently loaded in the GTE by a rotation matrix. */
void M3dMaths_TransformLastVec(u16 *matrix);

/** Three-component short vector taken by the routines that work on the GTE's current vector. */
struct Vec {
    s16 vx;
    s16 vy;
    s16 vz;
};

/** Clear the nine rotation words of a matrix. */
void M3dMaths_ZeroMat(u16 *matrix);

/** Load a rotation matrix into the GTE and transform GTE vector 0 by it. */
void M3dMaths_TransformVec0(u16 *matrix);

/** Return the length of the vector currently loaded in the GTE. */
s32 M3dMaths_LastVecMagnitude(void);

/** Cross a vector with the one currently loaded in the GTE, keeping 12 fraction bits. */
void M3dMaths_CrossWithLastVec12(Vec *vector);

/** Scale the vector currently loaded in the GTE to a length of 4096. */
void M3dMaths_NormaliseLastVec(void);

/** Multiply the vector currently loaded in the GTE by a 4.12 fixed-point scale. */
void M3dMaths_ScaleLastVec12(s32 scale);

/** Multiply the vector currently loaded in the GTE by a 4.12 scale and add a vector to it. */
void M3dMaths_AddScaledLastVec12(Vec *vector, s32 scale);

/** Multiply the input matrix by the current GTE rotation matrix. */
void M3dMaths_MulRotMatrix(MATRIX *source, MATRIX *destination);

/** Multiply the input matrix by the current GTE light colour matrix. */
void M3dMaths_MulLcmMatrix(MATRIX *source, MATRIX *destination);

struct Item;

/** Initialize a GTE matrix rotation to the identity transform. */
void M3dMaths_SetIdentityRotation(MATRIX *matrix);

/** Build a Y-X-Z rotation matrix from packed Euler angles. */
void M3dMaths_RotMatrixYXZ(SVECTOR *angles, MATRIX *matrix);

/** Apply an item's fixed-point scale to a rotation matrix. */
void M3dMaths_ScaleMatrix(Item *item, MATRIX *matrix);

#endif // M3DMATHS_H
