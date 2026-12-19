// MIPS.cpp -- C++ equivalents of the MIPS.S fixed-point maths routines, and
// the file-size table stored with them
// Object: MIPS.S, text 0x8006B024-0x8006B1E4
// MIPS.S is hand-written assembly; this file states what each routine computes.

#include "globals.h"
#include "MIPS.h"

typedef signed long long MipsSignedWide;
typedef unsigned long long MipsUnsignedWide;

/**
 * Little-endian access to the two words of a 64-bit intermediate.
 */
union MipsWideValue {
    MipsUnsignedWide whole;
    struct {
        unsigned int low;
        unsigned int high;
    } word;
};

/**
 * Named lists of file sizes, each list ended by 0xFFFFFFFF.  Front_Init points
 * pSizeData at this table.
 */
const SizesFileTable SizesFile = {
        {
            "common",
            {0x800, 0x800, 0x71800, 0x7000, 0xD000, 0, 0xFFFFFFFF}
        },
        {
            "skate_t",
            {0x7E800, 0x7000, 0xD000, 0x32000, 0x1800, 0xFFFFFFFF}
        },
        {
            "skschl_t",
            {0x7E800, 0x7000, 0xD000, 0x52800, 0x5800, 0x76000,
             0xFFFFFFFF}
        },
        {
            "skvans_t",
            {0x7E800, 0x7000, 0xD000, 0, 0x33000, 0xFFFFFFFF}
        },
        0
    };

/**
 * Return the sign of a * b + c * d, computed in 64 bits.
 *
 * @return -1 for a negative sum, 0 for zero, or 1 for a positive sum.
 */
extern "C" int Mips_DotProd2Sign(int a, int b, int c, int d)
{
    MipsWideValue value;
    int sign = 1;

    value.whole = (MipsUnsignedWide)((MipsSignedWide)a * b)
                + (MipsUnsignedWide)((MipsSignedWide)c * d);
    if (!(value.word.low | value.word.high))
    {
        sign = 0;
    }
    else if (value.word.high & 0x80000000U)
    {
        sign = -1;
    }
    return sign;
}

/**
 * Multiply two signed 20.12 fixed-point values: returns bits 12 through 43 of
 * the full 64-bit product.
 */
int Mips_FixMul(int a, int b)
{
    MipsWideValue value;

    value.whole = (MipsUnsignedWide)((MipsSignedWide)a * b);
    unsigned int low = value.word.low;
    unsigned int high = value.word.high;
    low >>= 12;
    high <<= 20;
    return high | low;
}

/**
 * Return the fixed-point value of a * b + c * d: bits 12 through 43 of the
 * 64-bit sum of the two products.
 */
extern "C" int Mips_DotProd2(int a, int b, int c, int d)
{
    MipsWideValue value;

    value.whole = (MipsUnsignedWide)((MipsSignedWide)a * b)
                + (MipsUnsignedWide)((MipsSignedWide)c * d);
    unsigned int low = value.word.low;
    unsigned int high = value.word.high;
    low >>= 12;
    high <<= 20;
    return high | low;
}

/**
 * Return the fixed-point dot product of two vectors: bits 12 through 43 of the
 * 64-bit sum of the component products.
 */
int Mips_CVecDotProd(CVector *a, CVector *b)
{
    MipsWideValue value;

    value.whole = (MipsUnsignedWide)((MipsSignedWide)a->vx * b->vx)
                + (MipsUnsignedWide)((MipsSignedWide)a->vy * b->vy)
                + (MipsUnsignedWide)((MipsSignedWide)a->vz * b->vz);
    unsigned int high = value.word.high << 20;
    unsigned int low = value.word.low >> 12;
    high |= low;
    return high;
}
