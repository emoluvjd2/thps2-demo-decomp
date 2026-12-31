// The trick screen, a code module of its own.
#ifndef TRICKEDITOR_INC_H
#define TRICKEDITOR_INC_H

#include "TYPES.h"

struct reloc_mod;

/** Tell the main program what this code module offers. */
void TrickEditor_InitModule(reloc_mod *pModule);

/** Run the trick screen for the main program, which gets its result. */
void TrickEditor_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);

/** Show the trick screen; MENU_BACK when the player went back, otherwise 0. */
Sint32 TrickEditor_Main(void);

#endif // TRICKEDITOR_INC_H
