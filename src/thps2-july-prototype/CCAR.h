#include "TYPES.h"
#include "CBADDY.h"

#ifndef CCAR_INC_H
#define CCAR_INC_H

/** Traffic car: a baddy that drives along a road route. */
struct CCar : CBaddy
{
    /** Initialize a traffic car from one trigger record. */
    CCar(Sint16 *pInfo, Sint32 NodeIndex, Sint32 Type);
    /** Take the car off the list of baddies. */
    virtual ~CCar();
    /** Advance the car along its road route. */
    virtual void AI();
    /** Accept a scripted command. Cars have none and ignore it. */
    virtual Sint32 ExecuteCommand(Uint16 command);

    Sint32 mCurrentRoadSegment;
    Sint32 mHonkLock;
};

#endif // CCAR_INC_H
