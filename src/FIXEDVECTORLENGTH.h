#ifndef FIXEDVECTORLENGTH_H
#define FIXEDVECTORLENGTH_H

#include "MIPS.h"
#include "M3DMATHS.h"

/**
 * A square root halves the number of fractional bits in a fixed-point
 * value. Shift the result left by six to return to 20.12 units.
 */
#define FIXED_SQRT(value) (M3dMaths_SquareRoot0(value) << 6)

#endif
