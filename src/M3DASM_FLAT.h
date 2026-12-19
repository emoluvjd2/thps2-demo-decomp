#ifndef THPS2_M3DASM_FLAT_H
#define THPS2_M3DASM_FLAT_H

struct Item;

/** Hand-written M3D assembly routines with C linkage. */
extern "C" {
/**
 * Test each item in a list against the view frustum, setting item flag 0x8000
 * on items outside it (and on items with flag 0x1000 or a cameraMask bit set)
 * and clearing it on the rest.
 */
void M3dAsm_BoundingSpherePreprocessing(Item *items, int cameraMask);

/**
 * Update the water bits in the outcodes of the vertices just transformed;
 * clipValue selects which side of the water plane sets them.
 */
void M3dAsm_OutcodeVerticesInWater(int count, int clipValue);

/** Compact an ordering table; callers ignore the integer result. */
int CompactOTagR(unsigned int *orderingTable, int size);
}

#endif // THPS2_M3DASM_FLAT_H
