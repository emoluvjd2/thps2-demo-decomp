#ifndef CFRICTION_INC_H
#define CFRICTION_INC_H

#include "TYPES.h"

/** How far the speed on each axis is shifted right to get what it loses in a frame. */
struct CFriction {
    Uint8 vx;
    Uint8 vy;
    Uint8 vz;

    /** Leave all three shifts uninitialized. */
    CFriction() {}

    /** Set the friction on each axis. */
    CFriction(Uint8 x, Uint8 y, Uint8 z)
        : vx(x), vy(y), vz(z) {}

    /** Set the friction on each axis. */
    void Set(Uint8 a, Uint8 b, Uint8 c)
    {
        vx = a;
        vy = b;
        vz = c;
    }
};

#endif // CFRICTION_INC_H
