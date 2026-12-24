// Interface for SHATTER.cpp.
#ifndef SHATTER_INC_H
#define SHATTER_INC_H

#include "TYPES.h"

struct Item;

/** Split or shatter one face on an environmental item. */
Sint32 Shatter_Face(Item *pItem, Uint32 *pFace, Sint32 numSplits,
                 Sint32 makeFlash, Sint32 useFlags, Sint32 modifyFlags,
                 Sint32 tryToShatter);
/** Shatter an environmental item when its model permits it. */
Sint32 Shatter_Item(Item *pItem, Sint32 useFlags, Sint32 modifyFlags);
/** Play the glass-shatter sound if any glass shattered since the last call. */
void Shatter_MaybeMakeGlassShatterSound(void);

#endif // SHATTER_INC_H
