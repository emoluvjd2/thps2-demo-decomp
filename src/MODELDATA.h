#ifndef THPS2_MODELDATA_H
#define THPS2_MODELDATA_H

// Articulated-model links and poses share the scene coordinate types.
#include "TYPES.h"
#include "MODELJOINTS.h"
#include "SCENE.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

/** Compact per-part hook offset stored in region data. */
struct SHook {
    SVector Offset;
    Uint16 Part;
};

/** Runtime model record stored in each loaded PSX region. */
struct SModel {
    Uint16 Flags;
    Uint16 NumVertices;
    Uint16 NumNormals;
    Uint16 NumFaces;
    Sint32 Radius;
    /** Bounding box, stored as six short extents: xmax, xmin, ymax, ymin, zmax, zmin. */
    Vector Box;
    Sint16 zMax;
    Uint16 NextLOD;
    SVECTOR Vertices[1];
};

#endif // THPS2_MODELDATA_H
