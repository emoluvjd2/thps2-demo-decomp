// Declarations for SMOKE.cpp.
#ifndef SMOKE_INC_H
#define SMOKE_INC_H

#include "globals.h"

/** Storage size of one smoke jet. */
enum { SMOKE_JET_STORAGE_SIZE = 364 };

enum
{
    SMOKE_PERMANENT_LIFETIME = 65535,
    SMOKE_POINT_COUNT = 10,
    SMOKE_LAST_POINT = SMOKE_POINT_COUNT - 1,
};

#endif // SMOKE_INC_H
