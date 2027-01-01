#ifndef CSVECTOR_INC_H
#define CSVECTOR_INC_H

#include "TYPES.h"
#include "ANGLE.h"

struct CFriction;

/** Packed three-component short vector used for angles and directions. */
struct CSVector
{
    Sint16 vx;
    Sint16 vy;
    Sint16 vz;

#ifdef __cplusplus
    /** Leave the components unset. */
    CSVector() {}
    /** Build a vector from three short components. */
    CSVector(Sint16 x, Sint16 y, Sint16 z)
    {
        vx = x;
        vy = y;
        vz = z;
    }
    /** Assign all three short-vector components. */
    void Set(Sint16 a, Sint16 b, Sint16 c)
    {
        vx = a;
        vy = b;
        vz = c;
    }
    /** Keep the low twelve bits of every component (angles 0 to 4095). */
    void Mask();
    /** Clear components between -1 and 1. */
    void KillSmall();
    /** Add another vector component by component. */
    CSVector &operator+=(const CSVector &a);
    /** Divide every component by an integer. */
    CSVector &operator/=(const Sint32 &a);
    /** Reduce each component by itself shifted right by its friction shift. */
    CSVector &operator%=(const CFriction &f);
#endif
};

#endif // CSVECTOR_INC_H
