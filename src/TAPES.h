// Header for TAPES.cpp
#ifndef TAPES_INC_H
#define TAPES_INC_H

#include "TYPES.h"

struct CTape;

/** Create a tape pickup that moves between two camera-relative positions. */
CTape *Tape_Create(
    Sint32 x, Sint32 y, Sint32 z, Sint32 Size,
    Sint32 x2, Sint32 y2, Sint32 z2, Sint32 Size2);

#endif // TAPES_INC_H
