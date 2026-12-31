// Career progression, persistent preferences and controller remapping.

#include "TYPES.h"
#include "CAREER.h"
#include "STATS.h"
#include "PAD.h"
#include "UTILS.h"
#include "MEM.h"
#include "MESS.h"
#include "TRIGSTATE.h"
#include "TRIGNODE.h"
#include "TRIG.h"
#include "TRICKOB.h"
#include "DBAPI.h"
#include "IMAGE.h"
#include "FONTTOOLS.h"
#include "PICKUPS.h"
#include "MAIN.h"
#include "CBRUCE.h"
#include "GSKATER_STATE.h"
#include "RFRONT.h"
#include <STDIO.H>

/** Counts, codes and volume conversions used by the career and option code. */
enum CareerConstant {
    CareerHorseWordUsedLength = MAX_HORSE_LETTERS + 1,
    CareerVersion = 0x60299,
    CareerScoreStep = 5000,
    /** The skaters among whom those of the high scores are chosen. */
    CareerRandomSkaterCount = 13,
    /** The skaters of the game and those the players build. */
    CareerSkaterCount = SKATER_CUSTOM + CustomSkaterCount,
    CareerDefaultSfxVolume = MaxSavedVolume,
    CareerDefaultMusicVolume = MaxSavedVolume / 2,
    CareerDefaultSfxLevel = CareerDefaultSfxVolume * CareerSfxLevelPerVolume,
    CareerDefaultMusicLevel = CareerDefaultMusicVolume * CareerMusicLevelPerVolume,
    /** Goals that must be reached before the all-goals one. */
    CareerGoalsBeforeLast = NUMLEVELGOALS - 1,
    /** The rest of a gap's number after dividing by this says what level it is in. */
    CareerGapLevelStride = 10000,
    /** Each point a skater gained makes the next one this much dearer. */
    CareerPointCostStep = 50
};

// clang-format off
/**
 * Initials used to seed each level's default high-score table.
 *
 * The list ends with a null entry.
 */
char *DefaultHighScoreInitials[] = {
    "RJM", "RAD", "JKU", "JRK", "DRS", "MIK", "SIL", "SMP",
    "JOW", "DMT", "NIC", "NAH", "CJR", "AJC", "KEN", "JJJ",
    "CCT", "TVO", "CAB", "DWP", "GAJ", "JAF", "DWP", "TVO",
    0
};
// clang-format on

/** Settings in use, mirrored into each career save. */
GamePreferences GPreferences = {};

// State of the run, described in CAREER.h.
Sint32 Career_StartEarnings;
Sint32 Career_StartHighestOpenLevel;
Sint32 Career_Gaps;
Sint32 Career_GoalGaps;
Sint32 Career_TrickGaps;
Sint32 Career_MoneyPickups;
Sint32 Career_LevelPickups;
Sint32 Career_LevelPickupsGot;
Sint32 Career_GapGoalGotMask;
Sint32 Career_GapTrickGotMask;
Sint32 Career_LevelGoalsGot;

/** Functions of the four buttons, each named after the button that has it at first. */
enum { TRI_FUNCTION = 0, SQUARE_FUNCTION = 1, CIRCLE_FUNCTION = 2, X_FUNCTION = 3, NUMFUNCTIONS = 4 };

/**
 * Give every skater made-up earnings, cash and medals, to try out the screens
 * that show them. The name is a best guess.
 */
void Career_MakeUpProgress(void)
{
    for (Sint32 i = 0; i < CareerSkaterCount; i++)
    {
        SCharacterProgress *progress = Career_GetCharacterProgress(i);

        progress->CareerEarnings = Rnd(400) * 1000;
        progress->Cash = progress->CareerEarnings * Rnd(100) / 100;
        for (Sint32 Level = 0; Level < NUMLEVELS; Level++)
        {
            Sint32 medal = MEDAL_NONE;

            switch (Rnd(4))
            {
            case 0: medal = MEDAL_GOLD; break;
            case 1: medal = MEDAL_SILVER; break;
            case 2: medal = MEDAL_BRONZE; break;
            }
            progress->GoalMask[Level] = 1 << medal;
        }
    }
}

