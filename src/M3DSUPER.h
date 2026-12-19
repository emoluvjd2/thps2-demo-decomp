#ifndef THPS2_M3DSUPER_H
#define THPS2_M3DSUPER_H

#include "CSUPER.h"

struct Item;

/** Recover the CSuper when the caller has selected an articulated item. */
static inline CSuper *M3d_GetSuper(Item *pItem) {
    return reinterpret_cast<CSuper *>(pItem);
}

/** Pass an articulated model through the shared renderer Item interface. */
static inline Item *M3d_GetItem(CSuper *pSuper) {
    return reinterpret_cast<Item *>(pSuper);
}

/** Reflect the first basis vector of a model's rotation matrix. */
static inline void M3d_MirrorTransform(CSuper *pSuper) {
    pSuper->mTransform.m[0][0] = -pSuper->mTransform.m[0][0];
    pSuper->mTransform.m[1][0] = -pSuper->mTransform.m[1][0];
    pSuper->mTransform.m[2][0] = -pSuper->mTransform.m[2][0];
}

#endif // THPS2_M3DSUPER_H
