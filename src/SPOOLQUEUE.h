#ifndef SPOOLQUEUE_INC_H
#define SPOOLQUEUE_INC_H

#include "TYPES.h"

/** Maximum number of PSX files queued at once. */
const Sint32 QUEUESIZE = 20;

/** One pending spool request in the packed global queue. */
struct SQueue {
    char Name[13];
    Uint8 Occupied;
    Uint8 FileType;
    Uint8 Region;
    Uint8 KeepTextures;
};

/** Queue of pending spool requests, defined by SPOOL.cpp. */
extern SQueue SpoolQ[QUEUESIZE];

#endif // SPOOLQUEUE_INC_H
