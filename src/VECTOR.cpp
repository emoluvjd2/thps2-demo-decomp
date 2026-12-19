// VECTOR.cpp -- CVector and CSVector arithmetic
// Object: VECTOR.CPP, text 0x8004EF00-0x8004F784
//
// CVector::Length squares its components with the GTE SQR command.

#include "TYPES.h"

#include <INLINE_C.H>
#include "CFRICTION.h"

#include "CSVECTOR.h"

#include "CVECTOR.h"

// Prototypes
#include "CVECTOROPS.h"

// Externals
#include "M3DMATHS.h"
#include "SQUAREDLENGTH.h"

// Functions

/**
 * Computes the vector magnitude using the GTE SQR command.
 *
 * @return Length in whole units; the components are shifted down from 12-bit
 *         fixed point before they are squared.
 */
int CVector::Length() const {
    CVector u;
    u.vx = vx >> 12;
    u.vy = vy >> 12;
    u.vz = vz >> 12;
    gte_ldlvl(&u);
    gte_sqr0();
    gte_stlvnl(&u);
    return M3dMaths_SquareRoot0(SumSquaredComponents(u.vx, u.vy, u.vz));
}


/**
 * Divides X and Y by the vector's length.  Z is set to the divided Y divided by
 * the length again, not to Z divided by the length.
 */
void CVector::Normalize() {
    int length = Length();
    int normalizedY = vy / length;
    int normalizedX = vx / length;
    int normalizedZ = normalizedY / length;
    vx = normalizedX;
    vy = normalizedY;
    vz = normalizedZ;
}


/**
 * Clears components whose magnitude is at most one half-unit in 12-bit fixed point.
 */
void CVector::KillSmall() {
    if ((unsigned)(vx + 0x800) < 4097u) vx = 0;
    if ((unsigned)(vy + 0x800) < 4097u) vy = 0;
    if ((unsigned)(vz + 0x800) < 4097u) vz = 0;
}


/**
 * Adds another vector component by component.
 *
 * @param a Vector to add.
 * @return This vector after addition.
 */
CVector &CVector::operator+=(const CVector &a) {
    vx += a.vx;
    vy += a.vy;
    vz += a.vz;
    return *this;
}


/**
 * Subtracts another vector component by component.
 *
 * @param a Vector to subtract.
 * @return This vector after subtraction.
 */
CVector &CVector::operator-=(const CVector &a) {
    vx -= a.vx;
    vy -= a.vy;
    vz -= a.vz;
    return *this;
}


/**
 * Multiplies every component by a scalar.
 *
 * @param a Scalar multiplier.
 * @return This vector after multiplication.
 */
CVector &CVector::operator*=(const int &a) {
    vx *= a;
    vy *= a;
    vz *= a;
    return *this;
}


/**
 * Divides each fixed-point component by a shared scalar.
 *
 * @param a Divisor applied to all components.
 * @return This vector after division.
 */
CVector &CVector::operator/=(const int &a) {
    vx /= a;
    vy /= a;
    vz /= a;
    return *this;
}


/**
 * Shifts every component right by the same amount.
 *
 * @param a Number of bits to shift.
 * @return This vector after shifting.
 */
CVector &CVector::operator>>=(const int &a) {
    vx >>= a;
    vy >>= a;
    vz >>= a;
    return *this;
}


/**
 * Shifts every component left by the same amount.
 *
 * @param a Number of bits to shift.
 * @return This vector after shifting.
 */
CVector &CVector::operator<<=(const int &a) {
    vx <<= a;
    vy <<= a;
    vz <<= a;
    return *this;
}


/**
 * Applies friction: each component loses itself shifted right by that axis's
 * friction shift.
 *
 * @param f Per-axis friction shifts.
 * @return This vector after friction is applied.
 */
CVector &CVector::operator%=(const CFriction &f) {
    vx -= vx >> f.vx;
    vy -= vy >> f.vy;
    vz -= vz >> f.vz;
    return *this;
}


/** Returns whether every component equals the corresponding component of v. */
bool CVector::operator==(const CVector &v) {
    return (vx == v.vx && vy == v.vy && vz == v.vz);
}


/** Returns whether any component differs from the corresponding component of v. */
bool CVector::operator!=(const CVector &v) {
    return (vx != v.vx || vy != v.vy || vz != v.vz);
}


/** Returns the component-wise sum of two vectors. */
CVector operator+(const CVector &a, const CVector &b) {
    CVector ans;
    ans.vx = a.vx + b.vx;
    ans.vy = a.vy + b.vy;
    ans.vz = a.vz + b.vz;
    return ans;
}


