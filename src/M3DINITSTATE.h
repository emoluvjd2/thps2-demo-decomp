#ifndef M3DINITSTATE_INC_H
#define M3DINITSTATE_INC_H

#include "TYPES.h"

struct SRotatedVertex;

/** Rotated vertices: the second half of the transformed-vertex workspace. */
extern SRotatedVertex *RotatedVertices;

/** Dimensions of the active display, in pixels. */
extern Uint32 Xres, Yres;

/** Horizontal and vertical pixel aspect corrections in 4.12 fixed point. */
extern Sint32 PixelAspectX, PixelAspectY;

/** Default far depth assigned to models without an explicit LOD distance. */
extern Sint16 M3d_DefaultLODDistance;

#endif // M3DINITSTATE_INC_H
