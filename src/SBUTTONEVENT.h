#ifndef SBUTTONEVENT_INC_H
#define SBUTTONEVENT_INC_H

#include "TYPES.h"

/** One recorded pad-button transition and the frame count it happened at. */
struct SButtonEvent {
    u8 Button;
    u8 Pressed;
    u32 Time;
};

#endif // SBUTTONEVENT_INC_H
