#ifndef DPQGLOBALS_INC_H
#define DPQGLOBALS_INC_H

#include "TYPES.h"

/* Active depth-cue parameters, defined by M3D.cpp. */

/** Previous maximum depth-cue distance retained during camera interpolation. */
extern Sint32 LastDpqMax;

/** Previous minimum depth-cue distance retained during camera interpolation. */
extern Sint32 LastDpqMin;

/** Maximum depth-cue distance used by the renderer. */
extern Sint32 DpqMax;

/** Minimum depth-cue distance used by the renderer. */
extern Sint32 DpqMin;

/** Scale shift applied to the active depth-cue range. */
extern Sint32 DpqShift;

#endif // DPQGLOBALS_INC_H
