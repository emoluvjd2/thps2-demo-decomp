// Career progress record for one skater.
#ifndef SCHARACTERPROGRESS_INC_H
#define SCHARACTERPROGRESS_INC_H

#include "TYPES.h"
#include "STATS.h"

/** Sizes of one skater's career record. */
enum {
    NUMLEVELS = 8,
    GapLevelCount = 8,
    NUMGAPWORDS = 3,
    NUMMONEYWORDS = 2,
    /** Competitions of a career, each with a medal to win. */
    NUMCOMPETITIONS = 3
};

/** Persistent goals, medals, cash and skills of one skater. */
struct SCharacterProgress
{
    Uint8 NumTapes;
    Uint8 NumBronze;
    Uint8 NumSilver;
    Uint8 NumGold;
    Sint32 CareerEarnings;
    Sint32 Cash;
    /** One bit for each goal of a level, then the medals. */
    Sint16 GoalMask[NUMLEVELS];
    /** Flags that the scripts of a level keep, one bit each; the medals are in GoalMask. */
    Uint8 Medals[NUMLEVELS];
    /** One bit for each board the skater has. */
    Uint32 PurchasedDecks;
    /** Nothing uses this space. */
    Uint8 unused[5];
    Uint8 Stats[NUMSTATS];
    /** Money earned in each level. */
    Sint32 LevelEarnings[NUMLEVELS];
    /** One bit for each cash icon collected in a level. */
    Sint32 MoneyMask[NUMLEVELS][NUMMONEYWORDS];
    /** One bit for each gap the skater has found in a level. */
    Uint32 GapMask[GapLevelCount][NUMGAPWORDS];
};

#endif // SCHARACTERPROGRESS_INC_H
