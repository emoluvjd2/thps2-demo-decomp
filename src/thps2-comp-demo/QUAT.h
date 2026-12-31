// Rotations as fixed-point quaternions.
#ifndef QUAT_INC_H
#define QUAT_INC_H

#include "TYPES.h"
#include "CVECTOR.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

#include "CCLASS.h"

/** A rotation; ONE stands for 1. */
struct CQuat : CClass
{
    Sint32 x;
    Sint32 y;
    Sint32 z;
    Sint32 w;
    /** No rotation. */
    CQuat() : x(0), y(0), z(0), w(ONE) {}
    /** A rotation from its four numbers. */
    CQuat(Sint32 a, Sint32 b, Sint32 c, Sint32 d) : x(a), y(b), z(c), w(d) {}
    /** Scale the quaternion to length one. */
    void Unit();
    /** Multiply this quaternion by q. */
    CQuat &operator*=(const CQuat &q);
};

/** Scale the quaternion to length one; one of length 0 stays as it is. */
inline void CQuat::Unit()
{
    Sint32 mag = SquareRoot0(x * x + y * y + z * z + w * w);
    if (mag == 0)
    {
        mag = 1;
    }
    x = (x << FRACBITS) / mag;
    y = (y << FRACBITS) / mag;
    z = (z << FRACBITS) / mag;
    w = (w << FRACBITS) / mag;
}

/** Multiply this quaternion by q. */
inline CQuat &CQuat::operator*=(const CQuat &q)
{
    Sint32 tempx;
    Sint32 tempy;
    Sint32 tempz;
    Sint32 tempw;

    tempw = w * q.w - x * q.x - y * q.y - z * q.z;
    tempx = w * q.x + x * q.w + y * q.z - z * q.y;
    tempy = w * q.y + y * q.w + z * q.x - x * q.z;
    tempz = w * q.z + z * q.w + x * q.y - y * q.x;

    x = tempx >> FRACBITS;
    y = tempy >> FRACBITS;
    z = tempz >> FRACBITS;
    w = tempw >> FRACBITS;
    return *this;
}

#include "QUAT_API.h"

#endif // QUAT_INC_H
