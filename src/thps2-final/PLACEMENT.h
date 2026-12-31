#ifndef THPS2_PLACEMENT_H
#define THPS2_PLACEMENT_H

#include "TYPES.h"

/** Return caller-provided storage for placement construction. */
inline void *operator new(Uint32, void *storage)
{
    return storage;
}

#endif // THPS2_PLACEMENT_H
