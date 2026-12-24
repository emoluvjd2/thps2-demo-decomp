#ifndef VERTICES_INC_H
#define VERTICES_INC_H

#include "TYPES.h"

/** One entry in M3D's shared transformed-vertex workspace. */
struct SVertex {
    s16 X;
    s16 Y;
    s16 z;
    u16 Outcode;
};

/** The projected and rotated buffers occupy equal halves of the workspace. */
enum {
    M3dVerticesPerBuffer = 400,
    M3dWorkspaceEntries = 2 * M3dVerticesPerBuffer
};

extern SVertex Vertices[M3dWorkspaceEntries];

#endif // VERTICES_INC_H
