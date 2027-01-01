#ifndef DEMOTIMER_INC_H
#define DEMOTIMER_INC_H

#include "TYPES.h"

/**
 * Zero while the attract demo plays a replay from the disc. Leaving the main
 * menu for an ordinary game sets it to 1000. Nothing counts it down.
 */
extern Sint32 DemoTimer;

#endif // DEMOTIMER_INC_H
