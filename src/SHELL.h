#ifndef SHELL_INC_H
#define SHELL_INC_H

// Both objects are defined by SHELL.cpp.
/** Rolling state used by the shell's controller-input cheat detector. */
extern unsigned int CheatCheck; // 0x800DBA30

/** Nonzero while gameplay is executing under the front-end shell. */
extern unsigned char InShell; // 0x800DBA34

/** Process controller triggers used by the shell's cheat detector. */
int Shell_DoCheatProcessing(void);

/** Shell pause-screen hook; does nothing. */
void Shell_PauseScreen(void);

#endif // SHELL_INC_H
