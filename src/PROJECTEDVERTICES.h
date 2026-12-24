#ifndef PROJECTEDVERTICES_INC_H
#define PROJECTEDVERTICES_INC_H

#include "TYPES.h"

/** Projected screen coordinate and clipping state. */
struct SProjectedVertex {
    s16 X;
    s16 Y;
    s16 z;
    u16 Outcode;
};

/** First half of the workspace set up by M3dInit_InitAtStart. */
extern SProjectedVertex *ProjectedVertices;

#endif // PROJECTEDVERTICES_INC_H
