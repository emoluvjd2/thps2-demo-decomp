#ifndef CVECTOROPS_H
#define CVECTOROPS_H

#include "TYPES.h"

struct CVector;
struct CSVector;

/** Return the component-wise sum of two fixed-point vectors. */
CVector operator+(const CVector &a, const CVector &b);

/** Return the component-wise difference of two fixed-point vectors. */
CVector operator-(const CVector &a, const CVector &b);

/** Scale a fixed-point vector by an integer. */
CVector operator*(const CVector &a, const Sint32 &scalar);

/** Scale a fixed-point vector by an integer with the scalar first. */
CVector operator*(const Sint32 &scalar, const CVector &a);

/** Divide every fixed-point vector component by an integer. */
CVector operator/(const CVector &a, const Sint32 &scalar);

/** Shift every fixed-point vector component arithmetically right. */
CVector operator>>(const CVector &a, const Sint32 &scalar);

/** Shift every fixed-point vector component left. */
CVector operator<<(const CVector &a, const Sint32 &scalar);

/** Return the component-wise difference of two packed short vectors. */
CSVector operator-(const CSVector &a, const CSVector &b);

/** Scale a packed short vector by an integer. */
CSVector operator*(const Sint32 &scalar, const CSVector &a);

/** Shift every packed short-vector component arithmetically right. */
CSVector operator>>(const CSVector &a, const Sint32 &scalar);

#endif // CVECTOROPS_H
