#ifndef RAILSTRING_INC_H
#define RAILSTRING_INC_H

#include "TYPES.h"
#include "globals.h"
#include "RAILPOINT.h"

/** Generated rail string: bounds, point list, next-string link, loop flag and point count. */
struct RailString : CClass {
    SVector BoundsMin;
    SVector BoundsMax;
    struct RailPoint *PointList;
    struct RailString *Next;
    bool IsLoop;
    s32 NumPoints;

    /** Constructs an empty rail string. */
    RailString();
    /** Destroys every point linked into this string. */
    ~RailString();
    /** Appends one point and records whether it closes the string. */
    void AddPoint(RailPoint *new_point, bool is_loop);
    /** Ensures a closed rail string has counter-clockwise winding. */
    void MakeCCW(void);
    /** Copies and transforms every point from another rail string. */
    void CopyString(RailString *from, s32 xoff, s32 yoff, s32 zoff, s32 rot);
    /** Merges a compatible rail string into this string. */
    bool MergeString(RailString *string_from, bool debugify);
    /** Splits a doubly linked closed string into two strings. */
    RailString *SplitString(void);
    /** Recounts the points and recomputes the bounds. */
    s32 CountPoints(void);
};

#endif // RAILSTRING_INC_H
