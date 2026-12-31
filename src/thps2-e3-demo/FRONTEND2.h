#ifndef FRONTEND2_H
#define FRONTEND2_H

#include "TYPES.h"

/** Runs the menus and the levels started from them. */
void FrontEnd2_Main(void);

/** Forgets that the game is to start over. */
void ClearSoftReboot(void);

/** Move the shell music's volume a step toward the volume wanted. */
void FrontEnd2_UpdateMusicLoop(void);

#endif // FRONTEND2_H
