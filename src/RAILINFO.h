#ifndef THPS2_RAILINFO_H
#define THPS2_RAILINFO_H

#include "globals.h"

struct RailString;

/** Collection of generated rail strings. */
struct RailInfo : CClass {
    struct RailString *StringList;
    struct RailString *CurrentString;

    /** Construct an empty generated-rail collection. */
    RailInfo();
    /** Destroy every owned rail string. */
    ~RailInfo();
    /** Allocate and append one empty rail string. */
    RailString *NewString();
    /** Destroy every owned rail string and clear the list. */
    void Clear();
    /** Count the strings currently linked into this collection. */
    int CountStrings();
    /** Recount and total all points in the linked strings. */
    int CountPoints();
    /** Merge or append one candidate rail-string list. */
    void MergeAdd(RailString *new_string, bool debugify);
};

#endif // THPS2_RAILINFO_H
