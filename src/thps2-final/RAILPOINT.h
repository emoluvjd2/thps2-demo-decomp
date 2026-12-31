#ifndef RAILPOINT_INC_H
#define RAILPOINT_INC_H

#include "EDITORMEMORY.h"
#include "SCENE.h"
#include "TYPES.h"

/** One point in a generated rail string (24 bytes). */
struct RailPoint
{
    enum { NoModel = -1 };

    SVector Pos;
    /** Next point of the string, or null. */
    RailPoint *Next;
    /** The model in the park that the piece of rail after this point belongs to. */
    Sint32 ModelIndex;
    Sint32 Material;
    /** Whether the point is also in the string that is being compared. */
    Uint8 IsDoubleLink;

    /** Constructs an unlinked rail point with default flags. */
    RailPoint();
    /** Returns whether another point lies at the same position. */
    bool Compare(RailPoint *point);
};

#endif // RAILPOINT_INC_H
