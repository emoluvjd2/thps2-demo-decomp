// Career progress, high scores and saved option preferences.
#ifndef CAREER_INC_H
#define CAREER_INC_H

#include "TYPES.h"
#include "SCHARACTERPROGRESS.h"
#include "SOPTIONS.h"
#include "GAMEPREFERENCES.h"
#include "STATS.h"
#include "MAIN.h"

// Career load-state, level and sound-level declarations
#include "CAREERLOADSTATE.h"
#include "GLEVEL.h"
#include "SOUNDLEVELS.h"

/**
 * Goals of a level without a competition; each is the number of its goal bit,
 * and the level gives one tape for it.
 */
enum
{
    GOAL_SCORE = 0,
    /** Hit five of the level's targets. */
    GOAL_TARGETS = 1,
    /** Collect S-K-A-T-E. */
    GOAL_LETTERS = 2,
    /** Find the hidden tape. */
    GOAL_TAPE = 3,
    GOAL_PRO_SCORE = 4
};

/** Medals of a competition; each is the number of its goal bit. */
enum EMedalType
{
    MEDAL_GOLD = 5,
    MEDAL_SILVER = 6,
    MEDAL_BRONZE = 7,
    MEDAL_NONE = 8,
};

/** One entry in a level's high-score table. */
struct SHighScore {
    char Name[4];
    char Skater;
    Sint32 Score;
};

/** High-score tables in a save, more than there are levels. */
enum { HighScoreLevelCount = 16 };

/** Entries of each high-score table. */
enum { NUMHIGHSCORES = 8 };

/** Complete persistent career save: progress, high scores, and options. */
struct SCareer {
    Sint32 Version;
    Sint32 MaxTapes;
    SCharacterProgress CharacterProgress[SkaterStatsCount];
    SHighScore HighScore[HighScoreLevelCount][NUMHIGHSCORES];
    char LastSkater[MaxSkatersInLevel];
    char LastDeck[MaxSkatersInLevel];
    char LastWheel[MaxSkatersInLevel];
    char LastTrucks[MaxSkatersInLevel];
    char LastLevel;
    Uint16 TimeStamp;
    SOptions Options;
};

/** Initialize career storage, scores, and saved preferences. */
void Career_Init(void);

/** Restore default option values. */
void Options_Init(void);

/** Test whether the current skater has reached a goal of this level. */
Sint32 Career_Got(Sint32 Goal);

/** Award a goal tape in the requested level. */
void Career_GiveTape(Sint32 Level, Sint32 Goal);

/** Award a competition medal in the requested level. */
void Career_GiveMedal(Sint32 Level, EMedalType medal);

/** Count ordinary goal tapes earned in the current level. */
Sint32 Career_LevelTapes(Sint32 Level);

#endif // CAREER_INC_H
