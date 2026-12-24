#ifndef RAILPOINT_INC_H
#define RAILPOINT_INC_H

#include "TYPES.h"
#include "globals.h"

/** One point in a generated rail string (28 bytes). */
struct RailPoint : CClass {
    SVector Pos;
    struct RailPoint *Next;
    Sint32 ModelIndex;
    Sint32 Material;
    bool IsDoubleLink;

    /** Constructs an unlinked rail point with default flags. */
    RailPoint();
    ~RailPoint() {}
    /** Returns whether another point lies at the same position. */
    bool Compare(RailPoint *point);
};

#endif // RAILPOINT_INC_H
