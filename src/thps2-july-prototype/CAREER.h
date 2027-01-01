// Career progress, high scores, cheats and saved option preferences.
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

class TrickDatabase;

/** Medals of a competition; each is the number of its goal bit. */
enum EMedalType {
    MEDAL_GOLD = 10,
    MEDAL_SILVER = 11,
    MEDAL_BRONZE = 12,
    MEDAL_NONE = 13,
    /** No medal: every cash icon of the competition has been collected. The name is a best guess. */
    COMPETITION_FINISHED = 15
};

/** Competition medals are stored in three bits of each goal mask. */
enum {
    GOLD_MEDAL_MASK = 1 << MEDAL_GOLD,
    SILVER_MEDAL_MASK = 1 << MEDAL_SILVER,
    BRONZE_MEDAL_MASK = 1 << MEDAL_BRONZE,
    ANY_MEDAL_MASK = GOLD_MEDAL_MASK | SILVER_MEDAL_MASK | BRONZE_MEDAL_MASK
};

/** Goal bit of a competition in which every cash icon has been collected. */
enum { CareerLevelFinishedMask = 1 << COMPETITION_FINISHED };

/** Kinds of level goal. */
enum EGoalType {
    GOAL_SCORE = 0,
    /** Collect S-K-A-T-E. */
    GOAL_LETTERS = 1,
    GOAL_GAPS = 2,
    /** Collect the level's five items. */
    GOAL_ITEMS = 3,
    /** Hit, grind or ride a number of the level's targets. */
    GOAL_TARGETS = 4,
    GOAL_TRICK_GAPS = 5,
    GOAL_TAPE = 6,
    GOAL_ALL_GOALS = 7
};

/** Result of Career_GoalIndex when the level has no such goal. */
enum { NoGoalIndex = -1 };

/** The cheats, in the order of the cheat menu. */
enum ECheat {
    CHEAT_MCSQUEEB,
    CHEAT_PRIVATE_CARRERA,
    CHEAT_OFFICER_DICK,
    CHEAT_SKIP_TO_RESTART,
    CHEAT_KID,
    CHEAT_PERFECT_BALANCE,
    CHEAT_ALWAYS_SPECIAL,
    CHEAT_STUD,
    CHEAT_WEIGHT,
    CHEAT_WIREFRAME,
    CHEAT_SLOW_NIC,
    CHEAT_BIG_HEAD,
    CHEAT_SIM,
    CHEAT_SMOOTH,
    CHEAT_BIG_BOARD,
    CHEAT_HIGH_LEVELS,
    CHEAT_WIDE_LEVELS,
    CHEAT_MOON_PHYSICS,
    CHEAT_DISCO,
    CHEAT_LEVEL_FLIP
};

/** How a cheat is used. */
enum ECheatKind {
    /** Adds a skater. */
    CHEAT_KIND_SKATER,
    /** Turned on and off. */
    CHEAT_KIND_SWITCH,
    /** Set to an amount. */
    CHEAT_KIND_AMOUNT
};

/** One entry in a level's high-score table. */
struct SHighScore
{
    enum { NameLength = 3 };

    char Name[NameLength];
    char Skater;
    Sint32 Score;
};

enum { HighScoreLevelCount = 11, NUMHIGHSCORES = 8, CustomSkaterCount = 5, GapLevelCount = 8, NUMGAPWORDS = 3 };

/** Complete persistent career save: progress, high scores, and options. */
struct SCareer
{
    Sint32 Version;
    SCharacterProgress CharacterProgress[SkaterStatsCount];
    SHighScore HighScore[HighScoreLevelCount][NUMHIGHSCORES];
    /** One bit for each gap ever found in a level. */
    Uint32 GapMask[GapLevelCount][NUMGAPWORDS];
    /** Nothing uses this space. */
    Sint32 unused[6];
    Uint8 LastSkater[2];
    Uint8 LastCostume[2];
    Uint8 LastDeck[2];
    Uint8 LastWheel[2];
    Uint8 LastTrucks[2];
    Uint8 LastLevel;
    Uint16 TimeStamp;
    SOptions Options;
    SCustomInfo CustomSkaterInfo[CustomSkaterCount];
    /** Skaters whose sets of boards LastDeck counts in. */
    Uint8 LastDeckSet[2];
    /** UNLOCKED_ bits. */
    Sint32 Unlocked;
};

/** Reminders already shown in the career. */
enum { UNLOCKED_SPEND_REMINDER = 1, UNLOCKED_SPEND_TIP = 2 };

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

/** Whether the skater had finished the career when the run began. */
extern Sint32 Career_GameClearAtStart;

/** Goals reached during this run, one bit for each. */
extern Sint32 Career_LevelGoalsGot;

/** Initialize career storage, scores, and saved preferences. */
void Career_Init(void);

/** Copy the current settings into the career save. */
void Options_SetPreferences(void);

/** Take the current settings from the career save. */
void Options_GetPreferences(void);

