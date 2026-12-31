#ifndef THPS2_M3DSUPER_H
#define THPS2_M3DSUPER_H

#include "CSUPER.h"

struct Item;

/** Recover the CSuper when the caller has selected an articulated item. */
#define M3d_GetSuper(pItem) ((CSuper *)(pItem))

/** Return the Item that a body of the game starts with. */
#define M3d_GetItem(pBody) ((Item *)(pBody))

#endif // THPS2_M3DSUPER_H
