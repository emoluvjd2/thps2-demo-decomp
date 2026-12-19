// Interface for SHATTER.cpp.
#ifndef SHATTER_INC_H
#define SHATTER_INC_H

struct Item;

/** Split or shatter one face on an environmental item. */
int Shatter_Face(Item *pItem, unsigned int *pFace, int numSplits,
                 int makeFlash, int useFlags, int modifyFlags,
                 int tryToShatter);
/** Shatter an environmental item when its model permits it. */
int Shatter_Item(Item *pItem, int useFlags, int modifyFlags);
/** Play the glass-shatter sound if any glass shattered since the last call. */
void Shatter_MaybeMakeGlassShatterSound(void);

#endif // SHATTER_INC_H
