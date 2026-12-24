// Animation decompression interface.
#ifndef DECOMP_INC_H
#define DECOMP_INC_H

#include "SCENE.h"

struct CSuper;

/** Return the bone matrices for pSuper's current animation frame. */
SMatrix *Decomp_GetAnimTransform(CSuper *pSuper);

#endif // DECOMP_INC_H
