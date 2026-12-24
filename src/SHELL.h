#ifndef SHELL_INC_H
#define SHELL_INC_H

#include "TYPES.h"

// Both objects are defined by SHELL.cpp.
/** Rolling state used by the shell's controller-input cheat detector. */
extern u32 CheatCheck;

/** Nonzero while gameplay is executing under the front-end shell. */
extern u8 InShell;

/** Process controller triggers used by the shell's cheat detector. */
s32 Shell_DoCheatProcessing(void);

/** Shell pause-screen hook; does nothing. */
void Shell_PauseScreen(void);

#endif // SHELL_INC_H
