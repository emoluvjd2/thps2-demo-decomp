// Shared animation-tween workspace, defined by M3DUTILS.cpp.

#ifndef TWEENBUFFER_INC_H
#define TWEENBUFFER_INC_H

#include "SCENE.h"

/** Most parts of a model whose pose is worked out here. */
enum { MAX_PARTS = 30 };

/** One scratch transform per part, indexed by the part's position in the pose. */
extern SMatrix TweenBuffer[MAX_PARTS];

#endif // TWEENBUFFER_INC_H
