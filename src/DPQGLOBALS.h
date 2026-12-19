#ifndef DPQGLOBALS_INC_H
#define DPQGLOBALS_INC_H

/* Active depth-cue parameters, defined by M3D.cpp. */

/** Previous maximum depth-cue distance retained during camera interpolation. */
extern int LastDpqMax;

/** Previous minimum depth-cue distance retained during camera interpolation. */
extern int LastDpqMin;

/** Maximum depth-cue distance used by the renderer. */
extern int DpqMax;

/** Minimum depth-cue distance used by the renderer. */
extern int DpqMin;

/** Scale shift applied to the active depth-cue range. */
extern int DpqShift;

#endif // DPQGLOBALS_INC_H
