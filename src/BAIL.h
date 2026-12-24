#ifndef BAIL_INC_H
#define BAIL_INC_H

#include "TYPES.h"

/** Whether a bail limits the skater's velocity. */
enum ELimitBailVel {
    DO_LIMIT = 0,
    DONT_LIMIT = 1
};

/**
 * Indices selected directly by the skater and car code in the March demo.
 * The names describe their uses. Slots 4 and 5 contain only the end command.
 */
static const Sint32 DefaultBailScript = 0;
static const Sint32 SlowBailScript = 1;
static const Sint32 HeadBailScript = 2;
static const Sint32 LeanBailScript = 3;
static const Sint32 ManualBailScript = 6;

#endif // BAIL_INC_H
