#ifndef STRICKQUEUE_INC_H
#define STRICKQUEUE_INC_H

#include "TYPES.h"

/** One queued trick script with the frame and button event that requested it. */
struct STrickQueue
{
    Uint8 *pTrick;
    Uint32 Time;
    Sint32 Button;
    Uint32 EventTime;
};

#endif // STRICKQUEUE_INC_H