/**
 * Clear the career save and fill in its default high scores, skills and settings.
 *
 * The skaters built by the players stay. Each level's high scores get random
 * initials and skaters, with scores stepping down by CareerScoreStep. Every
 * skater starts with his own skills and his first board.
 */
void Career_Init(void)
{
    // Nothing reads this switch.
    static char first_game = 1;

    char *skaters = (char *)Mem_New(sizeof(GCareer.CustomSkater), SMALLHEAP, 1);
    char *saved = skaters;
    char *career = (char *)GCareer.CustomSkater;
    for (Sint32 i = 0; i < sizeof(GCareer.CustomSkater); i++)
        *saved++ = *career++;

    char *p = (char *)&GCareer;
    for (Sint32 i = 0; i < sizeof(GCareer); i++)
        *p++ = 0;

    GCareer.Version = CareerVersion;
    char **pHighScore = DefaultHighScoreInitials;
    Sint32 HighScoreCount = 0;
    while (*pHighScore != 0)
    {
        ++pHighScore;
        ++HighScoreCount;
    }

    for (Sint32 Level = 0; Level < HighScoreLevelCount; Level++)
    {
        for (Sint32 Score = 0; Score < NUMHIGHSCORES; Score++)
        {
            pHighScore = DefaultHighScoreInitials + Rnd(HighScoreCount);
            GCareer.HighScore[Level][Score].Name[0] = (*pHighScore)[0];
            GCareer.HighScore[Level][Score].Name[1] = (*pHighScore)[1];
            GCareer.HighScore[Level][Score].Name[2] = (*pHighScore)[2];
            GCareer.HighScore[Level][Score].Score = CareerScoreStep + (NUMHIGHSCORES - 1 - Score) * CareerScoreStep;
            GCareer.HighScore[Level][Score].Skater = Rnd(CareerRandomSkaterCount);
        }
    }

    GHasCareerLoaded = 0;
    GLoadedCareerIsSaved = 0;
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
        GCareer.LastTrucks[i] = 1;

    printf("Copying Initial Stats\n");
    for (Sint32 i = 0; i < CareerSkaterCount; i++)
    {
        SCharacterProgress *progress = Career_GetCharacterProgress(i);
        Sint32 type;
        Sint32 slot;

        Career_SplitSkaterNumber(i, &type, &slot);
        for (Sint32 stat = 0; stat < NUMSTATS; stat++)
            progress->Stats[stat] = Stats[type].Ability[stat];
        progress->PurchasedDecks = 1;
    }
    Options_SetPreferences();

    career = (char *)GCareer.CustomSkater;
    saved = skaters;
    for (Sint32 i = 0; i < sizeof(GCareer.CustomSkater); i++)
        *career++ = *saved++;
    Mem_Delete(skaters);
}

/**
 * Copy the current preferences into the career save and bring the sound
 * levels and the controllers in line with them.
 */
