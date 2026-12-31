#ifndef GLEVEL_INC_H
#define GLEVEL_INC_H

#include "TYPES.h"

/** Current gameplay-level index, defined by HIRES.cpp. */
extern Sint32 GLevel;

/** Place of the generated park in the level table. */
enum { CUSTOMLEVEL = 8 };

/**
 * Level of the last competition of the first game, Roswell. The demo has no
 * such level, but some code still treats it in its own way.
 */
enum { RoswellLevel = 8 };

#endif // GLEVEL_INC_H
