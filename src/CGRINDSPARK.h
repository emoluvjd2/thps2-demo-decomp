// Grind-spark line effect, defined in BIT2.cpp.
#ifndef CGRINDSPARK_INC_H
#define CGRINDSPARK_INC_H

#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "CGLINE.h"
#include "CBODY.h"

/**
 * How the sparks of a skater fly: their speed along the trajectory, or against it
 * where it is negative, the pull down, the number of frames that none outlasts, and
 * the widths in angle units of the cone in which they spread.
 */
enum {
    GrindSparkSpeed = -40,
    GrindSparkGravity = ONE,
    GrindSparkLife = 5,
    GrindSparkPitchCone = 450,
    GrindSparkYawCone = 900
};

/** Sparks that a grinding skater throws each frame. */
enum { GrindSparkCount = 9 };

/** A short-lived generated line attached to a moving body while grinding. */
struct CGrindSpark : CGLine {
    CVector mOldPos;
    CBody *mpParent;

    /** Initialize a spark relative to the parent body. */
    CGrindSpark(CBody *pParent, CVector &pos, Sint32 vel, Sint32 gravity, Sint32 life);
    /** Destroy the spark and detach its generated line. */
    virtual ~CGrindSpark();
    /** Advance the spark endpoints, velocity, and lifetime. */
    virtual void Move();
};

#endif // CGRINDSPARK_INC_H
