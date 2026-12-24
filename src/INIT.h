#ifndef INIT_INC_H
#define INIT_INC_H

#include "TYPES.h"
#include "PACK.h"

/** Active trigger filename selected for the current level. */
extern char *TrigFileName;

/** Cleanup modes for a full restart and for the two tweak-jump retry paths. */
static const s32 CleanupFull = 0;
static const s32 CleanupRetry = 1;
static const s32 CleanupGeneratedRetry = 2;

/** Release level-owned resources for the requested cleanup mode. */
void Init_Cleanup(s32 type);

/** Tear down the current game, reset memory and video, and initialize the requested pack mode. */
void Init_Restart(EPackInitType Mode, s32 SmallHeapSize);

/** Initialize the display, frontend, video, and camera for gameplay. */
void Init_ForGame(void);

/** Initialize platform callbacks and global startup systems. */
void Init_AtStart(void);

#endif // INIT_INC_H
