// Career progress, high scores and saved option preferences.
#ifndef CAREER_INC_H
#define CAREER_INC_H

#include "SCHARACTERPROGRESS.h"
#include "SOPTIONS.h"
#include "GAMEPREFERENCES.h"

// Career load-state, level and sound-level declarations
#include "CAREERLOADSTATE.h"
#include "GLEVEL.h"
#include "SOUNDLEVELS.h"

/** Medal values stored in each skater's career progress. */
enum EMedalType
{
    MEDAL_GOLD = 5,
    MEDAL_SILVER = 6,
    MEDAL_BRONZE = 7,
    MEDAL_NONE = 8,
};

/** One named entry in a level's high-score table. */
struct SHighScore {
    char Name[4];
    char Skater;
    int Score;
};

/** Complete persistent career save: progress, high scores, and options. */
struct SCareer {
    int Version;
    int MaxTapes;
    struct SCharacterProgress CharacterProgress[14];
    struct SHighScore HighScore[16][8];
    char LastSkater[2];
    char LastDeck[2];
    char LastWheel[2];
    char LastTrucks[2];
    char LastLevel;
    unsigned short TimeStamp;
    struct SOptions Options;
};

/** Initialize career storage, scores, and saved preferences. */
void Career_Init(void);

/** Restore default option values. */
void Options_Init(void);

/** Test whether the current skater has the given goal. */
int Career_Got(int Goal);

/** Award a goal tape in the requested level. */
void Career_GiveTape(int Level, int Goal);

/** Award a competition medal in the requested level. */
void Career_GiveMedal(int Level, EMedalType medal);

/** Count ordinary goal tapes earned in the current level. */
int Career_LevelTapes(int Level);

#endif // CAREER_INC_H
