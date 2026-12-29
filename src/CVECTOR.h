#ifndef CVECTOR_INC_H
#define CVECTOR_INC_H

#include "TYPES.h"

struct CFriction;

/** Fraction bits of positions in the world and of every fixed-point number whose one is ONE. */
enum { FRACBITS = 12 };

/**
 * Game-space vector of three 20.12 fixed-point components. The `vx/vy/vz`
 * names match PSY-Q's VECTOR, but this is the game's own class.
 */
struct CVector {
    Sint32 vx;
    Sint32 vy;
    Sint32 vz;

    /** Leave the components unset. */
    CVector() {}
    /** Build a vector from three fixed-point components. */
    CVector(Sint32 a, Sint32 b, Sint32 c)
    {
        vx = a;
        vy = b;
        vz = c;
    }
    /** Assign all three fixed-point components. */
    void Set(Sint32 a, Sint32 b, Sint32 c)
    {
        vx = a;
        vy = b;
        vz = c;
    }
    /** Reset all three components to zero. */
    void Clear()
    {
        vx = vy = vz = 0;
    }
    /** Return this vector's length in whole units. */
    Sint32 Length() const;
    /**
     * Divide X and Y by the length; Z becomes that Y divided by it again, a
     * mistake of the original.
     */
    void Normalize();
    /** Clear components within half a unit of zero. */
    void KillSmall();
    /** Compare all three fixed-point components. */
    bool operator==(const CVector &v);
    /** Report whether any fixed-point component differs. */
    bool operator!=(const CVector &v);
    /** Return the component-wise negation of this vector. */
    CVector operator-() const;
    /** Add another vector component by component. */
    CVector &operator+=(const CVector &a);
    /** Subtract another vector component by component. */
    CVector &operator-=(const CVector &a);
    /** Multiply every component by an integer. */
    CVector &operator*=(const Sint32 &a);
    /** Divide every component by an integer. */
    CVector &operator/=(const Sint32 &a);
    /** Shift every component arithmetically right. */
    CVector &operator>>=(const Sint32 &a);
    /** Shift every component left. */
    CVector &operator<<=(const Sint32 &a);
    /** Reduce each component by itself shifted right by its friction shift. */
    CVector &operator%=(const CFriction &f);
};

#endif // CVECTOR_INC_H
