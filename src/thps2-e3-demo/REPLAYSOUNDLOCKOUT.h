// Shared replay-audio lockout, defined by VIDEO.cpp.
#ifndef REPLAYSOUNDLOCKOUT_INC_H
#define REPLAYSOUNDLOCKOUT_INC_H

#include "TYPES.h"

/** Set while a replay is fast-forwarded, so that it makes no sound. */
extern Sint32 ReplaySoundLockout;

#endif // REPLAYSOUNDLOCKOUT_INC_H
