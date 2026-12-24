#ifndef CFRICTION_INC_H
#define CFRICTION_INC_H

#include "TYPES.h"

/** Three component-specific binary friction shifts. */
struct CFriction {
    Uint8 vx;
    Uint8 vy;
    Uint8 vz;

#ifdef __cplusplus
    /** Leave all three shifts uninitialized. */
    CFriction() {}

    /** Construct three component-specific friction shifts. */
    CFriction(Uint8 x, Uint8 y, Uint8 z)
        : vx(x), vy(y), vz(z) {}

    /** Assign all three component-specific friction shifts. */
    void Set(Uint8 x, Uint8 y, Uint8 z)
    {
        vx = x;
        vy = y;
        vz = z;
    }

#endif
};

#endif // CFRICTION_INC_H
