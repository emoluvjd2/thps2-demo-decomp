#ifndef THPS2_SMODEL_H
#define THPS2_SMODEL_H

#include "globals.h"

#include <LIBGTE.H>

/** Model flags used by the loader, renderer and level editor. */
enum SModelFlags
{
    // The editor cursor leaves covered floors hidden when restoring other models.
    SModel_KeepFloorHidden = 0x02,
    SModel_HasUVs = 0x04,
    SModel_AllFacesNonSolid = 0x10,
    SModel_Hidden = 0x20,
    SModel_EnvironmentMapped = 0x40,
    SModel_HasSprites = 0x100,
    SModel_Video = 0x200,
    SModel_Wireframe = 0x400
};

/** End of a model's level-of-detail chain. */
enum { SModel_NoNextLOD = 0xffff };

/** Runtime model record stored in each loaded PSX region. */
struct SModel {
    unsigned short Flags;
    unsigned short NumVertices;
    unsigned short NumNormals;
    unsigned short NumFaces;
    int Radius;
    /** Bounding box, stored as six short extents: xmax, xmin, ymax, ymin, zmax, zmin. */
    Vector Box;
    short zMax;
    unsigned short NextLOD;
    SVECTOR Vertices[1];
};

#endif
