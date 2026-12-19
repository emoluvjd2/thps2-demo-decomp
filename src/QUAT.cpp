// QUAT.cpp -- Fixed-point quaternion math.
// Object: QUAT.CPP, text 0x80078214-0x800790B0

#include "QUAT.h"
#include "globals.h"
#include "UTILS.h"

#include "RCOSSIN.h"
#include "M3DMATHS.h"
#include "SQUAREDLENGTH.h"

/** Return the signed 4.12 sine of a rotation angle. */
static inline short Sine(int angle) {
    return SinCosTable[angle & SinCosAngleMask].Sin;
}

// Cyclic successor of each axis index (x->y->z->x), used by MToQ.
static int next[3] = { 1, 2, 0 };

// Functions

/**
 * Compose two fixed-point rotations. The game computes the Hamilton product b * a.
 *
 * Address:   0x80078214
 *
 * @param a Left operand of the operator.
 * @param b Right operand of the operator.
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
    // Camera corrections can overflow a signed word even when squaring a single axis.
    const unsigned int mag = M3dMaths_SquareRoot0(SquaredLength(v.vx, v.vy, v.vz));

    if (mag == 0) {
        return CQuat();
    }

    // VectorNormal uses only the three coordinates shared by CVector and VECTOR.
    CVector tempv;
    VectorNormal((VECTOR *)&v, (VECTOR *)&tempv);

    int cos2 = SinCosTable[(mag >> 1) & SinCosAngleMask].Cos;
    int sin2 = SinCosTable[(mag >> 1) & SinCosAngleMask].Sin;
    return CQuat(sin2 * tempv.vx >> 12, sin2 * tempv.vy >> 12,
                 sin2 * tempv.vz >> 12, cos2);
}

/**
 * Builds a quaternion representing an X-axis rotation.
 *
 * @param angle Fixed-point rotation angle.
 * @return Quaternion representing the X-axis rotation.
 */
CQuat QFromXRot(short angle) {
    int cos2 = SinCosTable[(angle >> 1) & SinCosAngleMask].Cos;
    int sin2 = SinCosTable[(angle >> 1) & SinCosAngleMask].Sin;
    return CQuat(sin2, 0, 0, cos2);
}

/**
 * Builds a quaternion representing a Y-axis rotation.
 *
 * @param angle Fixed-point rotation angle.
 * @return Quaternion representing the Y-axis rotation.
 */
CQuat QFromYRot(short angle) {
    int cos2 = SinCosTable[(angle >> 1) & SinCosAngleMask].Cos;
    int sin2 = SinCosTable[(angle >> 1) & SinCosAngleMask].Sin;
    return CQuat(0, sin2, 0, cos2);
}

/**
 * Builds a quaternion representing a Z-axis rotation.
 *
 * @param angle Fixed-point rotation angle.
 * @return Quaternion representing the Z-axis rotation.
 */
CQuat QFromZRot(short angle) {
    int cos2 = SinCosTable[(angle >> 1) & SinCosAngleMask].Cos;
    int sin2 = SinCosTable[(angle >> 1) & SinCosAngleMask].Sin;
    return CQuat(0, 0, sin2, cos2);
}

/**
 * Convert a quaternion into a fixed-point rotation matrix.
 *
 * @param q  Source fixed-point unit quaternion.
 * @param m  Destination rotation matrix.
 */
void QToM(const CQuat & q, MATRIX & m) {
    int wx, wy, wz, xx, xy, xz, yy, yz, zz;
    wx = (q.w * q.x) >> 11;
    wy = (q.w * q.y) >> 11;
    wz = (q.w * q.z) >> 11;
    xx = (q.x * q.x) >> 11;
    xy = (q.x * q.y) >> 11;
    xz = (q.x * q.z) >> 11;
    yy = (q.y * q.y) >> 11;
    yz = (q.y * q.z) >> 11;
    zz = (q.z * q.z) >> 11;
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    m.m[0][0] = 0x1000 - (yy + zz);
    m.m[0][1] = xy + wz;
    m.m[0][2] = xz - wy;
    m.m[1][0] = xy - wz;
    m.m[1][1] = 0x1000 - (xx + zz);
    m.m[1][2] = yz + wx;
    m.m[2][0] = xz + wy;
    m.m[2][1] = yz - wx;
    m.m[2][2] = 0x1000 - (xx + yy);
    return;
}

