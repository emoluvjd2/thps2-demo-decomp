#ifndef THPS2_MODELJOINTS_H
#define THPS2_MODELJOINTS_H

#include "TYPES.h"
#include "SCENE.h"

/** One articulated-model link containing its part, parent part, pivot and parent link. */
struct SLink
{
    Uint16 Part;
    Uint16 ParentPart;
    SVector Pivot;
    Uint16 ParentLink;
};

/** One joint's angles and displacement. */
struct SJoint
{
    SVector Angles;
    SVector Displacement;
};

#endif // THPS2_MODELJOINTS_H
