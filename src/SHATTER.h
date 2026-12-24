// Interface for SHATTER.cpp.
#ifndef SHATTER_INC_H
#define SHATTER_INC_H

#include "TYPES.h"

struct Item;

/** Split or shatter one face on an environmental item. */
s32 Shatter_Face(Item *pItem, u32 *pFace, s32 numSplits,
                 s32 makeFlash, s32 useFlags, s32 modifyFlags,
                 s32 tryToShatter);
/** Shatter an environmental item when its model permits it. */
s32 Shatter_Item(Item *pItem, s32 useFlags, s32 modifyFlags);
/** Play the glass-shatter sound if any glass shattered since the last call. */
void Shatter_MaybeMakeGlassShatterSound(void);

#endif // SHATTER_INC_H
