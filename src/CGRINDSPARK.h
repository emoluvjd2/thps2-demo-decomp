// Grind-spark line effect, defined in BIT2.cpp.
#ifndef CGRINDSPARK_INC_H
#define CGRINDSPARK_INC_H

#include "TYPES.h"
#include "CGLINE.h"
#include "CBODY.h"

/** A short-lived generated line attached to a moving body while grinding. */
struct CGrindSpark : CGLine {
    CVector mOldPos;
    CBody *mpParent;

    /** Initialize a spark relative to the parent body. */
    CGrindSpark(CBody *pParent, CVector &pos, s32 vel, s32 gravity, s32 life);
    /** Destroy the spark and detach its generated line. */
    virtual ~CGrindSpark();
    /** Advance the spark endpoints, velocity, and lifetime. */
    virtual void Move();
};

#endif // CGRINDSPARK_INC_H
