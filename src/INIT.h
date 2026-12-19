#ifndef INIT_INC_H
#define INIT_INC_H

#include "PACK.h"

/** Active trigger filename selected for the current level. */
extern char *TrigFileName; // 0x800DAA9C

/** Release level-owned resources for the requested cleanup mode. */
void Init_Cleanup(int type);

/** Tear down the current game, reset memory and video, and initialize the requested pack mode. */
void Init_Restart(EPackInitType Mode, int SmallHeapSize);

/** Initialize the display, frontend, video, and camera for gameplay. */
void Init_ForGame(void);

/** Initialize platform callbacks and global startup systems. */
void Init_AtStart(void);

#endif // INIT_INC_H
