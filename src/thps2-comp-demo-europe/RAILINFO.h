#ifndef THPS2_RAILINFO_H
#define THPS2_RAILINFO_H

#include "TYPES.h"
#include "globals.h"
#include "RAILSTRING.h"

/** Collection of generated rail strings. */
struct RailInfo : CClass
{
    RailString *StringList;
    RailString *CurrentString;

    /** Construct an empty generated-rail collection. */
    RailInfo();
    /** Destroy every owned rail string. */
    ~RailInfo();
    /** Allocate and append one empty rail string. */
    RailString *NewString();
    /** Destroy every owned rail string and clear the list. */
    void Clear();
    /** Count the strings currently linked into this collection. */
    Sint32 CountStrings();
    /** Recount and total all points in the linked strings. */
    Sint32 CountPoints();
    /** Join a string to those here that it touches, or append it. */
    void MergeAdd(RailString *new_string, bool debugify);
};

#endif // THPS2_RAILINFO_H
