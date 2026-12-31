// SQRTTAB.cpp -- Square-root lookup table.

#include "TYPES.h"

enum { SQRT_TABLE_ENTRY_COUNT = 3072 };

/**
 * Square roots of 1024.5 to 4095.5 in steps of one, with ten fraction bits.
 * SQRTTAB.inc has the values, without their fractions.
 */
Uint16 SqrtTable[SQRT_TABLE_ENTRY_COUNT] = {
#include "SQRTTAB.inc"
};
