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
    Sint32 NumPoints;

    /** Constructs an empty rail string. */
    RailString();
    /** Destroys every point linked into this string. */
    ~RailString();
    /** Appends one point and records whether it closes the string. */
    void AddPoint(RailPoint *new_point, bool is_loop);
    /** Ensures a closed rail string has counter-clockwise winding. */
    void MakeCCW(void);
    /** Copies and transforms every point from another rail string. */
    void CopyString(RailString *from, Sint32 xoff, Sint32 yoff, Sint32 zoff, Sint32 rot);
    /** Merges a compatible rail string into this string. */
    bool MergeString(RailString *string_from, bool debugify);
    /** Splits a doubly linked closed string into two strings. */
    RailString *SplitString(void);
    /** Recounts the points and recomputes the bounds. */
    Sint32 CountPoints(void);
};

#endif // RAILSTRING_INC_H
