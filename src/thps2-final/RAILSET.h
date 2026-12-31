#ifndef RAILSET_INC_H
#define RAILSET_INC_H

#include "EDITORMEMORY.h"
#include "RAILSTRING.h"
#include "TYPES.h"

/** What MergeString did with the two strings. */
enum MergeResult {
    COMBINE_NOTHING,
    /** The other string has no points any more. */
    COMBINE_SUCCESS,
    /** The other string took a part of the set's string over. */
    COMBINE_ADDED_SEGMENTS,
    /** The string of the set took a part of the other one over. */
    COMBINE_DELETED_SEGMENTS
};

/** Collection of generated rail strings. */
struct RailSet
{
    RailString *StringList;
    RailString *CurrentString;
    /** When the merging of the rails began. */
    Sint32 StartTime;

    /** Constructs an empty collection. */
    RailSet();
    /** Destroys every owned rail string. */
    ~RailSet();
    /** Allocates and appends one empty rail string. */
    RailString *NewString();
    /** Destroys every owned rail string and clears the list. */
    void Clear();
    /** Counts the strings currently linked into this collection. */
    Sint32 CountStrings();
    /** Recounts and totals all points in the linked strings. */
    Sint32 CountPoints();
    /** Moves the strings of another collection into this one, merging those that touch. */
    void MergeAdd(RailSet *merge_set, Uint8 combine_type);
    /** Merges a string with the first string of this collection. */
    Uint8 MergeString(RailString *string, Uint8 combine_type);
    /** Takes the first string out of the collection. */
    RailString *PopString();
    /** Appends one string. */
    void AddString(RailString *string);
};

#endif // RAILSET_INC_H
