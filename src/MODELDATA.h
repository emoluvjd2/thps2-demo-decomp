#ifndef THPS2_MODELDATA_H
#define THPS2_MODELDATA_H

// Articulated-model links and poses share the scene coordinate types.
#include "TYPES.h"
#include "MODELJOINTS.h"
#include "SCENE.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

/** Compact per-part hook offset stored in region data. */
typedef struct SHook {
    SVector Offset;
    u16 Part;
} SHook;

/** Runtime model record stored in each loaded PSX region. */
typedef struct SModel {
    u16 Flags;
    u16 NumVertices;
    u16 NumNormals;
    u16 NumFaces;
    s32 Radius;
    /** Bounding box, stored as six short extents: xmax, xmin, ymax, ymin, zmax, zmin. */
    Vector Box;
    s16 zMax;
    u16 NextLOD;
    SVECTOR Vertices[1];
} SModel;

#endif // THPS2_MODELDATA_H
