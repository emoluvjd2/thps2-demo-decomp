#ifndef SBUTTONEVENT_INC_H
#define SBUTTONEVENT_INC_H

#include "TYPES.h"

/** One recorded pad-button transition and the frame count it happened at. */
struct SButtonEvent {
    Uint8 Button;
    Uint8 Pressed;
    Uint32 Time;
};

#endif // SBUTTONEVENT_INC_H
