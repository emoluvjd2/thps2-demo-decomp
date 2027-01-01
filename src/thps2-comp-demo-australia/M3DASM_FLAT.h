#ifndef THPS2_M3DASM_FLAT_H
#define THPS2_M3DASM_FLAT_H

#include "TYPES.h"

struct Item;

/** Hand-written M3D assembly routines with C linkage. */
extern "C"
{
/**
 * Test each item in a list against the view frustum. ITEMFLAGS_CULL is set on the items
 * outside it, and on those with ITEMFLAGS_INVISIBLE or a flag of WhichInactiveFlag; it is
 * cleared on the rest.
 */
void M3dAsm_BoundingSpherePreprocessing(Item *pItem, Sint32 WhichInactiveFlag);

/**
 * Update the water bits in the outcodes of the vertices just transformed;
 * ClipWhat selects which side of the water plane sets them.
 */
void M3dAsm_OutcodeVerticesInWater(Sint32 NumVerts, Sint32 ClipWhat);

/** Take the empty entries out of an ordering table. */
void CompactOTagR(Uint32 *pOT, Sint32 iNumEntries);
}

#endif // THPS2_M3DASM_FLAT_H
