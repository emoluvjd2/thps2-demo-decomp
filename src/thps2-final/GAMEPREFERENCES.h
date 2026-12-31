#ifndef GAMEPREFERENCES_INC_H
#define GAMEPREFERENCES_INC_H

#include "SOPTIONS.h"
#include "STATS.h"

/** Setting of the trucks that every skater starts with: medium, between tight and loose. */
enum { DefaultTrucks = 1 };

/** Settings in use, copied to and from the career save. */
struct GamePreferences
{
    /** Skater each player last chose. */
    Uint8 Skater[2];
    /** Board of each skater: its number, and the skater whose boards it is from. */
    Uint8 SkaterDeck[SkaterStatsCount];
    Uint8 SkaterDeckOwner[SkaterStatsCount];
    /** Setting of the trucks of each skater, from 0 for tight to 2 for loose. */
    Uint8 SkaterTrucks[SkaterStatsCount];
    /** The same three choices for the skater each player is using. */
    Uint8 Deck[2];
    Uint8 DeckOwner[2];
    Uint8 Trucks[2];
    SOptions Options;
};

/** Settings in use, defined by CAREER.cpp. */
extern GamePreferences GPreferences;

#endif // GAMEPREFERENCES_INC_H
