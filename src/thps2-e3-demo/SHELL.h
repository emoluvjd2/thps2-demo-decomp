#ifndef SHELL_INC_H
#define SHELL_INC_H

#include "TYPES.h"

/** The buttons pressed so far, mixed into one number. */
extern Uint32 CheatCheck;

/** Mix the button just pressed into the code being entered, and carry the code out if it is complete. */
Sint32 Shell_DoCheatProcessing(void);

/** Called for the pause screen; does nothing. */
void Shell_PauseScreen(void);

#endif // SHELL_INC_H
