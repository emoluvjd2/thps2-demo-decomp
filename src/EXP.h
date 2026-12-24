// Public explosion and flat-ripple interfaces.
#ifndef EXP_INC_H
#define EXP_INC_H

#include "TYPES.h"

struct Item;

/** Shatter an environmental item or its struck face after an explosion. */
void Exp_HitEnvItem(Item *pItem, u32 *pFace, s32 damage);

#endif // EXP_INC_H
