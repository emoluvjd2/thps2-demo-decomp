// Size and life of a smoke jet.
#ifndef SMOKE_INC_H
#define SMOKE_INC_H

#include "globals.h"

/** The life of a jet that never ends, and the number of points along a jet. */
enum {
    SMOKE_PERMANENT_LIFETIME = 65535,
    SMOKE_NUMPOINTS = 10,
    SMOKE_LAST_POINT = SMOKE_NUMPOINTS - 1,
};

#endif // SMOKE_INC_H
