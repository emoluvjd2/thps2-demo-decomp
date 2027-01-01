#ifndef FRONTEND2_H
#define FRONTEND2_H

#include "TYPES.h"

/** Runs the menus and the levels started from them. */
void FrontEnd2_Main(void);

/** Tells whether a level is to start with a replay from a memory card. */
Sint32 IsReplayMode(void);

/** Tells whether the menus are to be left: Select and Start were held, or the game exits. */
Sint32 SoftReboot(void);

/** Forgets that the game is to start over. It is declared with a result but gives none, and nobody asks for it. */
Sint32 ClearSoftReboot(void);

/** Starts the game over as if the players had asked for it. */
void ForceSoftReboot(void);

/** Starts the menu music from its beginning, at its current volume. */
void FrontEnd2_BeginMusicLoop(void);

/** Move the shell music's volume a step toward the volume wanted. */
void FrontEnd2_UpdateMusicLoop(void);

#endif // FRONTEND2_H
