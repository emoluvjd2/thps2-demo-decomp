#ifndef RAILSTRING_INC_H
#define RAILSTRING_INC_H

#include "EDITORMEMORY.h"
#include "RAILPOINT.h"
#include "SCENE.h"
#include "TYPES.h"

/** Generated rail string: bounds, point list, next-string link, loop flag and point count. */
struct RailString
{
    SVector BoundsMin;
    SVector BoundsMax;
    struct RailPoint *PointList;
    struct RailString *Next;
    Uint8 IsLoop;
    Sint32 NumPoints;

    /** Constructs an empty rail string. */
    RailString();
    /** Destroys every point linked into this string. */
    ~RailString();
    /** Appends one point and records whether it closes the string. */
    void AddPoint(RailPoint *new_point, bool is_loop);
    /** Ensures a closed rail string has counter-clockwise winding. */
    void MakeCCW(void);
    /** Turns the order of the points around. */
    void ReverseString(void);
    /** Copies and transforms every point from another rail string. */
    void CopyString(RailString *from, Sint32 xoff, Sint32 yoff, Sint32 zoff, Sint32 rot, Sint32 out_model_index);
    /** Combines two loops, or two strings that are not loops, where they touch. */
    bool AttemptCombineString(RailString *string_from, Uint8 combine_type);
    /** Joins the ends of two strings that meet at a turn of less than 60 degrees. */
    bool AttemptCombineNonLoops(RailString *string_from);
    /** Makes one loop of two that share a side. */
    bool AttemptCombineLoops(RailString *string_from);
    /** Joins this string to the part of another that goes on straight from it. */
    bool AttemptCreateStraightRun(RailString *string_from, RailString **ppNewString);
    /** Splits a doubly linked closed string into two strings. */
    RailString *SplitLoop(void);
    /** How many points the string has. */
    Sint32 GetNumPoints(void) { return NumPoints; }
    /** Recounts the points and recomputes the bounds. */
    Sint32 CountPoints(void);
    /** Takes the points this string shares with another one out of it. */
    bool KillSegments(RailString *shared, RailString **ppNewString);
    /** Copies the part of another string that goes on nearly straight from an end of this one. */
    RailString *GetSharedObtuseSegments(RailString *other_string);
};

#endif // RAILSTRING_INC_H
