#ifndef GLEVEL_INC_H
#define GLEVEL_INC_H

#include "TYPES.h"

/** Current gameplay-level index, defined by HIRES.cpp. */
extern Sint32 GLevel;

/** Place of the generated park in the level table. */
enum { CUSTOMLEVEL = 8 };

/**
 * Levels of the first game that some code still treats in its own way. The demo has other levels at
 * these numbers: 0 is Marseille here and 7 The Bullring.
 */
enum {
    WarehouseLevel = 0,    // What is under water gets another color than in the rest, and cones sound like boxes.
    SchoolLevel = 1,       // Breaking glass has another sound here and in Downtown.
    SkateParkLevel = 3,    // The first competition.
    DowntownLevel = 4,     // Next after the first competition.
    BurnsideLevel = 6,     // The second competition.
    SanFranciscoLevel = 7, // Streets. Rolling on asphalt has a sound of its own.
    RoswellLevel = 8       // The last competition. Some terrain types sound different.
};

#endif // GLEVEL_INC_H
