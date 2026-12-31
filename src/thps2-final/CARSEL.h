// The career screen, a code module of its own.
#ifndef CARSEL_INC_H
#define CARSEL_INC_H

#include "TYPES.h"

struct reloc_mod;

/** Tell the main program what this code module offers. */
void CareerSelect_InitModule(reloc_mod *pModule);

/** Run the career screen for the main program, which gets its result. */
void CareerSelect_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);

/** Show the career screen; -1 when the player went back, otherwise 0. */
Sint32 CareerSelect_Main(void);

#endif // CARSEL_INC_H
