// Header for TAPES.cpp
#ifndef TAPES_INC_H
#define TAPES_INC_H

struct CTape;

/** Create a tape pickup that moves between two camera-relative positions. */
CTape *Tape_Create(
    int x, int y, int z, int Size,
    int x2, int y2, int z2, int Size2);

#endif // TAPES_INC_H
