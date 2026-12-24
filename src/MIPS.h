#ifndef MIPS_INC_H
#define MIPS_INC_H

#include "TYPES.h"

struct CVector;

/** Packed file-size lists at the start of the hand-written MIPS module. */
struct SizesFileTable;
extern const SizesFileTable SizesFile;

/**
 * Returns the sign of a * b + c * d, computed in 64 bits.
 */
extern "C" Sint32 Mips_DotProd2Sign(Sint32 a, Sint32 b, Sint32 c, Sint32 d);

/**
 * Multiplies two fixed-point values and shifts the 64-bit product right by 12.
 */
Sint32 Mips_FixMul(Sint32 a, Sint32 b);

/**
 * Returns the fixed-point value of a * b + c * d: the 64-bit sum shifted right
 * by 12.
 */
extern "C" Sint32 Mips_DotProd2(Sint32 a, Sint32 b, Sint32 c, Sint32 d);

/**
 * Returns the fixed-point dot product of two vectors, summed in 64 bits and
 * shifted right by 12.
 */
Sint32 Mips_CVecDotProd(CVector *a, CVector *b);

#endif // MIPS_INC_H