/** Returns the component-wise difference of two vectors. */
CVector operator-(const CVector &a, const CVector &b) {
    CVector ans;
    ans.vx = a.vx - b.vx;
    ans.vy = a.vy - b.vy;
    ans.vz = a.vz - b.vz;
    return ans;
}


/** Returns a vector with every component multiplied by scalar. */
CVector operator*(const CVector &a, const int &scalar) {
    CVector ans;
    ans.vx = a.vx * scalar;
    ans.vy = a.vy * scalar;
    ans.vz = a.vz * scalar;
    return ans;
}


/** Returns a vector with every component multiplied by scalar. */
CVector operator*(const int &scalar, const CVector &a) {
    CVector ans;
    ans.vx = a.vx * scalar;
    ans.vy = a.vy * scalar;
    ans.vz = a.vz * scalar;
    return ans;
}


/** Returns a vector with every component divided by scalar. */
CVector operator/(const CVector &a, const int &scalar) {
    CVector ans;
    ans.vx = a.vx / scalar;
    ans.vy = a.vy / scalar;
    ans.vz = a.vz / scalar;
    return ans;
}


/** Returns a vector with every component shifted right by scalar bits. */
CVector operator>>(const CVector &a, const int &scalar) {
    CVector ans;
    ans.vx = a.vx >> scalar;
    ans.vy = a.vy >> scalar;
    ans.vz = a.vz >> scalar;
    return ans;
}


/** Returns a vector with every component shifted left by scalar bits. */
CVector operator<<(const CVector &a, const int &scalar) {
    CVector ans;
    ans.vx = a.vx << scalar;
    ans.vy = a.vy << scalar;
    ans.vz = a.vz << scalar;
    return ans;
}


/**
 * Negates every component.
 *
 * @return A vector with every component negated.
 */
CVector CVector::operator-() const {
    return CVector(-vx, -vy, -vz);
}


/**
 * Restricts each angle component to its low 12 bits.
 */
void CSVector::Mask() {
    unsigned short x = vx;
    unsigned short y = vy;
    unsigned short z = vz;
    vx = x & 0xFFF;
    vy = y & 0xFFF;
    vz = z & 0xFFF;
}


/**
 * Clears components in the inclusive range [-1, 1].
 */
void CSVector::KillSmall() {
    if ((Uint16)(vx + 1) < 3u) vx = 0;
    if ((Uint16)(vy + 1) < 3u) vy = 0;
    if ((Uint16)(vz + 1) < 3u) vz = 0;
}


/**
 * Adds another compact vector component by component.
 *
 * @param a Vector to add.
 * @return This vector after addition.
 */
CSVector &CSVector::operator+=(const CSVector &a) {
    vx += a.vx;
    vy += a.vy;
    vz += a.vz;
    return *this;
}


/**
 * Divides each compact-vector component by a shared scalar.
 *
 * @param a Divisor applied to all components.
 * @return This vector after division.
 */
CSVector &CSVector::operator/=(const int &a) {
    vx /= a;
    vy /= a;
    vz /= a;
    return *this;
}


/**
 * Applies friction: each component loses itself shifted right by that axis's
 * friction shift.
 *
 * @param f Per-axis friction shifts.
 * @return This vector after friction is applied.
 */
CSVector &CSVector::operator%=(const CFriction &f) {
    vx -= vx >> f.vx;
    vy -= vy >> f.vy;
    vz -= vz >> f.vz;
    return *this;
}


/** Returns the component-wise difference of two compact vectors. */
CSVector operator-(const CSVector &a, const CSVector &b) {
    CSVector ans;
    ans.vx = a.vx - b.vx;
    ans.vy = a.vy - b.vy;
    ans.vz = a.vz - b.vz;
    return ans;
}


/** Returns a compact vector with every component multiplied by scalar. */
CSVector operator*(const int &scalar, const CSVector &a) {
    CSVector ans;
    ans.vx = a.vx * scalar;
    ans.vy = a.vy * scalar;
    ans.vz = a.vz * scalar;
    return ans;
}


/** Returns a compact vector with every component shifted right by scalar bits. */
CSVector operator>>(const CSVector &a, const int &scalar) {
    CSVector ans;
    ans.vx = a.vx >> scalar;
    ans.vy = a.vy >> scalar;
    ans.vz = a.vz >> scalar;
    return ans;
}
