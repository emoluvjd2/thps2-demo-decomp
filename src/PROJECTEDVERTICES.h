#ifndef PROJECTEDVERTICES_INC_H
#define PROJECTEDVERTICES_INC_H

#include "TYPES.h"

/** Projected screen coordinate and clipping state. */
struct SProjectedVertex {
    Sint16 X;
    Sint16 Y;
    Sint16 z;
    Uint16 Outcode;
};

/** First half of the workspace set up by M3dInit_InitAtStart. */
extern SProjectedVertex *ProjectedVertices;

#endif // PROJECTEDVERTICES_INC_H
