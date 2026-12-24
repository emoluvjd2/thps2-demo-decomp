#ifndef THPS2_MODELJOINTS_H
#define THPS2_MODELJOINTS_H

#include "TYPES.h"
#include "SCENE.h"

/** One articulated-model link containing its part, parent part, pivot and parent link. */
typedef struct SLink {
    u16 Part;
    u16 ParentPart;
    SVector Pivot;
    u16 ParentLink;
} SLink;

/** One joint's angles and displacement. */
typedef struct SJoint {
    SVector Angles;
    SVector Displacement;
} SJoint;

#endif // THPS2_MODELJOINTS_H
