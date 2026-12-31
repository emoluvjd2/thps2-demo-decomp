// The handicap screen for two players, a code module of its own.
#ifndef HANDICAP_INC_H
#define HANDICAP_INC_H

#include "TYPES.h"

struct reloc_mod;

/** Tell the main program what this code module offers. */
void Handicap_InitModule(reloc_mod *pModule);

/** Run the handicap screen for the main program, which gets its result. */
void Handicap_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);

/** Show the handicap screen; MENU_BACK when a player went back, otherwise 0. */
Sint32 Handicap_Main(void);

#endif // HANDICAP_INC_H
