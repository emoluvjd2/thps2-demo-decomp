#ifndef FIXEDVECTORLENGTH_H
#define FIXEDVECTORLENGTH_H

#include "MIPS.h"
#include "M3DMATHS.h"

/**
 * Return a vector's length in 20.12 fixed point. The square root of the
 * fixed-point dot product has six fractional bits, so restore the other six.
 * The table result fits in 16 bits, leaving room for the shift in an int.
 */
static inline int FixedVectorLength(CVector &v)
{
    const int dot = Mips_CVecDotProd(&v, &v);
    return M3dMaths_SquareRoot0(dot) << 6;
}

#endif
