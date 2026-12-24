#ifndef STRICKQUEUE_INC_H
#define STRICKQUEUE_INC_H

#include "TYPES.h"

/** One queued trick script with the frame and button event that requested it. */
struct STrickQueue {
    s16 *pTrick;
    u32 Time;
    s32 Button;
    u32 EventTime;
};

#endif // STRICKQUEUE_INC_H
