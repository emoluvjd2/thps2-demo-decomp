// Damage to the items of the environment.
#ifndef EXP_INC_H
#define EXP_INC_H

#include "TYPES.h"

struct Item;

/** Damage that shatters any item whose model can be shattered. */
enum { ExpForceDamage = 0xFFFF };

/** Shatter an item of the environment, or one of its faces. */
void Exp_HitEnvItem(Item *pItem, Uint32 *pFace, Sint32 Damage);

#endif // EXP_INC_H
