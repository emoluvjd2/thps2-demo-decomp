#ifndef RCOSSIN_INC_H
#define RCOSSIN_INC_H

#include "ANGLE.h"
#include "SSINCOS.h"

/**
 * LIBGTE's CSTBL exports a label on the first of 4096 sine/cosine pairs.
 * The SDK owns the data. Index SinCosTable with a 12-bit angle.
 */
extern const SSinCos rcossin_tbl;
static const SSinCos *const SinCosTable = &rcossin_tbl;

/** Sine and cosine of an angle in 4096ths of a turn, with 12 fraction bits. */
#define Sine(angle)   (SinCosTable[(angle) & AngleMask].Sin)
#define Cosine(angle) (SinCosTable[(angle) & AngleMask].Cos)

#endif // RCOSSIN_INC_H
