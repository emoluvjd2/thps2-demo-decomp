#ifndef M3DINITSTATE_INC_H
#define M3DINITSTATE_INC_H

#include "TYPES.h"

/* Renderer-initialization globals, defined by M3D.cpp. */
struct SRotatedVertex;

/** Default far depth assigned to models without an explicit LOD distance. */
extern Sint16 M3d_DefaultLODDistance;

/** Rotated vertices: the second half of the transformed-vertex workspace. */
extern SRotatedVertex *RotatedVertices;

#endif // M3DINITSTATE_INC_H
