#ifndef RAILPOINT_INC_H
#define RAILPOINT_INC_H

#include "TYPES.h"
#include "globals.h"

/** One point in a generated rail string (28 bytes). */
struct RailPoint : CClass
{
    SVector Pos;
    /** Next point of the string, or null. */
    RailPoint *Next;
    /** ModelIndex of a point that was not made from a model. */
    enum { NoModel = -1 };
    /** The model in the park that the piece of rail after this point belongs to. */
    Sint32 ModelIndex;
    Sint32 Material;
    /** Set where two strings were joined, so that a split does not start there. */
    bool IsDoubleLink;

    /** Constructs an unlinked rail point with default flags. */
    RailPoint();
    /** Returns whether another point lies at the same position. */
    bool Compare(RailPoint *point);
};

#endif // RAILPOINT_INC_H
