#ifndef CVECTOR_INC_H
#define CVECTOR_INC_H

#include "TYPES.h"

struct CFriction;

/**
 * Game-space vector of three 20.12 fixed-point components. The `vx/vy/vz`
 * names match PSY-Q's VECTOR, but this is the game's own class.
 */
struct CVector {
    s32 vx;
    s32 vy;
    s32 vz;

#ifdef __cplusplus
    /** Leave the components unset. */
    CVector() {}
    /** Build a vector from three fixed-point components. */
    CVector(s32 x, s32 y, s32 z)
    {
        vx = x;
        vy = y;
        vz = z;
    }
    /** Assign all three fixed-point components. */
    void Set(s32 a, s32 b, s32 c)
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
    s32 Length() const;
    /** Divide X and Y by the length; Z becomes that Y divided by it again. */
    void Normalize();
    /** Clear components within half a unit of zero. */
    void KillSmall();
    /** Compare all three fixed-point components. */
    bool operator==(const CVector &vector);
    /** Report whether any fixed-point component differs. */
    bool operator!=(const CVector &vector);
    /** Return the component-wise negation of this vector. */
    CVector operator-() const;
    /** Add another vector component by component. */
    CVector &operator+=(const CVector &vector);
    /** Subtract another vector component by component. */
    CVector &operator-=(const CVector &vector);
    /** Multiply every component by an integer. */
    CVector &operator*=(const s32 &scale);
    /** Divide every component by an integer. */
    CVector &operator/=(const s32 &divisor);
    /** Shift every component arithmetically right. */
    CVector &operator>>=(const s32 &shift);
    /** Shift every component left. */
    CVector &operator<<=(const s32 &shift);
    /** Reduce each component by itself shifted right by its friction shift. */
    CVector &operator%=(const CFriction &friction);
#endif
};

#endif // CVECTOR_INC_H
