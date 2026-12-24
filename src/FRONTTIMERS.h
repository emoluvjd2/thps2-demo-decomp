#ifndef FRONTTIMERS_INC_H
#define FRONTTIMERS_INC_H

#include "TYPES.h"

/* Front-end timers, defined by FRONT.cpp. */

/** Title-screen timeout, set to 20 whenever the game restarts. */
extern Sint32 TitleTimeout;

/** Horizontal menu-input repeat timer shared with RFRONT. */
extern Sint32 LeftRightAutoRepeatTimer;

#endif // FRONTTIMERS_INC_H
