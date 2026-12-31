#ifndef FRONTFLOWSTATE_INC_H
#define FRONTFLOWSTATE_INC_H

#include "TYPES.h"

/* Front-end flow flags, defined by FRONT.cpp. */

/** Whether the front end should enter the credits sequence. */
extern bool GRollCredits;

/** Cleared when a level is started; nothing reads it. */
extern Sint32 StatsMode;

#endif // FRONTFLOWSTATE_INC_H
