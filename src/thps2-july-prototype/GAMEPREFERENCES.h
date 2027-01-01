#ifndef GAMEPREFERENCES_INC_H
#define GAMEPREFERENCES_INC_H

#include "SOPTIONS.h"
#include "STATS.h"

/** Settings of the trucks. The looser they are, the sharper he turns on the ground. */
enum ETrucks { TRUCKS_TIGHT = 0, TRUCKS_MEDIUM = 1, TRUCKS_LOOSE = 2 };

/** Setting of the trucks that every skater starts with. */
enum { DefaultTrucks = TRUCKS_MEDIUM };

/** Settings in use, copied to and from the career save. */
struct GamePreferences
{
    /** Skater each player last chose. */
    Uint8 Skater[2];
    /** Board of each player: its number, and the skater whose boards it is from. */
    Uint8 Deck[2];
    Uint8 DeckOwner[2];
    SOptions Options;
};

/** Settings in use, defined by CAREER.cpp. */
extern GamePreferences GPreferences;

#endif // GAMEPREFERENCES_INC_H
