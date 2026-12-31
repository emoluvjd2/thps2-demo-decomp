#ifndef GAMEPREFERENCES_INC_H
#define GAMEPREFERENCES_INC_H

#include "SOPTIONS.h"
#include "STATS.h"

/** Settings of the trucks, in the order of their names in the skateshop. */
enum ETrucks { TRUCKS_LOOSE = 0, TRUCKS_MEDIUM = 1, TRUCKS_TIGHT = 2 };

/** Setting of the trucks that every skater starts with. */
enum { DefaultTrucks = TRUCKS_MEDIUM };

/** Settings in use, copied to and from the career save. */
struct GamePreferences
{
    SOptions Options;
};

/** Settings in use, defined by CAREER.cpp. */
extern GamePreferences GPreferences;

#endif // GAMEPREFERENCES_INC_H
