// The roster of the player's own skaters, a code module of its own.
#ifndef CRESEL_INC_H
#define CRESEL_INC_H

#include "TYPES.h"

struct reloc_mod;

/** Tell the main program what this code module offers. */
void CustomSkaterSelect_InitModule(reloc_mod *pModule);

/** Run the roster for the main program, which gets its result. */
void CustomSkaterSelect_DoSelect(const Uint32 *p_in, Uint32 *p_out);

/** Let the player choose one of the built skaters; MENU_BACK when the player went back, otherwise 0. */
Sint32 CustomSkaterSelect_Main(void);

#endif // CRESEL_INC_H
