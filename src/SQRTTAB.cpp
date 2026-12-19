// SQRTTAB.cpp -- Square-root lookup table.
// Object: sqrttab.obj

enum
{
    SQRT_TABLE_ENTRY_COUNT = 3072,
};

/**
 * Ten-bit fixed-point square-root samples for inputs from 1024.5 through
 * 4095.5.  SQRTTAB.inc holds the samples; tools/generate_sqrttab.py generates
 * it from an integer formula.
 */
unsigned short SqrtTable[SQRT_TABLE_ENTRY_COUNT] = {
#include "SQRTTAB.inc"
};
