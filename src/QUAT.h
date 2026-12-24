// Interface for QUAT.cpp.
#ifndef QUAT_INC_H
#define QUAT_INC_H

#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

#include "CCLASS.h"

/** Fixed-point quaternion derived from the shared polymorphic CClass. */
struct CQuat : CClass {
    s32 x;
    s32 y;
    s32 z;
    s32 w;
    /** Construct the fixed-point identity quaternion. */
    CQuat() : x(0), y(0), z(0), w(0x1000) {}
    /** Initialize the four fixed-point quaternion components. */
    CQuat(s32 a, s32 b, s32 c, s32 d) : x(a), y(b), z(c), w(d) {}
    void Unit();
    /** Compose this quaternion with another fixed-point rotation. */
    CQuat &operator*=(const CQuat &q);
};

/** Normalize a fixed-point quaternion in place. */
inline void CQuat::Unit() {
    s32 mag = SquareRoot0(x * x + y * y + z * z + w * w);
    if (mag == 0) {
        mag = 1;
    }
    x = (x << 12) / mag;
    y = (y << 12) / mag;
    z = (z << 12) / mag;
    w = (w << 12) / mag;
}

/** Compose this fixed-point quaternion with another quaternion. */
inline CQuat &CQuat::operator*=(const CQuat &q) {
    s32 tempx;
    s32 tempy;
    s32 tempz;
    s32 tempw;

    tempw = w * q.w - x * q.x - y * q.y - z * q.z;
    tempx = w * q.x + x * q.w + y * q.z - z * q.y;
    tempy = w * q.y + y * q.w + z * q.x - x * q.z;
    tempz = w * q.z + z * q.w + x * q.y - y * q.x;

    x = tempx >> 12;
    y = tempy >> 12;
    z = tempz >> 12;
    w = tempw >> 12;
    return *this;
}

#include "QUAT_API.h"

#endif // QUAT_INC_H