void Options_SetPreferences(void)
{
    GCareer.Options.SFXVolume = GPreferences.Options.SFXVolume;
    GCareer.Options.MusicVolume = GPreferences.Options.MusicVolume;
    GCareer.Options.TrickTipsEnabled = GPreferences.Options.TrickTipsEnabled;
    GCareer.Options.ScoreDisplayEnabled = GPreferences.Options.ScoreDisplayEnabled;
    for (Sint32 padNum = 0; padNum < NUMPADS; padNum++)
    {
        GCareer.Options.AutoKickEnabled[padNum] = GPreferences.Options.AutoKickEnabled[padNum];
        GCareer.Options.VibrationEnabled[padNum] = GPreferences.Options.VibrationEnabled[padNum];
        GCareer.Options.ControllerFunction[padNum][0] = GPreferences.Options.ControllerFunction[padNum][0];
        GCareer.Options.ControllerFunction[padNum][1] = GPreferences.Options.ControllerFunction[padNum][1];
        GCareer.Options.ControllerFunction[padNum][2] = GPreferences.Options.ControllerFunction[padNum][2];
        GCareer.Options.ControllerFunction[padNum][3] = GPreferences.Options.ControllerFunction[padNum][3];
    }
    SFXLEVEL = GCareer.Options.SFXVolume * CareerSfxLevelPerVolume;
    XALEVEL = GCareer.Options.MusicVolume * CareerMusicLevelPerVolume;
    sprintf(GCareer.Options.HorseWord, GPreferences.Options.HorseWord);
    GCareer.Options.HorseLen = GPreferences.Options.HorseLen;
    for (Sint32 i = GPreferences.Options.HorseLen; i < CareerHorseWordUsedLength; i++)
        GCareer.Options.HorseWord[i] = '\0';
    sprintf(GCareer.Options.LastHighScoreInitials, GPreferences.Options.LastHighScoreInitials);
    Options_RemapControllers();
}

/**
 * Connect the four face buttons of each controller to the functions the
 * player gave them.
 */
void Options_RemapControllers(void)
{
    for (Sint32 padNum = 0; padNum < NUMPADS; padNum++)
    {
        SButton *button = &Pad[padNum].Triangle;
        Sint32 *function = GCareer.Options.ControllerFunction[padNum];

        for (Sint32 i = 0; i < NUMFUNCTIONS; i++)
        {
            switch (function[i])
            {
            case TRI_FUNCTION: Pad[padNum].pTriangle = &button[i]; break;
            case SQUARE_FUNCTION: Pad[padNum].pSquare = &button[i]; break;
            case CIRCLE_FUNCTION: Pad[padNum].pCircle = &button[i]; break;
            case X_FUNCTION: Pad[padNum].pX = &button[i]; break;
            }
        }
    }
}

/**
 * Restore default audio, gameplay, controller, and text preferences.
 */
void Options_Init(void)
{
    GPreferences.Options.SFXVolume = CareerDefaultSfxVolume;
    SFXLEVEL = CareerDefaultSfxLevel;
    GPreferences.Options.MusicVolume = CareerDefaultMusicVolume;
    XALEVEL = CareerDefaultMusicLevel;
    GPreferences.Options.TrickTipsEnabled = 1;
    GPreferences.Options.ScoreDisplayEnabled = 1;

    for (Sint32 padNum = 0; padNum < NUMPADS; padNum++)
    {
        GPreferences.Options.AutoKickEnabled[padNum] = 1;
        GPreferences.Options.VibrationEnabled[padNum] = 1;
        GPreferences.Options.ControllerFunction[padNum][0] = TRI_FUNCTION;
        GPreferences.Options.ControllerFunction[padNum][1] = SQUARE_FUNCTION;
        GPreferences.Options.ControllerFunction[padNum][2] = CIRCLE_FUNCTION;
        GPreferences.Options.ControllerFunction[padNum][3] = X_FUNCTION;
    }
    sprintf(GPreferences.Options.HorseWord, "HORSE");
    GPreferences.Options.HorseLen = 5;
    sprintf(GPreferences.Options.LastHighScoreInitials, "AAA");
}

/**
 * Test one goal bit for the current skater and level.
 *
 * @param Goal Goal bit to test.
 * @return Nonzero when the goal has already been awarded.
 */
Sint32 Career_Got(Sint32 Goal)
{
    return (Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater)->GoalMask[GLevel] >> Goal) & 1;
}

/**
 * Test whether a goal was reached during this run.
 */
Sint32 Career_JustGot(Sint32 Goal)
{
    return (Career_LevelGoalsGot >> Goal) & 1;
}

/**
 * Count the goals the current skater has reached in a level. The name is a best guess.
 */
Sint32 Career_CountGoals(Sint32 Level)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Sint32 t = 0;

    for (Sint32 i = 0; i < NUMLEVELGOALS; i++)
    {
        if ((progress->GoalMask[Level] >> i) & 1) t++;
    }
    return t;
}

