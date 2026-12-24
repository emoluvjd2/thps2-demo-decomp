#ifndef THPS2_M3DASM_FLAT_H
#define THPS2_M3DASM_FLAT_H

#include "TYPES.h"

struct Item;

/** Hand-written M3D assembly routines with C linkage. */
extern "C" {
/**
 * Test each item in a list against the view frustum, setting item flag 0x8000
 * on items outside it (and on items with flag 0x1000 or a cameraMask bit set)
 * and clearing it on the rest.
 */
void M3dAsm_BoundingSpherePreprocessing(Item *items, s32 cameraMask);

/**
 * Update the water bits in the outcodes of the vertices just transformed;
 * clipValue selects which side of the water plane sets them.
 */
void M3dAsm_OutcodeVerticesInWater(s32 count, s32 clipValue);

/** Compact an ordering table; callers ignore the integer result. */
s32 CompactOTagR(u32 *orderingTable, s32 size);
}

#endif // THPS2_M3DASM_FLAT_H
