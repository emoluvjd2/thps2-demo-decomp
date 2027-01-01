#ifndef VERTICES_INC_H
#define VERTICES_INC_H

#include "TYPES.h"

/**
 * A vertex that has been rotated or projected, and the edges of the view it is
 * outside of.
 */
struct SVertex
{
    Sint16 X;
    Sint16 Y;
    Sint16 z;
    Uint16 Outcode;
};

/** Most vertices of a model. */
enum { MAXVERTICES = 400 };

/** The projected and the rotated vertices take half of the workspace each. */
enum { M3dWorkspaceEntries = 2 * MAXVERTICES };

/** The workspace, defined by M3D.cpp. */
extern SVertex Vertices[M3dWorkspaceEntries];

#endif // VERTICES_INC_H
