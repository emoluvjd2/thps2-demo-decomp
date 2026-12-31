// The screen that saves a built skater, a code module of its own.
#ifndef CRESAVE_INC_H
#define CRESAVE_INC_H

#include "TYPES.h"

struct reloc_mod;

/** Tell the main program what this code module offers. */
void SaveSkater_InitModule(reloc_mod *pModule);

/** Run the screen for the main program, which gets its result. */
void SaveSkater_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);

/** Show the screen; return MENU_BACK when the player went back, otherwise 0. */
Sint32 SaveSkater_Main(void);

#endif // CRESAVE_INC_H
