#ifndef SUSPENDDISTANCE_INC_H
#define SUSPENDDISTANCE_INC_H

#include "TYPES.h"

/**
 * Distance beyond which environmental objects may be suspended, defined by
 * OB.cpp.
 */
extern Uint32 SuspendDistance;

/** Its value where the level sets none. */
enum { DEFAULT_SUSPEND_DISTANCE = 13000 };

#endif // SUSPENDDISTANCE_INC_H
