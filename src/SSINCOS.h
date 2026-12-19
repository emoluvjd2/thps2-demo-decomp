#ifndef SSINCOS_INC_H
#define SSINCOS_INC_H

/** One entry of rcossin_tbl: the sine and cosine of a 12-bit angle, 4096 = 1.0. */
struct SSinCos
{
    short Sin;
    short Cos;
};

#endif // SSINCOS_INC_H