/**
 * Count the goals the current skater has reached in this level.
 */
Sint32 Career_LevelTapes(void)
{
    return Career_CountGoals(GLevel);
}

/**
 * Count the cash icons the current skater has collected in this level.
 */
Sint32 Career_LevelIcons(void)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Sint32 count = 0;

    for (Sint32 i = 0; i < NUMMONEYWORDS; i++)
    {
        for (Sint32 bit = 0; bit < 32; bit++)
        {
            if ((progress->MoneyMask[GLevel][i] >> bit) & 1) count++;
        }
    }
    return count;
}

/**
 * Give each score goal that the skater's total has reached.
 */
void Career_CheckScore(void)
{
    Sint32 score = GSkater[0]->mPanelData.mTotalScore;
    SGoal *goal = Levels[GLevel].Goal;

    for (Sint32 i = 0; i < NUMLEVELGOALS; i++, goal++)
    {
        if (goal->Type == GOAL_SCORE && score >= goal->Number && !Career_Got(i))
        {
            Career_GiveGoal(i);
        }
    }
}

/**
 * Give a goal of this level: show its text, recount the skater's goals and pay
 * its cash.
 */
void Career_GiveGoal(Sint32 Goal)
{
    Sint32 Level = GLevel;
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);

    Mess_Message(Levels[GLevel].Goal[Goal].pLongDescription, Messprog_Goal, 1, 0, 0);

    Sint32 count = 0;
    Career_LevelGoalsGot |= 1 << Goal;
    progress->GoalMask[Level] |= 1 << Goal;
    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        for (Sint32 j = 0; j < NUMLEVELGOALS; j++)
        {
            if (!Levels[i].isCompetition && ((progress->GoalMask[i] >> j) & 1)) count++;
        }
    }
    progress->NumTapes = count;
    GSkater[0]->mSessionTapes++;
    progress->CareerEarnings += Levels[GLevel].Goal[Goal].Value;
    progress->Cash += Levels[GLevel].Goal[Goal].Value;
    progress->LevelEarnings[GLevel] += Levels[GLevel].Goal[Goal].Value;
    Career_CheckClear();
}

/**
 * Find this level's goal of one kind.
 *
 * @return The goal's number, or NoGoalIndex.
 */
Sint32 Career_GoalIndex(Sint32 Type)
{
    for (Sint32 i = 0; i < NUMLEVELGOALS; i++)
    {
        if (Levels[GLevel].Goal[i].Type == Type) return i;
    }
    return NoGoalIndex;
}

/**
 * Give this level's goal of one kind.
 */
void Career_GiveGoalType(Sint32 Type)
{
    Career_GiveGoal(Career_GoalIndex(Type));
}

/** Give the all-goals goal once every cash icon is collected and the rest of the goals are reached. */
void Career_CheckClear(void)
{
    if (Career_GotGoalType(GOAL_ALL_GOALS)) return;

    if (Career_LevelIcons() >= Career_MoneyPickups && Career_LevelTapes() == CareerGoalsBeforeLast)
    {
        Career_GiveGoalType(GOAL_ALL_GOALS);
    }
}

/**
 * Test whether the current skater has this level's goal of one kind.
 */
Sint32 Career_GotGoalType(Sint32 Type)
{
    Sint32 goal = Career_GoalIndex(Type);

    return goal != NoGoalIndex ? Career_Got(goal) : 0;
}

/**
 * Award a medal to the current skater, then recount his medals.
 *
 * The count leaves out the competitions instead of the other levels, so that it
 * takes goals for medals. Nothing reads the result.
 *
 * @param Level  Level slot to mark with the medal bit.
 * @param medal Medal bit index to award.
 */
