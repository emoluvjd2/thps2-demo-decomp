#ifndef RCOSSIN_INC_H
#define RCOSSIN_INC_H

#include "SSINCOS.h"

/** Wrap an angle to the 4096 entries in one turn. */
enum { SinCosAngleMask = 0xFFF };

/**
 * LIBGTE's CSTBL exports a label on the first of 4096 sine/cosine pairs.
 * The SDK owns the data. Index SinCosTable with a 12-bit angle.
 */
extern const SSinCos rcossin_tbl;
static const SSinCos *const SinCosTable = &rcossin_tbl;

#endif // RCOSSIN_INC_H
