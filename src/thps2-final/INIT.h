#ifndef INIT_INC_H
#define INIT_INC_H

#include "TYPES.h"
#include "PACK.h"

/** Active trigger filename selected for the current level. */
extern char *TrigFileName;

/** What Init_Cleanup clears: everything, or a level or an edited park that starts over. */
static const Sint32 HARD_CLEANUP = 0;
static const Sint32 SOFT_CLEANUP = 1;
static const Sint32 LEVEL_EDITOR_CLEANUP = 2;

/** Size of the small heap in bytes. Nothing is stored there: what is asked of it comes from the big heap. */
static const Sint32 SMALL_HEAP_SIZE = 16;

/** Clear the running level; the type says how much of it stays loaded. */
void Init_Cleanup(Sint32 type);

/** Clear everything and set up what every level needs; neither argument is read. */
void Init_Restart(EPackInitType Mode, Sint32 SmallHeapSize);

/** Set up the viewport, in-game menus, replay buffers and camera points before a level. */
void Init_ForGame(void);

/** Set up the hardware and every system that lasts for the whole run. */
void Init_AtStart(void);

/** Shut down the sound, the disc and the display before leaving the game. */
void Init_AtEnd(void);

#endif // INIT_INC_H