void Career_GiveMedal(Sint32 Level, EMedalType medal)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Sint32 g = 0;
    Sint32 s = 0;
    Sint32 b = 0;

    progress->GoalMask[Level] |= 1 << medal;
    for (Sint32 j = 0; j < NUMLEVELS; j++)
    {
        if (!Levels[j].isCompetition)
        {
            if (progress->GoalMask[j] & GOLD_MEDAL_MASK) g++;
            if (progress->GoalMask[j] & SILVER_MEDAL_MASK) s++;
            if (progress->GoalMask[j] & BRONZE_MEDAL_MASK) b++;
        }
    }
    progress->NumGold = g;
    progress->NumSilver = s;
    progress->NumBronze = b;
}

/**
 * Test whether a gap belongs to this level.
 */
bool Career_GapActive(SGapTrick *pGap)
{
    Sint32 number = pGap->Type;

    number %= CareerGapLevelStride;
    if (number >= Levels[GLevel].GapTypeStart && number <= Levels[GLevel].GapTypeEnd) return true;
    return false;
}

/**
 * Test whether a gap of this level counts toward the gap goal.
 */
bool Career_IsGoalGap(SGapTrick *gap)
{
    if (gap->Goal == SGapTrick::GapGoal && Career_GapActive(gap)) return true;
    return false;
}

/**
 * Test whether a gap of this level counts toward the trick goal.
 */
bool Career_IsTrickGap(SGapTrick *gap)
{
    if (gap->Goal == SGapTrick::TrickGoal && Career_GapActive(gap)) return true;
    return false;
}

/**
 * Number a gap among those counting toward the gap goal. The gap must be in the
 * list; nothing is returned otherwise.
 */
Sint32 Career_GapGoalNumber(SGapTrick *pGapGoal)
{
    SGapTrick *p = GapTricks;
    Sint32 index = 0;

    for (; p->Type != SGapTrick::EndOfGaps; p++)
    {
        if (Career_GapActive(p) && Career_IsGoalGap(p))
        {
            if (p == pGapGoal) return index;
            index++;
        }
    }
}

/**
 * Number a gap among those counting toward the trick goal. The gap must be in the
 * list; nothing is returned otherwise.
 */
Sint32 Career_GapTrickNumber(SGapTrick *pGapGoal)
{
    SGapTrick *p = GapTricks;
    Sint32 index = 0;

    for (; p->Type != SGapTrick::EndOfGaps; p++)
    {
        if (Career_GapActive(p) && Career_IsTrickGap(p))
        {
            if (p == pGapGoal) return index;
            index++;
        }
    }
}

/**
 * Number a gap among all those of this level. The gap must be in the list; nothing
 * is returned otherwise.
 */
Sint32 Career_GapIndex(SGapTrick *gap)
{
    SGapTrick *p = GapTricks;
    Sint32 index = 0;

    for (; p->Type != SGapTrick::EndOfGaps; p++)
    {
        if (Career_GapActive(p))
        {
            if (p == gap) return index;
            index++;
        }
    }
}

/** Test whether a gap of the gap goal was found during this run. */
Sint32 Career_GotGoalGap(SGapTrick *pGap)
{
    return (Career_GapGoalGotMask >> Career_GapGoalNumber(pGap)) & 1;
}

/** Test whether a gap of the trick goal was found during this run. */
Sint32 Career_GotTrickGap(SGapTrick *pGap)
{
    return (Career_GapTrickGotMask >> Career_GapTrickNumber(pGap)) & 1;
}

/** Remember that a gap of the gap goal was found during this run. */
void Career_SetGoalGap(SGapTrick *gap)
{
    Career_GapGoalGotMask |= 1 << Career_GapGoalNumber(gap);
}

/** Remember that a gap of the trick goal was found during this run. */
void Career_SetTrickGap(SGapTrick *gap)
{
    Career_GapTrickGotMask |= 1 << Career_GapTrickNumber(gap);
}

/**
 * Remember for good that a gap was found.
 */
void Career_SetGap(SGapTrick *gap)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Sint32 index = Career_GapIndex(gap);

    progress->GapMask[GLevel][index >> 5] |= 1 << (index & 31);
}

/**
 * Count the set bits of a word.
 */
