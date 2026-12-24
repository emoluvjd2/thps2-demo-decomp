#ifndef SQUAREDLENGTH_H
#define SQUAREDLENGTH_H

#include "TYPES.h"

/** Keep the low 32 bits of the squared length even when a product exceeds INT_MAX. */
static inline Uint32 SquaredLength(Uint32 x, Uint32 y, Uint32 z = 0)
{
    return x * x + y * y + z * z;
}

/** Sum the GTE's squared components. Two inputs of -32768 already give 2^31. */
static inline Uint32 SumSquaredComponents(Uint32 xx, Uint32 yy, Uint32 zz)
{
    return xx + yy + zz;
}

#endif // SQUAREDLENGTH_H
