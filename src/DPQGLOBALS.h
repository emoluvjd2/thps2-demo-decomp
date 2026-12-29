#ifndef DPQGLOBALS_INC_H
#define DPQGLOBALS_INC_H

#include "TYPES.h"

/** Where the fog of the level ends, from the last M3dInit_SetFoggingParams call. */
extern Sint32 LastDpqMax;

/** Where the fog of the level begins; camera points move the fog out from here. */
extern Sint32 LastDpqMin;

/** Distance at which the fog is complete now. */
extern Sint32 DpqMax;

/** Distance at which the fog begins now. */
extern Sint32 DpqMin;

/** How far a distance into the fog is shifted left to make its whole range 4096. */
extern Sint32 DpqShift;

#endif // DPQGLOBALS_INC_H