Sint32 Career_CountBits(Uint32 Mask)
{
    Sint32 count = 0;

    while (Mask)
    {
        if (Mask & 1) count++;
        Mask >>= 1;
    }
    return count;
}

/** Count the gaps found during this run that count toward the gap goal. */
Sint32 Career_GoalGapsFound(void)
{
    return Career_CountBits(Career_GapGoalGotMask);
}

/** Count the gaps found during this run that count toward the trick goal. */
Sint32 Career_TrickGapsFound(void)
{
    return Career_CountBits(Career_GapTrickGotMask);
}

/**
 * Remember that a gap was found in a career run. One that counts toward the gap
 * goal gives the goal or shows the count. One that counts toward the trick goal is
 * kept until its trick is landed.
 */
void Career_AwardGap(SGapTrick *pGap)
{
    static char Got[32];

    if (GGame != GAME_CAREER) return;

    Career_SetGap(pGap);
    if (Career_IsGoalGap(pGap) && !Career_GotGoalGap(pGap) && !Career_GotGoalType(GOAL_GAPS))
    {
        Career_SetGoalGap(pGap);
        Sint32 found = Career_GoalGapsFound();
        if (found == Career_GoalGaps)
        {
            Career_GiveGoalType(GOAL_GAPS);
        }
        else
        {
            sprintf(Got, "%d of %d %s", found, Career_GoalGaps, Levels[GLevel].Goal[Career_GoalIndex(GOAL_GAPS)].pString);
            Mess_Message(Got, Messprog_Goal, 1, 0, 0);
        }
    }
    else if (Career_IsTrickGap(pGap) && !Career_GotTrickGap(pGap) && !Career_GotGoalType(GOAL_TRICK_GAPS))
    {
        printf("Remembering we did the %s gap for trick\n", pGap->Name);
        GSkater[0]->mpTrickGap = pGap;
    }
}

/**
 * Count a gap landed with the right trick; give its goal, or show the count.
 */
void Career_AwardTrickGap(SGapTrick *pGap)
{
    static char Got[32];

    if (Career_IsTrickGap(pGap) && !Career_GotTrickGap(pGap) && !Career_GotGoalType(GOAL_TRICK_GAPS))
    {
        Career_SetTrickGap(pGap);
        Sint32 found = Career_TrickGapsFound();
        if (found == Career_TrickGaps)
        {
            Career_GiveGoalType(GOAL_TRICK_GAPS);
        }
        else
        {
            sprintf(Got, "%d of %d Trick Gaps", found, Career_TrickGaps);
            Mess_Message(Got, Messprog_Goal, 1, 0, 0);
        }
    }
}

/**
 * Return the number of a cash icon, kept above its type in the trigger node.
 */
Sint32 Career_IconNumber(Sint32 node)
{
    return (OffsetList[node][1] >> 8) & 0xFF;
}

/**
 * Test whether the current skater has the cash icon of a trigger node already.
 */
Sint32 Career_GotMoney(Sint32 Node)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Sint32 icon = Career_IconNumber(Node);

    return (progress->MoneyMask[GLevel][icon >> 5] >> (icon & 31)) & 1;
}

/** Collect the cash icon of a trigger node. */
void Career_GiveMoney(Sint32 Node, Sint32 Value)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Sint32 icon = Career_IconNumber(Node);

    progress->MoneyMask[GLevel][icon >> 5] |= 1 << (icon & 31);
    progress->CareerEarnings += Value;
    progress->Cash += Value;
    progress->LevelEarnings[GLevel] += Value;
    Career_CheckClear();
}

/**
 * Collect one of the level's items; give the goal, or show the count.
 */
void Career_GetLevelPickup(void)
{
    static char Got[32];

    Career_LevelPickupsGot++;
    Sint32 goal = Career_GoalIndex(GOAL_ITEMS);
    if (goal == NoGoalIndex) return;

    if (Career_LevelPickupsGot == Career_LevelPickups)
    {
        Career_GiveGoal(goal);
    }
    else
    {
        sprintf(Got, "%d of %d %s", Career_LevelPickupsGot, Career_LevelPickups, Levels[GLevel].Goal[goal].pString);
        Mess_Message(Got, Messprog_Goal, 1, 0, 0);
    }
}

