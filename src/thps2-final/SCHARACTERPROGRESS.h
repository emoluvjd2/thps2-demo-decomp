// Career progress record for one skater.
#ifndef SCHARACTERPROGRESS_INC_H
#define SCHARACTERPROGRESS_INC_H

#include "TYPES.h"
#include "STATS.h"

/** Sizes of one skater's career record. */
enum {
    NUMLEVELS = 10,
    NUMTRICKWORDS = 8,
    NUMASSIGNABLES = 43,
    NUMSPECIALS = 5,
    NUMMONEYWORDS = 2,
    /** Competitions of a career, each with a medal to win. */
    NUMCOMPETITIONS = 3,
    /** An empty trick slot. */
    NO_TRICK = 0xFF
};

/** Bits kept in SCharacterProgress::NumBronze, which counts no medals. */
enum {
    /** The skater's finished career has given its cheat. */
    CareerCheatGivenBit = 1,
    /** The McSqueeb movie was earned; only looked up for the first skater. */
    CareerMcSqueebMovieBit = 0x40
};

/** The tricks one skater has on each button combination. */
struct STrickConfig
{
    /** Trick on each ordinary combination. */
    Uint8 AssignedTricks[NUMASSIGNABLES];
    /** Special tricks the player has chosen. */
    Uint8 SpecialTricks[NUMSPECIALS];
    /** Combination of each of them. */
    Uint8 SpecialKeyCombo[NUMSPECIALS];
};

/** Persistent goals, medals, cash, skills and tricks of one skater. */
struct SCharacterProgress
{
    Uint8 NumTapes;
    /** Never the number of bronze medals: CareerCheatGivenBit and CareerMcSqueebMovieBit. */
    Uint8 NumBronze;
    Uint8 NumSilver;
    Uint8 NumGold;
    Sint32 CareerEarnings;
    Sint32 Cash;
    /** One bit for each goal of a level, then the medals and CareerLevelFinishedMask. */
    Sint16 GoalMask[NUMLEVELS];
    /** Flags that the scripts of a level keep, one bit each; the medals are in GoalMask. */
    Uint8 Medals[NUMLEVELS];
    /** One bit for each board the skater has. */
    Sint32 PurchasedDecks;
    Uint8 Stats[NUMSTATS];
    /** One bit for each cash icon collected in a level. */
    Sint32 MoneyMask[NUMLEVELS][NUMMONEYWORDS];
    /** One bit for each trick the skater has. */
    Sint32 PurchasedTricks[NUMTRICKWORDS];
    STrickConfig Tricks;
};

#endif // SCHARACTERPROGRESS_INC_H
