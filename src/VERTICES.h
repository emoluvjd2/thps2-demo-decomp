#ifndef VERTICES_INC_H
#define VERTICES_INC_H

#include "TYPES.h"

/** One entry in M3D's shared transformed-vertex workspace. */
struct SVertex {
    Sint16 X;
    Sint16 Y;
    Sint16 z;
    Uint16 Outcode;
};

/** The projected and rotated buffers occupy equal halves of the workspace. */
enum {
    M3dVerticesPerBuffer = 400,
    M3dWorkspaceEntries = 2 * M3dVerticesPerBuffer
};

extern SVertex Vertices[M3dWorkspaceEntries];

#endif // VERTICES_INC_H
