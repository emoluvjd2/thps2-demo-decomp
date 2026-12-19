#ifndef TRIGSTATE_INC_H
#define TRIGSTATE_INC_H

/* Trigger-file image, node-offset table and node count, defined by TRIG.cpp. */

/** Number of nodes in the active trigger file. */
extern int NumNodes;

/** Indexed table of node-record pointers in the active trigger file. */
extern short **OffsetList;

/** Storage containing the active trigger-file image. */
extern unsigned short *TrigFile;

/** Compacted byte size of the active trigger-file image. */
extern int TrigFileSize;

#endif // TRIGSTATE_INC_H
