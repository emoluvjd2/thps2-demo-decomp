// MIPS.cpp -- C++ equivalents of the MIPS.S fixed-point maths routines, and
// the file-size table stored with them
// MIPS.S is hand-written assembly; this file states what each routine computes.

#include "TYPES.h"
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
        Uint32 low;
        Uint32 high;
    } word;
};

/**
 * A loading-gauge record. The name includes its terminator. Ordinary word
 * alignment places the first file size at the next four-byte boundary.
 * Zero is a valid file size, so each list has a separate end marker.
 */
template<Uint32 NameBytes, Uint32 FileCount>
struct FileSizeList {
    char name[NameBytes];
    Uint32 sizes[FileCount];
    Uint32 endOfList;
};

/**
 * The last list is followed by an empty name. MIPS.S ends the table
 * at byte 145 and aligns the first instruction on the following word.
 */
struct SizesFileTable {
    FileSizeList<sizeof("common"), 6> common;
    FileSizeList<sizeof("skate_t"), 5> skate;
    FileSizeList<sizeof("skschl_t"), 6> school;
    FileSizeList<sizeof("skvans_t"), 5> vans;
    char endOfTable;
};

/** File sizes in bytes, rounded to CD sectors in the original table. */
const Uint32 EndOfSizeList = ~0;
const SizesFileTable SizesFile = {
    {"common",   {2048, 2048, 464896, 28672, 53248, 0}, EndOfSizeList},
    {"skate_t",  {518144, 28672, 53248, 204800, 6144}, EndOfSizeList},
    {"skschl_t", {518144, 28672, 53248, 337920, 22528, 483328}, EndOfSizeList},
    {"skvans_t", {518144, 28672, 53248, 0, 208896}, EndOfSizeList},
    '\0'
};

/**
 * Return the sign of a * b + c * d, computed in 64 bits.
 *
 * @return -1 for a negative sum, 0 for zero, or 1 for a positive sum.
 */
extern "C" Sint32 Mips_DotProd2Sign(Sint32 a, Sint32 b, Sint32 c, Sint32 d)
{
    MipsWideValue value;
    Sint32 sign = 1;

    value.whole = (MipsUnsignedWide)((MipsSignedWide)a * b)
                + (MipsUnsignedWide)((MipsSignedWide)c * d);
    if (!(value.word.low | value.word.high))
    {
        sign = 0;
    }
    else if (value.word.high & 0x80000000)
    {
        sign = -1;
    }
    return sign;
}

/**
 * Multiply two signed 20.12 fixed-point values: returns bits 12 through 43 of
 * the full 64-bit product.
 */
Sint32 Mips_FixMul(Sint32 a, Sint32 b)
{
    MipsWideValue value;

    value.whole = (MipsUnsignedWide)((MipsSignedWide)a * b);
    Uint32 low = value.word.low;
    Uint32 high = value.word.high;
    low >>= 12;
    high <<= 20;
    return high | low;
}

/**
 * Return the fixed-point value of a * b + c * d: bits 12 through 43 of the
 * 64-bit sum of the two products.
 */
extern "C" Sint32 Mips_DotProd2(Sint32 a, Sint32 b, Sint32 c, Sint32 d)
{
    MipsWideValue value;

    value.whole = (MipsUnsignedWide)((MipsSignedWide)a * b)
                + (MipsUnsignedWide)((MipsSignedWide)c * d);
    Uint32 low = value.word.low;
    Uint32 high = value.word.high;
    low >>= 12;
    high <<= 20;
    return high | low;
}

/**
 * Return the fixed-point dot product of two vectors: bits 12 through 43 of the
 * 64-bit sum of the component products.
 */
Sint32 Mips_CVecDotProd(CVector *a, CVector *b)
{
    MipsWideValue value;

    value.whole = (MipsUnsignedWide)((MipsSignedWide)a->vx * b->vx)
                + (MipsUnsignedWide)((MipsSignedWide)a->vy * b->vy)
                + (MipsUnsignedWide)((MipsSignedWide)a->vz * b->vz);
    Uint32 high = value.word.high << 20;
    Uint32 low = value.word.low >> 12;
    high |= low;
    return high;
}
