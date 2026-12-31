#ifndef THPS2_SMODEL_H
#define THPS2_SMODEL_H

#include "TYPES.h"
#include "MODELDATA.h"

/** Model flags used by the loader, renderer and level editor. */
enum SModelFlags {
    // Its faces were meant to reflect the surroundings, which this game no longer draws.
    // It only keeps the model's file from being drawn the fast way.
    MODELFLAGS_REFLECTIONMAPPED = 0x01,
    // An item of a level that only shatters as a whole, when the damage is forced.
    MODELFLAGS_SHATTERABLE = 0x02,
    // The same bit in the park editor: a covered floor, which stays hidden when the
    // cursor shows the other models again.
    MODELFLAGS_KEEPFLOORHIDDEN = 0x02,
    MODELFLAGS_LIT = 0x04,
    // One of the areas made for gaps and pungee pits. Nothing tests it.
    MODELFLAGS_NEWBOX = 0x08,
    MODELFLAGS_NONCOLLIDABLE = 0x10,
    MODELFLAGS_INVISIBLE = 0x20,
    MODELFLAGS_SUBDIVIDABLE = 0x40,
    MODELFLAGS_ALWAYSFACING = 0x100,
    MODELFLAGS_VIDEO = 0x200,
    MODELFLAGS_WIREFRAME = 0x400
};

/** Flags in the fourth halfword of a vertex and of its normal. */
enum {
    /** Other models use this vertex. */
    VERTEXFLAGS_STITCH = 0x01,
    /** The vertex is one of another model; its X is the number of the shared vertex times eight, the size of a vertex. */
    VERTEXFLAGS_GHOST = 0x02,
    /** The vertex is the place of a sprite. */
    VERTEXFLAGS_ALWAYSFACING = 0x10
};

/** The number of a shared vertex, shifted left by this, is the X of a VERTEXFLAGS_GHOST vertex. */
enum { Vertex_StitchShift = 3 };

/** End of a model's level-of-detail chain. */
enum { SModel_NoNextLOD = 0xffff };

/** Depth range zMax of a model that asks for the usual distance, M3d_DefaultLODDistance. */
enum { SModel_DefaultLODDistance = -1 };

/** Bytes in front of the packed face list, which follows the 28-byte header, vertices and normals. */
#define ModelFaceOffset(vertexCount, normalCount) (sizeof(SModel) - sizeof(SVECTOR) + ((vertexCount) + (normalCount)) * sizeof(SVECTOR))

#endif // THPS2_SMODEL_H
