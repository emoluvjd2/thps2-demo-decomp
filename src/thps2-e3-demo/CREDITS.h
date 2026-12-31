// The credits, a code module of its own.
#ifndef CREDITS_INC_H
#define CREDITS_INC_H

#include "TYPES.h"

struct reloc_mod;

/** Tell the main program what this code module offers. */
void Credits_InitModule(reloc_mod *pModule);

/** Show that the module works. */
void Credits_DoCredits(const Uint32 *p_in, Uint32 *p_out);

#endif // CREDITS_INC_H
