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
    LEVEL_CHOPPER_DROP = 8,
    LEVEL_SKATE_HEAVEN = 9,
    CUSTOMLEVEL = 10
};

#endif // GLEVEL_INC_H
