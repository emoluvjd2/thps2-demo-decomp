#ifndef MIPS_INC_H
#define MIPS_INC_H

struct CVector;

/**
 * One file-size record whose name occupies eight bytes and which has seven
 * size values.
 */
struct SizesFileCommonRecord {
    char name[8];
    unsigned int sizes[7];
};

/**
 * One file-size record whose name occupies eight bytes and which has six
 * size values.
 */
struct SizesFileSkateRecord {
    char name[8];
    unsigned int sizes[6];
};

/**
 * One file-size record whose name occupies twelve bytes and which has seven
 * size values.
 */
struct SizesFileSchoolRecord {
    char name[12];
    unsigned int sizes[7];
};

/**
 * One file-size record whose name occupies twelve bytes and which has six
 * size values.
 */
struct SizesFileVansRecord {
    char name[12];
    unsigned int sizes[6];
};

/**
 * Named lists of file sizes, each list ended by 0xFFFFFFFF, read by the front
 * end.
 */
struct SizesFileTable {
    SizesFileCommonRecord common;
    SizesFileSkateRecord skate;
    SizesFileSchoolRecord school;
    SizesFileVansRecord vans;
    unsigned int padding;
};

extern const SizesFileTable SizesFile;

/**
 * Returns the sign of a * b + c * d, computed in 64 bits.
 */
extern "C" int Mips_DotProd2Sign(int a, int b, int c, int d);

/**
 * Multiplies two fixed-point values and shifts the 64-bit product right by 12.
 */
int Mips_FixMul(int a, int b);

/**
 * Returns the fixed-point value of a * b + c * d: the 64-bit sum shifted right
 * by 12.
 */
extern "C" int Mips_DotProd2(int a, int b, int c, int d);

/**
 * Returns the fixed-point dot product of two vectors, summed in 64 bits and
 * shifted right by 12.
 */
int Mips_CVecDotProd(CVector *a, CVector *b);

#endif // MIPS_INC_H
