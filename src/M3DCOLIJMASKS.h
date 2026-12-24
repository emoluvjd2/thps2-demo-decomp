#ifndef M3DCOLIJMASKS_INC_H
#define M3DCOLIJMASKS_INC_H

#include "TYPES.h"

/* Collision-face masks, defined by M3DCOLIJ.cpp. */

/**
 * Face function-flag mask for the current line query: a face is tested only
 * if every bit of its word 3 that is clear in this mask is set.
 */
extern Uint32 M3dColij_ZeroMask;

/**
 * Face function-flag bits (upper half of face word 3) that exclude a face from
 * the current line query when any of them is set; set from the collision
 * check flags before each query.
 */
extern Uint32 M3dColij_OneMask;

#endif // M3DCOLIJMASKS_INC_H
