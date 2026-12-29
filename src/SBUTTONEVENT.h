#ifndef SBUTTONEVENT_INC_H
#define SBUTTONEVENT_INC_H

#include "TYPES.h"

/**
 * Buttons as the event queue numbers them; a direction counts as one. The circle
 * grabs, the square kicks, the cross jumps and the triangle grinds.
 */
enum ETrickButton
{
    PAD_U = 1,
    PAD_D,
    PAD_L,
    PAD_R,
    PAD_UL,
    PAD_UR,
    PAD_DL,
    PAD_DR,
    PAD_GRAB,
    PAD_KICK,
    PAD_JUMP,
    PAD_GRIND,
    PAD_L2 = 14,
    PAD_R2 = 16
};

/** One recorded pad-button transition and the frame count it happened at. */
struct SButtonEvent {
    Uint8 Button;
    Uint8 Pressed;
    Uint32 Time;
};

#endif // SBUTTONEVENT_INC_H
