#ifndef THPS2_MODELJOINTS_H
#define THPS2_MODELJOINTS_H

#include "globals.h"

/** One articulated-model link containing its part, parent part, pivot and parent link. */
struct SLink {
    unsigned short Part;
    unsigned short ParentPart;
    struct SVector Pivot;
    unsigned short ParentLink;
};

/** One joint's angles and displacement. */
struct SJoint {
    struct SVector Angles;
    struct SVector Displacement;
};

#endif // THPS2_MODELJOINTS_H
