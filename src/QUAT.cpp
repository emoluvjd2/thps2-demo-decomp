// QUAT.cpp -- Fixed-point quaternion math.

#include "TYPES.h"
#include "QUAT.h"
#include "globals.h"
#include "UTILS.h"

#include "RCOSSIN.h"
#include "M3DMATHS.h"

/** Half of pi with 11 fractional bits. */
static const Uint32 HALFPI = 3217;

/** Closer than this to equal or opposite, the angle between two rotations is too small to divide by its sine. */
enum { EPSILON = 128 };

/** The axis that follows each axis (x, y, z, then x again), used by MToQ. */
static Sint32 next[3] = { 1, 2, 0 };

/**
 * Compose two fixed-point rotations. The result is the Hamilton product b * a.
 *
 * @param a Second factor of the product.
 * @param b First factor of the product.
 * @return The composed quaternion.
 */
CQuat operator*(const CQuat &a, const CQuat &b) {
    CQuat q = b;
    q *= a;
    return q;
}

/**
 * Builds a fixed-point quaternion from an axis vector whose length is the
 * rotation angle.
 *
 * @param v Axis-and-angle vector.
 * @return Quaternion representing the requested axis rotation.
 */
CQuat QFromV(const CVector &v) {
    Uint32 mag = M3dMaths_SquareRoot0(v.vx * v.vx + v.vy * v.vy + v.vz * v.vz);

    if (mag == 0) {
        return CQuat();
    }

    // VectorNormal uses only the three coordinates shared by CVector and VECTOR.
    CVector tempv;
    VectorNormal((VECTOR *)&v, (VECTOR *)&tempv);

    Sint32 cos2 = Cosine(mag >> 1);
    Sint32 sin2 = Sine(mag >> 1);
    return CQuat(sin2 * tempv.vx >> FRACBITS, sin2 * tempv.vy >> FRACBITS,
                 sin2 * tempv.vz >> FRACBITS, cos2);
}

/**
 * Builds a quaternion representing an X-axis rotation.
 *
 * @param angle Fixed-point rotation angle.
 * @return Quaternion representing the X-axis rotation.
 */
CQuat QFromXRot(Sint16 angle) {
    Sint32 cos2 = Cosine(angle >> 1);
    Sint32 sin2 = Sine(angle >> 1);
    return CQuat(sin2, 0, 0, cos2);
}

/**
 * Builds a quaternion representing a Y-axis rotation.
 *
 * @param angle Fixed-point rotation angle.
 * @return Quaternion representing the Y-axis rotation.
 */
CQuat QFromYRot(Sint16 angle) {
    Sint32 cos2 = Cosine(angle >> 1);
    Sint32 sin2 = Sine(angle >> 1);
    return CQuat(0, sin2, 0, cos2);
}

/**
 * Builds a quaternion representing a Z-axis rotation.
 *
 * @param angle Fixed-point rotation angle.
 * @return Quaternion representing the Z-axis rotation.
 */
CQuat QFromZRot(Sint16 angle) {
    Sint32 cos2 = Cosine(angle >> 1);
    Sint32 sin2 = Sine(angle >> 1);
    return CQuat(0, 0, sin2, cos2);
}

/**
 * Convert a quaternion into a fixed-point rotation matrix without a move.
 * Every product is needed twice, so one bit less is shifted out.
 *
 * @param q  Source fixed-point unit quaternion.
 * @param m  Destination rotation matrix.
 */
void QToM(const CQuat &q, MATRIX &m) {
    Sint32 wx, wy, wz, xx, xy, xz, yy, yz, zz;
    wx = (q.w * q.x) >> (FRACBITS - 1);
    wy = (q.w * q.y) >> (FRACBITS - 1);
    wz = (q.w * q.z) >> (FRACBITS - 1);
    xx = (q.x * q.x) >> (FRACBITS - 1);
    xy = (q.x * q.y) >> (FRACBITS - 1);
    xz = (q.x * q.z) >> (FRACBITS - 1);
    yy = (q.y * q.y) >> (FRACBITS - 1);
    yz = (q.y * q.z) >> (FRACBITS - 1);
    zz = (q.z * q.z) >> (FRACBITS - 1);
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    m.m[0][0] = ONE - (yy + zz);
    m.m[0][1] = xy + wz;
    m.m[0][2] = xz - wy;
    m.m[1][0] = xy - wz;
    m.m[1][1] = ONE - (xx + zz);
    m.m[1][2] = yz + wx;
    m.m[2][0] = xz + wy;
    m.m[2][1] = yz - wx;
    m.m[2][2] = ONE - (xx + yy);
}

/**
 * Converts a fixed-point rotation matrix into a quaternion.
 *
 * @param m  Source rotation matrix.
 * @param q  Quaternion to write.
 */