/**
 * Note the career's state as the run begins, then count the gaps, cash icons
 * and items of the level. Each cash icon gets its number here.
 */
void Career_CountThings(void)
{
    Career_StartEarnings = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater)->CareerEarnings;
    Career_StartHighestOpenLevel = Career_HighestOpenLevel();
    Career_Gaps = 0;
    Career_GoalGaps = 0;
    Career_TrickGaps = 0;
    Career_MoneyPickups = 0;
    Career_LevelPickups = 0;
    Career_LevelPickupsGot = 0;
    Career_LevelGoalsGot = 0;
    Career_GapGoalGotMask = 0;
    Career_GapTrickGotMask = 0;

    for (SGapTrick *gap = GapTricks; gap->Type != SGapTrick::EndOfGaps; gap++)
    {
        if (Career_GapActive(gap))
        {
            Career_Gaps++;
            if (Career_IsGoalGap(gap))
                Career_GoalGaps++;
            else if (Career_IsTrickGap(gap))
                Career_TrickGaps++;
        }
    }

    for (Sint32 i = 0; i < NumNodes; i++)
    {
        Sint16 *node = OffsetList[i];

        if (*node++ == POWRUP)
        {
            Sint16 type = *node & 0xFF;

            if (type >= MONEYPICKUP20 && type <= MONEYPICKUP100)
            {
                type |= Career_MoneyPickups << 8;
                *node = type;
                Career_MoneyPickups++;
            }
            if (type == LEVELPICKUP) Career_LevelPickups++;
        }
    }
    printf("LevelPickups = %d\n", Career_LevelPickups);
}

/**
 * Raise a skill of the current skater with cash.
 *
 * @return Whether the skill was raised.
 */
Sint32 Career_BuyPoint(Sint32 whichStat, Sint32 cost)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);

    if (progress->Cash >= cost)
    {
        if (progress->Stats[whichStat] >= MaxSkillPoints) return 0;

        progress->Stats[whichStat]++;
        progress->Cash -= cost;
        return 1;
    }
    return 0;
}

/**
 * Lower a skill of the current skater, giving back the price of the point.
 *
 * @return Whether the skill was lowered.
 */
Sint32 Career_SellPoint(Sint32 whichStat)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);

    if (progress->Stats[whichStat] == 0) return 0;

    progress->Stats[whichStat]--;
    progress->Cash += Career_GetPointCost();
    return 1;
}

/**
 * Price of the next skill point. The first costs 50, and each point gained over
 * the skills of a new built skater adds 50.
 */
Sint32 Career_GetPointCost(void)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Sint32 gained = 0;
    Sint32 base = 0;

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        gained += progress->Stats[i];
        base += Stats[SKATER_CUSTOM].Ability[i];
    }
    gained -= base;
    return (gained + 1) * CareerPointCostStep;
}

/**
 * Count the competitions in which the current skater won a medal.
 */
Sint32 Career_CountMedals(void)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    Sint32 count = 0;

    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition && progress->GoalMask[i]) count++;
    }
    return count;
}

/**
 * Test whether the current skater has opened a level: the medals or cash asked
 * for by every level up to it.
 */
Sint32 Career_LevelOpen(Sint32 Level)
{
    if (Cheat_LevelSelect) return 1;

    SCharacterProgress *progress = Career_GetCharacterProgress(SelectedSkater, SelectedCustomSkater);
    for (Sint32 i = 0; i <= Level; i++)
    {
        if (Levels[i].MedalsToUnlock == 0)
        {
            if (progress->CareerEarnings < Levels[i].MoneyToUnlock) return 0;
        }
        else if (Career_CountMedals() < Levels[i].MedalsToUnlock)
        {
            return 0;
        }
    }
    return 1;
}

/**
 * Return the highest level the current skater has opened.
 */
