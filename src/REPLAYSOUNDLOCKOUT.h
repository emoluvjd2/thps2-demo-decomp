// Shared replay-audio lockout, defined by VIDEO.cpp.
#ifndef REPLAYSOUNDLOCKOUT_INC_H
#define REPLAYSOUNDLOCKOUT_INC_H

#include "TYPES.h"

/** Prevent replay sounds from being emitted recursively during playback. */
extern Sint32 ReplaySoundLockout;

#endif // REPLAYSOUNDLOCKOUT_INC_H
