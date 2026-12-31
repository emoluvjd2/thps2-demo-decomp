#ifndef SSINCOS_INC_H
#define SSINCOS_INC_H

#include "TYPES.h"

/** One entry of rcossin_tbl: the sine and cosine of a 12-bit angle, 4096 = 1.0. */
struct SSinCos
{
    Sint16 Sin;
    Sint16 Cos;
};

#endif // SSINCOS_INC_H