void MToQ(const MATRIX &m, CQuat &q) {
    Sint32 tr;
    Sint32 s;
    Sint32 i;
    Sint32 j;
    Sint32 k;

    tr = m.m[0][0] + m.m[1][1] + m.m[2][2];

    if (tr > 0) {
        s = SquareRoot0((tr + ONE) << FRACBITS);
        q.w = s >> 1;

        if (s != 0) {
            s = ONE * ONE / 2 / s;
        }

        q.x = ((m.m[1][2] - m.m[2][1]) * s) >> FRACBITS;
        q.y = ((m.m[2][0] - m.m[0][2]) * s) >> FRACBITS;
        q.z = ((m.m[0][1] - m.m[1][0]) * s) >> FRACBITS;
    } else {
        i = (m.m[0][0] < m.m[1][1]);
        if (m.m[i][i] < m.m[2][2]) {
            i = 2;
        }

        j = next[i];
        k = next[j];
        s = SquareRoot0((m.m[i][i] - (m.m[j][j] + m.m[k][k]) + ONE) << FRACBITS);

        switch (i) {
            case 0:
                q.x = s >> 1;
                break;
            case 1:
                q.y = s >> 1;
                break;
            case 2:
                q.z = s >> 1;
                break;
        }

        if (s != 0) {
            s = ONE * ONE / 2 / s;
        }

        q.w = ((m.m[j][k] - m.m[k][j]) * s) >> FRACBITS;

        switch (j) {
            case 0:
                q.x = ((m.m[i][j] + m.m[j][i]) * s) >> FRACBITS;
                break;
            case 1:
                q.y = ((m.m[i][j] + m.m[j][i]) * s) >> FRACBITS;
                break;
            case 2:
                q.z = ((m.m[i][j] + m.m[j][i]) * s) >> FRACBITS;
                break;
        }

        switch (k) {
            case 0:
                q.x = ((m.m[i][k] + m.m[k][i]) * s) >> FRACBITS;
                break;
            case 1:
                q.y = ((m.m[i][k] + m.m[k][i]) * s) >> FRACBITS;
                break;
            case 2:
                q.z = ((m.m[i][k] + m.m[k][i]) * s) >> FRACBITS;
                break;
        }
    }
}

/**
 * Interpolates between two quaternions the short way around, and scales the
 * result to length one.
 *
 * @param p  Starting quaternion.
 * @param q  Ending quaternion.
 * @param t  Fixed-point interpolation amount.
 * @param qt Interpolated quaternion.
 */
void Quat_Slerp(CQuat p, CQuat q, Sint32 t, CQuat &qt) {
    Sint32 omega, cosom, sinom, sclp, sclq;

    p.Unit();
    q.Unit();

    cosom = (p.x * q.x + p.y * q.y + p.z * q.z + p.w * q.w) >> FRACBITS;
    if (cosom < 0) {
        cosom = -cosom;
        p.x = -p.x;
        p.y = -p.y;
        p.z = -p.z;
        p.w = -p.w;
    }

    if (cosom > ONE) {
        cosom = ONE;
    }

    if (cosom + ONE > EPSILON) {
        if (ONE - cosom > EPSILON) {
            omega = Utils_ArcCos(cosom);
            sinom = Sine(omega);
            sclp = (Sine(((ONE - t) * omega) >> FRACBITS) << FRACBITS) / sinom;
            sclq = (Sine((t * omega) >> FRACBITS) << FRACBITS) / sinom;
        } else {
            sclp = ONE - t;
            sclq = t;
        }

        qt.x = (sclp * p.x + sclq * q.x) >> FRACBITS;
        qt.y = (sclp * p.y + sclq * q.y) >> FRACBITS;
        qt.z = (sclp * p.z + sclq * q.z) >> FRACBITS;
        qt.w = (sclp * p.w + sclq * q.w) >> FRACBITS;
    } else {
        // This is for two that are nearly opposite, but never runs: the cosine is not
        // negative here. It has two mistakes. The other rotation is meant to be at
        // right angles to p, which takes p.x and not -p.x; and the angle is in radians,
        // although the sine table wants 4096 to a turn.
        qt.x = -p.y;
        qt.y = -p.x;
        qt.z = -p.w;
        qt.w = p.z;
        sclp = Sine(((ONE - t) * HALFPI) >> 11);
        sclq = Sine((t * HALFPI) >> 11);
        qt.x = (sclp * p.x + sclq * qt.x) >> FRACBITS;
        qt.y = (sclp * p.y + sclq * qt.y) >> FRACBITS;
        qt.z = (sclp * p.z + sclq * qt.z) >> FRACBITS;
        qt.w = (sclp * p.w + sclq * qt.w) >> FRACBITS;
    }

    qt.Unit();
}
