// Career progress, high scores and saved option preferences.
#ifndef CAREER_INC_H
#define CAREER_INC_H

#include "TYPES.h"
#include "SCHARACTERPROGRESS.h"
#include "SCUSTOMSKATER.h"
#include "SOPTIONS.h"
#include "GAMEPREFERENCES.h"

// Career load-state, level and sound-level declarations
#include "CAREERLOADSTATE.h"
#include "GLEVEL.h"
#include "SOUNDLEVELS.h"

struct SGapTrick;

/** Medals of a competition; each is the number of its goal bit. */
enum EMedalType {
    MEDAL_GOLD = 5,
    MEDAL_SILVER = 6,
    MEDAL_BRONZE = 7,
    MEDAL_NONE = 8,
};

/** Competition medals are stored in three bits of each goal mask. */
enum {
    GOLD_MEDAL_MASK = 1 << MEDAL_GOLD,
    SILVER_MEDAL_MASK = 1 << MEDAL_SILVER,
    BRONZE_MEDAL_MASK = 1 << MEDAL_BRONZE,
    ANY_MEDAL_MASK = GOLD_MEDAL_MASK | SILVER_MEDAL_MASK | BRONZE_MEDAL_MASK
};

/** Kinds of level goal. */
enum EGoalType {
    GOAL_SCORE = 0,
    /** Collect S-K-A-T-E. */
    GOAL_LETTERS = 2,
    GOAL_GAPS = 4,
    /** Collect the level's items. */
    GOAL_ITEMS = 5,
    /** Hit, grind or ride a number of the level's targets. */
    GOAL_TARGETS = 6,
    GOAL_TRICK_GAPS = 7,
    GOAL_TAPE = 8,
    GOAL_ALL_GOALS = 9,
};

/** Result of Career_GoalIndex when the level has no such goal. */
enum { NoGoalIndex = -1 };

/** One entry in a level's high-score table. */
struct SHighScore
{
    char Name[4];
    char Skater;
    Sint32 Score;
};

/** Sizes of the tables in a save. */
enum { HighScoreLevelCount = 9, NUMHIGHSCORES = 8, CustomSkaterCount = 2 };

/** Complete persistent career save: progress, high scores, and options. */
struct SCareer
{
    Sint32 Version;
    /** Nothing uses this. */
    Sint32 MaxTapes;
    SCharacterProgress CharacterProgress[SkaterStatsCount];
    SHighScore HighScore[HighScoreLevelCount][NUMHIGHSCORES];
    char LastSkater[2];
    char LastDeck[2];
    char LastWheel[2];
    char LastTrucks[2];
    char LastLevel;
    Uint16 TimeStamp;
    SOptions Options;
    SCustomSkater CustomSkater[CustomSkaterCount];
    /** Skaters whose sets of boards LastDeck counts in. */
    Uint8 LastDeckSet[2];
};

/** Career earnings of the skater when the run began. */
extern Sint32 Career_StartEarnings;

/** Highest level that was open when the run began. */
extern Sint32 Career_StartHighestOpenLevel;

/** Gaps in the level, and how many of them count toward each kind of goal. */
extern Sint32 Career_Gaps;
extern Sint32 Career_GoalGaps;
extern Sint32 Career_TrickGaps;

/** Cash icons and goal items in the level. */
extern Sint32 Career_MoneyPickups;
extern Sint32 Career_LevelPickups;

/** Goal items collected during this run. */
extern Sint32 Career_LevelPickupsGot;

/** Gaps of the two kinds of goal found during this run, one bit for each. */
extern Sint32 Career_GapGoalGotMask;
extern Sint32 Career_GapTrickGotMask;

/** Goals reached during this run, one bit for each. */
extern Sint32 Career_LevelGoalsGot;

/** Initialize career storage, scores, and saved preferences. */
void Career_Init(void);

/** Copy the current settings into the career save. */
void Options_SetPreferences(void);

/** Connect the controller buttons to the functions the player gave them. */
void Options_RemapControllers(void);

/** Restore default option values. */
void Options_Init(void);

/** Test whether the current skater has reached a goal of this level. */
Sint32 Career_Got(Sint32 Goal);

/** Test whether a goal was reached during this run. */
Sint32 Career_JustGot(Sint32 Goal);

/** Count the goals the current skater has reached in a level. */
Sint32 Career_CountGoals(Sint32 Level);

/** Count the goals the current skater has reached in this level. */
Sint32 Career_LevelTapes(void);

/** Count the cash icons the current skater has collected in this level. */
Sint32 Career_LevelIcons(void);

/** Give the score goals that the skater's total has reached. */
void Career_CheckScore(void);

/** Give a goal of this level, with its cash. */
void Career_GiveGoal(Sint32 Goal);

/** Find this level's goal of one kind. */
Sint32 Career_GoalIndex(Sint32 Type);

/** Give this level's goal of one kind. */
void Career_GiveGoalType(Sint32 Type);

/** Give the all-goals goal once every cash icon is collected and the rest of the goals are reached. */
void Career_CheckClear(void);

/** Test whether the current skater has this level's goal of one kind. */
Sint32 Career_GotGoalType(Sint32 Type);

/** Award a competition medal in the requested level. */
void Career_GiveMedal(Sint32 Level, EMedalType medal);

/** Test whether a gap belongs to this level. */
bool Career_GapActive(SGapTrick *pGap);

/** Remember that a gap was found, and keep one that counts toward a goal. */
void Career_AwardGap(SGapTrick *pGap);

/** Count a landed trick gap toward its goal. */
void Career_AwardTrickGap(SGapTrick *pGap);

/** Test whether the cash icon of a trigger node was already collected. */
Sint32 Career_GotMoney(Sint32 Node);

/** Collect the cash icon of a trigger node. */
void Career_GiveMoney(Sint32 Node, Sint32 Value);

/** Collect one of the level's items. */
void Career_GetLevelPickup(void);

/** Count what the level holds and note the career's state as the run begins. */
void Career_CountThings(void);

/** Raise one skill of the current skater with cash. */
Sint32 Career_BuyPoint(Sint32 whichStat, Sint32 cost);

/** Lower one skill of the current skater and give back what it cost. */
Sint32 Career_SellPoint(Sint32 whichStat);

/** Price of the next skill point. */
Sint32 Career_GetPointCost(void);

/** Count the competitions in which the current skater won a medal. */
Sint32 Career_CountMedals(void);

/** Test whether the current skater has opened a level. */
Sint32 Career_LevelOpen(Sint32 Level);

/** Return the highest level the current skater has opened. */
Sint32 Career_HighestOpenLevel(void);

/** Cash needed to open a level, or the medals as a negative number. */
Sint32 Career_LevelNeeds(Sint32 Level);

/** Show the current level's goals while it loads. */
void Career_LoadingScreen(void);

/** Return the career record of a skater: for a skater built by the player the one of his slot. */
SCharacterProgress *Career_GetCharacterProgress(Sint32 type, Sint32 slot);

/** Return the career record of a skater. */
SCharacterProgress *Career_GetCharacterProgress(Sint32 skater);

/** Give every skater made-up earnings, cash and medals. */
void Career_MakeUpProgress(void);

/** Divide a number that counts the skaters and then those built by the players into the skater and his slot. */
void Career_SplitSkaterNumber(Sint32 skater, Sint32 *type, Sint32 *slot);

#endif // CAREER_INC_H
