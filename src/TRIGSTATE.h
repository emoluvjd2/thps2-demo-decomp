#ifndef TRIGSTATE_INC_H
#define TRIGSTATE_INC_H

#include "TYPES.h"

/* Trigger-file image, node-offset table and node count, defined by TRIG.cpp. */

/** Number of nodes in the active trigger file. */
extern s32 NumNodes;

/** Indexed table of node-record pointers in the active trigger file. */
extern s16 **OffsetList;

/** Storage containing the active trigger-file image. */
extern u16 *TrigFile;

/** Compacted byte size of the active trigger-file image. */
extern s32 TrigFileSize;

#endif // TRIGSTATE_INC_H
