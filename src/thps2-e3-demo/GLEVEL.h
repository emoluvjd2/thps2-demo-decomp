#ifndef GLEVEL_INC_H
#define GLEVEL_INC_H

#include "TYPES.h"

/** Current gameplay-level index, defined by MAIN.cpp. */
extern Sint32 GLevel;

/** The levels, in the order of the level table. */
enum ELevel {
    LEVEL_HANGAR = 0,
    LEVEL_SCHOOL = 1,
    LEVEL_MARSEILLE = 2,
    LEVEL_NEW_YORK = 3,
    LEVEL_VENICE = 4,
    LEVEL_SKATESTREET = 5,
    LEVEL_PHILADELPHIA = 6,
    LEVEL_BULLRING = 7,
    CUSTOMLEVEL = 8
};

/** Levels of the first game that some code still treats in its own way. The demo has others at these numbers. */
enum {
    SanFranciscoLevel = 7, // Streets. Rolling on asphalt has a sound of its own.
    RoswellLevel = 8       // The last competition. Some terrain types sound different.
};

#endif // GLEVEL_INC_H
