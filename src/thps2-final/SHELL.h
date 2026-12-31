#ifndef SHELL_INC_H
#define SHELL_INC_H

#include "TYPES.h"

/** The buttons pressed so far, mixed into two numbers. */
extern Uint32 CheatCheck;
extern Uint32 CheatCheck1;

/** Mix the button just pressed into the code being entered, and carry the code out if it is complete. */
Sint32 Shell_DoCheatProcessing(Sint32 inGame);

#endif // SHELL_INC_H
