#ifndef SHELL_INC_H
#define SHELL_INC_H

#include "TYPES.h"

/** The buttons pressed so far, mixed into one number. */
extern Uint32 CheatCheck;

/** Whether the menus are running.  It is only ever cleared. */
extern Uint8 InShell;

/** Mix the button just pressed into the number of the code being entered. */
Sint32 Shell_DoCheatProcessing(void);

/** Called for the pause screen; does nothing. */
void Shell_PauseScreen(void);

#endif // SHELL_INC_H
