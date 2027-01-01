#ifndef TRIGSTATE_INC_H
#define TRIGSTATE_INC_H

#include "TYPES.h"

/** Number of nodes in the active trigger file. */
extern Sint32 NumNodes;

/** Indexed table of node-record pointers in the active trigger file. */
extern Sint16 **OffsetList;

/** Storage containing the active trigger-file image. */
extern Uint16 *TrigFile;

/** Compacted byte size of the active trigger-file image. */
extern Sint32 TrigFileSize;

/** Name of the active trigger file. */
extern char *TrigName;

#endif // TRIGSTATE_INC_H
