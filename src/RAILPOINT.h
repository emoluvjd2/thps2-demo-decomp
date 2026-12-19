#ifndef RAILPOINT_INC_H
#define RAILPOINT_INC_H

#include "globals.h"

/** One point in a generated rail string (28 bytes). */
struct RailPoint : CClass {
    struct SVector Pos;
    struct RailPoint *Next;
    int ModelIndex;
    int Material;
    bool IsDoubleLink;

    /** Constructs an unlinked rail point with default flags. */
    RailPoint();
    ~RailPoint() {}
    /** Returns whether another point lies at the same position. */
    bool Compare(RailPoint *point);
};

#endif // RAILPOINT_INC_H
