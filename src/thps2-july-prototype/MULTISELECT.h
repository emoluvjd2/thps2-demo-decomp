// The screen for the kind of two-player game, a code module of its own.
#ifndef MULTISELECT_INC_H
#define MULTISELECT_INC_H

#include "TYPES.h"

struct reloc_mod;

/** Tell the main program what this code module offers. */
void MultiSelect_InitModule(reloc_mod *pModule);

/** Run the screen for the main program, which gets its result. */
void MultiSelect_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);

/** Choose the kind of multiplayer game for gTheState; MENU_BACK when the players went back, otherwise 0. */
Sint32 MultiSelect_Main(void);

#endif // MULTISELECT_INC_H
