// The main menu, a code module of its own.
#ifndef MAINMENU_INC_H
#define MAINMENU_INC_H

#include "TYPES.h"

struct reloc_mod;

/** Tell the main program what this code module offers. */
void MainMenu_InitModule(reloc_mod *pModule);

/** Run the main menu for the main program, which gets the chosen command. */
void MainMenu_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);

#endif // MAINMENU_INC_H
