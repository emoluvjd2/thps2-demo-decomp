// Header for TAPES.cpp
#ifndef TAPES_INC_H
#define TAPES_INC_H

#include "TYPES.h"

struct CTape;

/** Create a tape pickup that moves between two camera-relative positions. */
CTape *Tape_Create(
    s32 x, s32 y, s32 z, s32 Size,
    s32 x2, s32 y2, s32 z2, s32 Size2);

#endif // TAPES_INC_H
