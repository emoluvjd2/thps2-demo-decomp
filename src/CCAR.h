#include "TYPES.h"
#include "CBADDY.h"

#ifndef CCAR_INC_H
#define CCAR_INC_H

/** Traffic car: a baddy that drives along a road route. */
struct CCar : CBaddy {
    /** Initialize a traffic car from one trigger record. */
    CCar(s16 *pInfo, s32 nodeIndex, s32 type);
    virtual ~CCar();
    /** Advance the car along its road route. */
    virtual void AI();
    /** Accept one scripted car command. */
    virtual s32 ExecuteCommand(u16 command);

    s32 mCurrentRoadSegment;
    s32 mHonkLock;
};

#endif // CCAR_INC_H
