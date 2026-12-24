#ifndef CFRICTION_INC_H
#define CFRICTION_INC_H

#include "TYPES.h"

/** Three component-specific binary friction shifts. */
struct CFriction {
    u8 vx;
    u8 vy;
    u8 vz;

#ifdef __cplusplus
    /** Leave all three shifts uninitialized. */
    CFriction() {}

    /** Construct three component-specific friction shifts. */
    CFriction(u8 x, u8 y, u8 z)
        : vx(x), vy(y), vz(z) {}

    /** Assign all three component-specific friction shifts. */
    void Set(u8 x, u8 y, u8 z)
    {
        vx = x;
        vy = y;
        vz = z;
    }

#endif
};

#endif // CFRICTION_INC_H
