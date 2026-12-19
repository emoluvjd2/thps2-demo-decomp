#ifndef M3DMATHS_H
#define M3DMATHS_H

#include <SYS/TYPES.H>
#include <LIBGTE.H>

/** Approximate the square root of the unsigned input word using a table of 16-bit values. */
int M3dMaths_SquareRoot0(int value);

/** Divide the unsigned 64-bit product using a wrapping 32-bit remainder. */
int M3dMaths_MulDiv64(int value, int multiplier, int divisor);

/** Copy the rotation words from one matrix to another. */
void M3dMaths_CopyMat(unsigned short *source, unsigned short *destination);

/** Transpose the rotation words from one matrix into another. */
void M3dMaths_TransposeMat(
    unsigned short *source, unsigned short *destination);

/** Transform the vector currently loaded in the GTE by a rotation matrix. */
void M3dMaths_TransformLastVec(unsigned short *matrix);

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