Sint32 Career_HighestOpenLevel(void)
{
    if (Cheat_LevelSelect) return NUMLEVELS - 1;

    Sint32 best = 0;
    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Career_LevelOpen(i)) best = i;
    }
    return best;
}

/**
 * Return the cash needed to open a level, or the number of medals as a
 * negative number.
 */
Sint32 Career_LevelNeeds(Sint32 Level)
{
    if (Career_LevelOpen(Level)) return 0;

    if (Levels[Level].MedalsToUnlock) return -Levels[Level].MedalsToUnlock;
    return Levels[Level].MoneyToUnlock;
}

/**
 * Show the current level's goals while it loads: its checklist with the goals
 * already reached ticked off, and the cash for each. The picture is drawn into both
 * screen buffers, but the prompt only into the second.
 */
void Career_LoadingScreen(void)
{
    FontManager::LoadFont("s2goal.fnt");
    Font font;
    font = *FontManager::GetFont("s2goal.fnt");
    font.JustX = JUST_CENTER;
    font.JustY = JUST_BASELINE;
    font.R = 128;
    font.G = 128;
    font.B = 128;
    font.Shadow = 0;
    font.SpaceX = 0;
    font.SpaceY = 0;
    font.Scale = NormalTextScale;
    font.CharMap = Font::CHARMAP_LOWERCASE;

    Sprite2 *background = new Sprite2("s2bgd6.bmp", 1, 0, 0);
    Sprite2 *check = new Sprite2("s2_scrib.bmp", 1, 0, 0);
    background->removeFromMemory();
    check->removeFromMemory();

    for (Sint32 frame = 0; frame < 2; frame++)
    {
        char title[40];
        char cash[24];

        Db_FlipClear();
        CalcPolyBufferEnd();
        sprintf(title, "%s Checklist", Levels[GLevel].pLevelName);
        font.JustX = JUST_CENTER;
        font.draw(256, 40, title, 0);
        for (Sint32 i = 0; i < NUMLEVELGOALS; i++)
        {
            if (Career_Got(i)) check->draw(105, 50 + i * 16, 0);
            font.JustX = JUST_LEFT;
            char *text = Levels[GLevel].Goal[i].pShortDescription;
            if (text == 0) text = Levels[GLevel].Goal[i].pLongDescription;
            font.draw(130, 60 + i * 16, text, 0);
            sprintf(cash, "$%d", Levels[GLevel].Goal[i].Value);
            font.JustX = JUST_RIGHT;
            font.draw(407, 60 + i * 16, cash, 0);
        }
        font.JustX = JUST_CENTER;
        if (frame == 1) font.draw(256, 220, "Press X to Play", 0);
        background->draw(0, 0, 0);
        DrawSync(0);
        Pause(1);
        Db_DisplayDraw();
    }

    delete background;
    delete check;
    FontManager::UnloadFont("s2goal.fnt");
}

/**
 * Divide a number that counts the skaters and then those built by the players
 * into the skater and his slot. The name is a best guess.
 */
void Career_SplitSkaterNumber(Sint32 skater, Sint32 *type, Sint32 *slot)
{
    if (skater < SKATER_CUSTOM)
    {
        *type = skater;
        *slot = 0;
    }
    else
    {
        *type = SKATER_CUSTOM;
        *slot = skater - SKATER_CUSTOM;
    }
}

/**
 * Return the career record of a skater. A skater built by a player has it in his slot.
 */
SCharacterProgress *Career_GetCharacterProgress(Sint32 type, Sint32 slot)
{
    if (type == SKATER_CUSTOM) return &GCareer.CustomSkater[slot].Progress;
    return &GCareer.CharacterProgress[type];
}

/**
 * Return the career record of a skater by the number that counts the built ones after the rest.
 */
SCharacterProgress *Career_GetCharacterProgress(Sint32 skater)
{
    Sint32 type;
    Sint32 slot;

    Career_SplitSkaterNumber(skater, &type, &slot);
    return Career_GetCharacterProgress(type, slot);
}