/** Connect the controller buttons to the functions the player gave them. */
void Options_RemapControllers(void);

/** Give one controller its default settings. */
void Options_InitPad(Sint32 pad);

/** Restore default option values. */
void Options_Init(void);

/** Test whether the current skater has reached a goal of this level. */
Sint32 Career_Got(Sint32 Goal);

/** Test whether a goal was reached during this run. */
Sint32 Career_JustGot(Sint32 Goal);

/** Count the goals reached in a level. */
Sint32 Career_LevelTapes(SCharacterProgress *progress, Sint32 Level);

/** Count the gold medals of a skater. The number of levels is not used. */
Sint32 Career_CountGoldMedals(SCharacterProgress *progress, Sint32 numLevels);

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

/** Once every cash icon is collected, finish a competition, or give the all-goals goal if the rest are reached. */
void Career_CheckClear(void);

/** Test whether the current skater has this level's goal of one kind. */
Sint32 Career_GotGoalType(Sint32 Type);

/** Award a competition medal in the requested level. */
void Career_GiveMedal(Sint32 Level, EMedalType medal);

/** Test whether a gap belongs to this level. */
bool Career_GapActive(SGapTrick *pGap);

/** Test whether a gap was ever found. */
Sint32 Career_AnyoneGotGap(SGapTrick *pGap);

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

/** Raise one skill of the current skater for a free point or cash. */
Sint32 Career_BuyPoint(Sint32 whichStat, Sint32 cost);

/** Lower one skill of the current skater and give back what it cost. */
Sint32 Career_SellPoint(Sint32 whichStat);

/** Price of the next skill point. */
Sint32 Career_GetPointCost(void);

/** Test whether a level is open in one kind of game. */
Sint32 Career_LevelOpen(Sint32 Level, Sint32 mode);

/** Return the highest level open in one kind of game. */
Sint32 Career_HighestOpenLevel(Sint32 mode);

/** Cash needed to open a level, or the medals as a negative number. */
Sint32 Career_LevelNeeds(Sint32 Level);

/** Show the current level's goals while it loads. */
void Career_LoadingScreen(Sint32 backOutOnly);

/** Return the career record of a skater. */
SCharacterProgress *Career_GetCharacterProgress(Sint32 skater);

/** Take over the skaters and settings of a career that was loaded. */
void Career_PostLoad(void);

/** Store the chosen skaters and costumes before saving. */
void Career_PreSave(void);

/** Test whether a skater finished the whole career. */
bool Career_GameCleared(Sint32 skater);

/** Finish the career of one skater, but the medals go to the chosen skater. */
void Career_ClearGame(Sint32 skater);

/** Finish the career of every skater, with medals only for the chosen one, and unlock every cheat. */
void Career_ClearGameWithEveryone(void);

/** Unlock a cheat and note the skater whose career did it. */
void Career_UnlockCheat(Sint32 cheat, Sint32 skater);

/** Test whether a cheat is unlocked. */
Sint32 Career_CheatUnlocked(Sint32 cheat);

/** Return the amount a cheat is set to. */
Uint8 Career_CheatAmount(Sint32 cheat);

/** Return the skater whose career unlocked a cheat. */
Uint8 Career_CheatSkater(Sint32 cheat);

/** Test whether a cheat is turned on. */
Uint8 Career_GetCheat(Sint32 cheat);

/** Turn a cheat on or off, or set its amount. */
void Career_SetCheat(Sint32 cheat, Uint8 active, Sint32 playing);

/** Turn a cheat on if it is off, and off if it is on. */
void Career_ToggleCheat(Sint32 cheat, Sint32 playing);

/** Return the cheat that finishing the career unlocks. */
Sint32 Career_NewCheat(void);

/** Give every skater made-up earnings, cash and medals. */
void Career_MakeUpProgress(void);

/** Test whether the skater has finished the career in the run that just ended. */
bool Career_JustClearedGame(void);

/** Count the unlocked cheats. */
Sint32 Career_CountUnlockedCheats(void);

/** Return the name of a cheat. */
char *Career_CheatName(Sint32 cheat);

/** Return how a cheat is used, ECheatKind. */
Sint32 Career_CheatType(Sint32 cheat);

/** Test whether the skater has bought a trick. */
Sint32 Career_IsTrickPurchased(SCharacterProgress *pProgress, Sint32 trickNum);

/** Buy a trick if there is enough cash. */
Sint32 Career_PurchaseTrick(SCharacterProgress *pProgress, Sint32 trickNum, Sint32 cost);

/** Put a trick on an ordinary combination. */
void Career_AssignTrick(SCharacterProgress *pProgress, Sint32 buttonCode, Sint32 trickNum);

/** Put a special trick on a combination, or clear it with NO_TRICK. */
Sint32 Career_AssignSpecialTrick(SCharacterProgress *pProgress, Sint32 comboCode, Sint32 trickNum);

#endif // CAREER_INC_H
