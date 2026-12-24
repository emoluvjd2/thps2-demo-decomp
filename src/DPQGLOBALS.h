#ifndef DPQGLOBALS_INC_H
#define DPQGLOBALS_INC_H

#include "TYPES.h"

/* Active depth-cue parameters, defined by M3D.cpp. */

/** Previous maximum depth-cue distance retained during camera interpolation. */
extern s32 LastDpqMax;

/** Previous minimum depth-cue distance retained during camera interpolation. */
extern s32 LastDpqMin;

/** Maximum depth-cue distance used by the renderer. */
extern s32 DpqMax;

/** Minimum depth-cue distance used by the renderer. */
extern s32 DpqMin;

/** Scale shift applied to the active depth-cue range. */
extern s32 DpqShift;

#endif // DPQGLOBALS_INC_H
