#ifndef SPOOLQUEUE_INC_H
#define SPOOLQUEUE_INC_H

#include "TYPES.h"

/** Maximum number of PSX files queued at once. */
const Sint32 SpoolQueueCapacity = 20;

/** One pending spool request in the packed global queue. */
typedef struct SQueue {
    char Name[13];
    Uint8 Occupied;
    Uint8 FileType;
    Uint8 Region;
    Uint8 KeepTextures;
} SQueue;

/** Twenty-entry packed queue of pending spool requests, defined by SPOOL.cpp. */
extern SQueue SpoolQ[SpoolQueueCapacity];

#endif // SPOOLQUEUE_INC_H
