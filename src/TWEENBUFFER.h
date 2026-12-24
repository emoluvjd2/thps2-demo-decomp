// Shared animation-tween workspace, defined by M3DUTILS.cpp.

#ifndef TWEENBUFFER_INC_H
#define TWEENBUFFER_INC_H

#include "SCENE.h"

enum { M3DUTILS_MAX_TWEEN_PARTS = 30 };

/** One scratch transform per part, indexed by the part's position in the pose. */
extern SMatrix TweenBuffer[M3DUTILS_MAX_TWEEN_PARTS];

#endif // TWEENBUFFER_INC_H