/**
 * Converts a fixed-point rotation matrix into a quaternion.
 *
 * @param m  Source rotation matrix.
 * @param q  Quaternion to write.
 */
void MToQ(const MATRIX & m, CQuat & q) {
    int tr = m.m[0][0] + m.m[1][1] + m.m[2][2];
    int s;

    if (tr > 0) {
        s = SquareRoot0((tr + 0x1000) << 12);
        q.w = s >> 1;

        if (s != 0) {
            s = 0x800000 / s;
        }

        q.x = ((m.m[1][2] - m.m[2][1]) * s) >> 12;
        q.y = ((m.m[2][0] - m.m[0][2]) * s) >> 12;
        q.z = ((m.m[0][1] - m.m[1][0]) * s) >> 12;
    } else {
        int i = (m.m[0][0] < m.m[1][1]);
        if (m.m[i][i] < m.m[2][2]) {
            i = 2;
        }

        int j = next[i];
        int k = next[j];
        s = SquareRoot0((m.m[i][i] - (m.m[j][j] + m.m[k][k]) + 0x1000) << 12);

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
            s = 0x800000 / s;
        }

        q.w = ((m.m[j][k] - m.m[k][j]) * s) >> 12;

        switch (j) {
            case 0:
                q.x = ((m.m[i][j] + m.m[j][i]) * s) >> 12;
                break;
            case 1:
                q.y = ((m.m[i][j] + m.m[j][i]) * s) >> 12;
                break;
            case 2:
                q.z = ((m.m[i][j] + m.m[j][i]) * s) >> 12;
                break;
        }

        switch (k) {
            case 0:
                q.x = ((m.m[i][k] + m.m[k][i]) * s) >> 12;
                break;
            case 1:
                q.y = ((m.m[i][k] + m.m[k][i]) * s) >> 12;
                break;
            case 2:
                q.z = ((m.m[i][k] + m.m[k][i]) * s) >> 12;
                break;
        }
    }
}

/**
 * Interpolates between two quaternions and writes a normalized result.
 *
 * @param p  Starting quaternion.
 * @param q  Ending quaternion.
 * @param t  Fixed-point interpolation amount.
 * @param qt Interpolated quaternion.
 */
void Quat_Slerp(CQuat p, CQuat q, int t, CQuat & qt) {
    int omega, cosom, sinom, sclp, sclq;

    p.Unit();
    q.Unit();

    cosom = (p.x * q.x + p.y * q.y + p.z * q.z + p.w * q.w) >> 12;
    if (cosom < 0) {
        cosom = -cosom;
        p.x = -p.x;
        p.y = -p.y;
        p.z = -p.z;
        p.w = -p.w;
    }

    if (cosom > 0x1000) {
        cosom = 0x1000;
    }

    if (cosom + 0x1000 >= 129) {
        if (0x1000 - cosom >= 129) {
            omega = Utils_ArcCos(cosom);
            sinom = Sine(omega);
            sclp = (Sine(((0x1000 - t) * omega) >> 12) << 12) / sinom;
            sclq = (Sine((t * omega) >> 12) << 12) / sinom;
        } else {
            sclp = 0x1000 - t;
            sclq = t;
        }

        qt.x = (sclp * p.x + sclq * q.x) >> 12;
        qt.y = (sclp * p.y + sclq * q.y) >> 12;
        qt.z = (sclp * p.z + sclq * q.z) >> 12;
        qt.w = (sclp * p.w + sclq * q.w) >> 12;
    } else {
        qt.x = -p.y;
        qt.y = -p.x;
        qt.z = -p.w;
        qt.w = p.z;
        sclp = Sine(((Uint32)((0x1000 - t) * 3217)) >> 11);
        sclq = Sine(((Uint32)(t * 3217)) >> 11);
        qt.x = (sclp * p.x + sclq * qt.x) >> 12;
        qt.y = (sclp * p.y + sclq * qt.y) >> 12;
        qt.z = (sclp * p.z + sclq * qt.z) >> 12;
        qt.w = (sclp * p.w + sclq * qt.w) >> 12;
    }

    qt.Unit();
}
