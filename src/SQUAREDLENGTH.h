#ifndef SQUAREDLENGTH_H
#define SQUAREDLENGTH_H

#include "TYPES.h"

/** Keep the low 32 bits of the squared length even when a product exceeds INT_MAX. */
static inline u32 SquaredLength(u32 x, u32 y, u32 z = 0)
{
    return x * x + y * y + z * z;
}

/** Sum the GTE's squared components. Two inputs of -32768 already give 2^31. */
static inline u32 SumSquaredComponents(u32 xx, u32 yy, u32 zz)
{
    return xx + yy + zz;
}

#endif // SQUAREDLENGTH_H
