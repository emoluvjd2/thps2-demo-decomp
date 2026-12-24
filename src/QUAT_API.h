#ifndef QUAT_API_INC_H
#define QUAT_API_INC_H

#include "TYPES.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

struct CQuat;
struct CVector;

/** Compose two fixed-point quaternion rotations. */
CQuat operator*(const CQuat &left, const CQuat &right);

/** Build a unit quaternion from one direction vector. */
CQuat QFromV(const CVector &vector);

/** Build a quaternion for one rotation around the X axis. */
CQuat QFromXRot(Sint16 angle);

/** Build a quaternion for one rotation around the Y axis. */
CQuat QFromYRot(Sint16 angle);

/** Build a quaternion for one rotation around the Z axis. */
CQuat QFromZRot(Sint16 angle);

/** Convert one fixed-point quaternion to a rotation matrix. */
void QToM(const CQuat &quaternion, MATRIX &matrix);

/** Convert one rotation matrix to a fixed-point quaternion. */
void MToQ(const MATRIX &matrix, CQuat &quaternion);

/** Spherically interpolate between two fixed-point quaternions. */
void Quat_Slerp(
    CQuat begin, CQuat end, Sint32 time, CQuat &result);

#endif // QUAT_API_INC_H
