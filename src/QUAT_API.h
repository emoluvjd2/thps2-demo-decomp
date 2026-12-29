#ifndef QUAT_API_INC_H
#define QUAT_API_INC_H

#include "TYPES.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

struct CQuat;
struct CVector;

/** Compose two fixed-point quaternion rotations. */
CQuat operator*(const CQuat &a, const CQuat &b);

/** Build a turn around a vector by the angle that is its length. */
CQuat QFromV(const CVector &v);

/** Build a quaternion for one rotation around the X axis. */
CQuat QFromXRot(Sint16 angle);

/** Build a quaternion for one rotation around the Y axis. */
CQuat QFromYRot(Sint16 angle);

/** Build a quaternion for one rotation around the Z axis. */
CQuat QFromZRot(Sint16 angle);

/** Convert one fixed-point quaternion to a rotation matrix. */
void QToM(const CQuat &q, MATRIX &m);

/** Convert one rotation matrix to a fixed-point quaternion. */
void MToQ(const MATRIX &m, CQuat &q);

/** Spherically interpolate between two fixed-point quaternions. */
void Quat_Slerp(
    CQuat p, CQuat q, Sint32 t, CQuat &qt);

#endif // QUAT_API_INC_H
