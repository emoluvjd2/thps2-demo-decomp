// Career progression, cheats, persistent preferences and controller remapping.

#include "TYPES.h"
#include "globals.h"
#include "CAREER.h"
#include "FRONTEND2STATE.h"
#include "STATS.h"
#include "PAD.h"
#include "UTILS.h"
#include "MEM.h"
#include "MESS.h"
#include "SFX.h"
#include "VIDEO.h"
#include "LOCALTXT.h"
#include "TRIGSTATE.h"
#include "TRIGNODE.h"
#include "TRIG.h"
#include "TRICKOB.h"
#include "M3D.h"
#include "FRONT.h"
#include "DBAPI.h"
#include "IMAGE.h"
#include "FONTTOOLS.h"
#include "TRICKDATABASE.h"
#include "PLAYERS.h"
#include "PHYSICS.h"
#include "PSXREGION.h"
#include "PICKUPS.h"
#include "LOADINGSCREEN.h"
#include <STDIO.H>

// The career save (GCareer) and the skaters whose progress it records.
#include "EDITORGLOBAL.h"
#include "MAIN.h"
#include "CBRUCE.h"
#include "MEMCARD.h"

/** Counts, codes and volume conversions used by the career and option code. */
enum CareerConstant {
    CareerHorseWordUsedLength = MAX_HORSE_LETTERS + 1,
    CareerVersion = 0x72800,
    CareerScoreStep = 5000,
    CareerLevelScoreStep = 20000,
    CareerDefaultSfxVolume = MaxSavedVolume,
    CareerDefaultMusicVolume = MaxSavedVolume / 2,
    CareerDefaultSfxLevel = CareerDefaultSfxVolume * CareerSfxLevelPerVolume,
    CareerDefaultMusicLevel = CareerDefaultMusicVolume * CareerMusicLevelPerVolume,
    /** The ten boards of a skater. */
    CareerAllBoards = 0x3FF,
    /** Goals that must be reached before the all-goals one. */
    CareerGoalsBeforeLast = NUMLEVELGOALS - 1,
    /** The rest of a gap's number after dividing by this says what level it is in. */
    CareerGapLevelStride = 10000,
    /** Each point a skater gained makes the next one this much dearer. */
    CareerPointCostStep = 50,
    /** Goals of all levels without a competition. */
    CareerGoalCount = 50,
    /** Weight given with a build. It has no effect: CSuper::Fatten puts the build's own in its place. */
    CareerBuildWeight = -120,
    /** Dollars earned and left of a career that a cheat finishes. */
    ClearedGameEarnings = 900000,
    ClearedGameCash = 500000
};

// clang-format off
/**
 * Initials used to seed each level's default high-score table.
 *
 * The list ends with a null entry.
 */
char *DefaultHighScoreInitials[40] = {
    "RJM", "RAD", "JKU", "JKS", "JGA", "MIK", "SIL", "SMP",
    "JOW", "ECF", "ARS", "DDT", "NSN", "DAB", "GAJ", "NIC",
    "NAH", "CJR", "AJC", "RED", "JAF", "NVF", "TMJ", "JRS",
    "CRA", "EAB", "DRM", "AJG", "HSM", "JLS", "IAN", "ALO",
    "LEC", "BDC", "MST", "DJA", "NF ", "FOO", "DAV",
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
Sint32 Career_TotalGaps;
Sint32 Career_MoneyPickups;
Sint32 Career_LevelPickups;
Sint32 Career_LevelPickupsGot;
Sint32 Career_GapGoalGotMask;
Sint32 Career_GapTrickGotMask;
Sint32 Career_GameClearAtStart;
Sint32 Career_LevelGoalsGot;
Sint32 UnlockingSkater;

/** Test whether a skater owns a board. */
static inline Sint32 Career_OwnsBoard(Sint32 skater, Sint32 board)
{
    return Career_GetCharacterProgress(skater)->PurchasedDecks & (1 << board);
}

/** Set a block of memory to 0. */
static inline void ClearBytes(void *block, Uint32 size)
{
    char *p = (char *)block;
    for (Uint32 i = 0; i < size; i++)
        *p++ = 0;
}

/**
 * Clear the career save and fill in its default high scores and settings.
 *
 * The skaters built by the player and their tricks are kept. Each level's high
 * scores get random initials and unlocked professional skaters, with higher
 * scores for later levels. Every skater starts without progress and with their
 * own tricks, and boards the skater no longer owns are taken away.
 */
void Career_Init(void)
{
    // Nothing reads this switch.
    static char first_game = 1;

    SCustomInfo *skaters = (SCustomInfo *)Mem_New(sizeof(GCareer.CustomSkaterInfo), SMALLHEAP, 1);
    Mem_CopyBytes(skaters, GCareer.CustomSkaterInfo, sizeof(GCareer.CustomSkaterInfo));
    SSavedTricks *tricks = (SSavedTricks *)Mem_New(sizeof(GCareer.SavedTricks), SMALLHEAP, 1);
    Mem_CopyBytes(tricks, GCareer.SavedTricks, sizeof(GCareer.SavedTricks));

    ClearBytes(&GCareer, sizeof(GCareer));

    GCareer.Version = CareerVersion;
    Mem_CopyBytes(GCareer.CustomSkaterInfo, skaters, sizeof(GCareer.CustomSkaterInfo));
    Mem_Delete(skaters);
    Mem_CopyBytes(GCareer.SavedTricks, tricks, sizeof(GCareer.SavedTricks));
    Mem_Delete(tricks);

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
            GCareer.HighScore[Level][Score].Score = Level * CareerLevelScoreStep + CareerScoreStep + (NUMHIGHSCORES - 1 - Score) * CareerScoreStep;
            Sint32 skater;
            do
            {
                skater = Rnd(SkaterStatsCount);
            } while (!Stats[skater].Available || (Stats[skater].Flags & SKATER_CUSTOM) || (Stats[skater].Flags & SKATER_SECRET));
            GCareer.HighScore[Level][Score].Skater = skater;
        }
    }

    GHasCareerLoaded = 0;

    TrickDatabase *list = new TrickDatabase;
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        Career_InitProgress(i, list);
        if (Stats[i].Flags & SKATER_CUSTOM) Career_RestoreSnapShot(GetCustomSkaterSlotIndex(i));
    }
    list->AssignDefaultTricks(0, 1);
    delete list;

    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (!Career_OwnsBoard(GPreferences.SkaterDeckOwner[i], GPreferences.SkaterDeck[i]))
        {
            GPreferences.SkaterDeck[i] = 0;
            GPreferences.SkaterDeckOwner[i] = i;
        }
    }
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        Sint32 skater = GPreferences.Skater[i];

        GPreferences.Deck[i] = GPreferences.SkaterDeck[skater];
        GPreferences.DeckOwner[i] = GPreferences.SkaterDeckOwner[skater];
        GPreferences.Trucks[i] = GPreferences.SkaterTrucks[skater];
    }

    Options_SetPreferences();
    GCareer.Options.Cheats[CHEAT_WEIGHT].Active = CSuper::NormalWeight;
    GCareer.Options.Handicap[0] = 0;
    GCareer.Options.Handicap[1] = 0;
    MMU_ResetQuickSave();
}

/**
 * Copy current preferences into the career save and refresh derived values.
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
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        GCareer.LastSkater[i] = GPreferences.Skater[i];
        GCareer.LastDeck[i] = GPreferences.Deck[i];
        GCareer.LastDeckSet[i] = GPreferences.DeckOwner[i];
        GCareer.LastTrucks[i] = GPreferences.Trucks[i];
    }
}

/**
 * Take the current preferences from the career save. Every skater goes back
 * to their own first board, except the skaters the players last used.
 */
void Options_GetPreferences(void)
{
    GPreferences.Options.SFXVolume = GCareer.Options.SFXVolume;
    GPreferences.Options.MusicVolume = GCareer.Options.MusicVolume;
    GPreferences.Options.TrickTipsEnabled = GCareer.Options.TrickTipsEnabled;
    GPreferences.Options.ScoreDisplayEnabled = GCareer.Options.ScoreDisplayEnabled;
    SFXLEVEL = GCareer.Options.SFXVolume * CareerSfxLevelPerVolume;
    XALEVEL = GCareer.Options.MusicVolume * CareerMusicLevelPerVolume;
    for (Sint32 i = 0; i < NUMPADS; i++)
    {
        GPreferences.Options.AutoKickEnabled[i] = GCareer.Options.AutoKickEnabled[i];
        GPreferences.Options.VibrationEnabled[i] = GCareer.Options.VibrationEnabled[i];
        GPreferences.Options.ControllerFunction[i][0] = GCareer.Options.ControllerFunction[i][0];
        GPreferences.Options.ControllerFunction[i][1] = GCareer.Options.ControllerFunction[i][1];
        GPreferences.Options.ControllerFunction[i][2] = GCareer.Options.ControllerFunction[i][2];
        GPreferences.Options.ControllerFunction[i][3] = GCareer.Options.ControllerFunction[i][3];
    }
    sprintf(GPreferences.Options.HorseWord, GCareer.Options.HorseWord);
    GPreferences.Options.HorseLen = GCareer.Options.HorseLen;
    for (Sint32 i = GCareer.Options.HorseLen; i < CareerHorseWordUsedLength; ++i)
        GPreferences.Options.HorseWord[i] = '\0';
    sprintf(GPreferences.Options.LastHighScoreInitials, GCareer.Options.LastHighScoreInitials);
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        GPreferences.SkaterDeck[i] = 0;
        GPreferences.SkaterDeckOwner[i] = i;
        GPreferences.SkaterTrucks[i] = DefaultTrucks;
    }
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        Sint32 skater = GCareer.LastSkater[i];

        GPreferences.Skater[i] = skater;
        GPreferences.Deck[i] = GPreferences.SkaterDeck[skater] = GCareer.LastDeck[i];
        GPreferences.DeckOwner[i] = GPreferences.SkaterDeckOwner[skater] = GCareer.LastDeckSet[i];
        GPreferences.Trucks[i] = GPreferences.SkaterTrucks[skater] = GCareer.LastTrucks[i];
    }
}

/**
 * Connect the controller buttons to the functions the player gave them.
 */
void Options_RemapControllers(void)
{
    for (Sint32 padNum = 0; padNum < NUMPADS; padNum++)
    {
        SButton *button = &Pad[padNum].LeftOne;
        Sint32 *function = GCareer.Options.ControllerFunction[padNum];

        for (Sint32 i = 0; i < SHOULDER_FUNCTION_COUNT; i++)
        {
            switch (function[i])
            {
            case SHOULDER_SPIN_LEFT: Pad[padNum].pLeftOne = &button[i]; break;
            case SHOULDER_NOLLIE: Pad[padNum].pLeftTwo = &button[i]; break;
            case SHOULDER_SPIN_RIGHT: Pad[padNum].pRightOne = &button[i]; break;
            case SHOULDER_SWITCH_CONTROL: Pad[padNum].pRightTwo = &button[i]; break;
            }
        }
    }
}

/**
 * Give one controller its default buttons, vibration and automatic kicking.
 */
void Options_InitPad(Sint32 pad)
{
    GPreferences.Options.AutoKickEnabled[pad] = 1;
    GPreferences.Options.VibrationEnabled[pad] = 1;
    GPreferences.Options.ControllerFunction[pad][0] = SHOULDER_SPIN_LEFT;
    GPreferences.Options.ControllerFunction[pad][1] = SHOULDER_NOLLIE;
    GPreferences.Options.ControllerFunction[pad][2] = SHOULDER_SPIN_RIGHT;
    GPreferences.Options.ControllerFunction[pad][3] = SHOULDER_SWITCH_CONTROL;
}

/**
 * Restore default audio, gameplay, controller, equipment and text preferences.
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
        Options_InitPad(padNum);
    sprintf(GPreferences.Options.HorseWord, "HORSE");
    GPreferences.Options.HorseLen = 5;
    sprintf(GPreferences.Options.LastHighScoreInitials, "AAA");
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        GPreferences.Skater[i] = TonyHawk;
        GPreferences.Deck[i] = 0;
        GPreferences.DeckOwner[i] = 0;
        GPreferences.Trucks[i] = DefaultTrucks;
    }
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        GPreferences.SkaterDeck[i] = 0;
        GPreferences.SkaterDeckOwner[i] = i;
        GPreferences.SkaterTrucks[i] = DefaultTrucks;
    }
}

/**
 * Test one goal bit for the current skater and level.
 *
 * @param Goal Goal bit to test.
 * @return Nonzero when the goal has already been awarded.
 */
Sint32 Career_Got(Sint32 Goal)
{
    return (Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->GoalMask[GLevel] >> Goal) & 1;
}

/**
 * Test whether a goal was reached during this run.
 */
Sint32 Career_JustGot(Sint32 Goal)
{
    return (Career_LevelGoalsGot >> Goal) & 1;
}

/**
 * Count the goals reached in a level.
 */
Sint32 Career_LevelTapes(SCharacterProgress *progress, Sint32 Level)
{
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
    return Career_LevelTapes(Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID()), GLevel);
}

/**
 * Count the cash icons the current skater has collected in this level.
 */
Sint32 Career_LevelIcons(void)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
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
    SCharacterProgress *progress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());

    SFX_PlayX(SND_UNLOCKED, NormalSoundVolume, 0);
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

/**
 * Once every cash icon is collected, mark a competition finished; in other
 * levels give the all-goals goal when the rest have been reached.
 */
void Career_CheckClear(void)
{
    if (Career_LevelIcons() < Career_MoneyPickups) return;

    if (Levels[GLevel].isCompetition)
    {
        Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->GoalMask[GLevel] |= CareerLevelFinishedMask;
    }
    else if (!Career_GotGoalType(GOAL_ALL_GOALS) && Career_LevelTapes() == CareerGoalsBeforeLast)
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
 * Award a medal to the current skater, then recount their gold medals.
 *
 * @param Level  Level slot to mark with the medal bit.
 * @param medal Medal bit index to award.
 */
void Career_GiveMedal(Sint32 Level, EMedalType medal)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
    Sint32 g = 0;

    progress->GoalMask[Level] |= 1 << medal;
    for (Sint32 j = 0; j < NUMLEVELS; j++)
    {
        if (Levels[j].isCompetition && (progress->GoalMask[j] & GOLD_MEDAL_MASK))
        {
            g++;
        }
    }
    progress->NumGold = g;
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
    Sint32 index = 0;

    for (SGapTrick *p = GapTricks; p->Type != SGapTrick::EndOfGaps; p++)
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
    Sint32 index = 0;

    for (SGapTrick *p = GapTricks; p->Type != SGapTrick::EndOfGaps; p++)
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
    Sint32 index = 0;

    for (SGapTrick *p = GapTricks; p->Type != SGapTrick::EndOfGaps; p++)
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
 * Test whether a gap was ever found.
 */
Sint32 Career_AnyoneGotGap(SGapTrick *pGap)
{
    Sint32 index = Career_GapIndex(pGap);

    return GCareer.GapMask[GLevel][index >> 5] & (1 << (index & 31));
}

/**
 * Remember for good that a gap was found.
 */
void Career_SetGap(SGapTrick *gap)
{
    Sint32 index = Career_GapIndex(gap);

    GCareer.GapMask[GLevel][index >> 5] |= 1 << (index & 31);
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
 * Count a landed gap toward the gap goal; give the goal, or show the count.
 */
void Career_AwardGoalGap(SGapTrick *gap)
{
    static char Got[32];

    Career_SetGoalGap(gap);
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

/**
 * Remember that a gap was found, and keep one that counts toward a goal until
 * the skater lands.
 */
void Career_AwardGap(SGapTrick *pGap)
{
    if (GEditedPark) return;

    if (GGame == GAME_CAREER || GGame == GAME_SINGLE || GGame == GAME_PRACTICE)
    {
        Career_SetGap(pGap);
        if (GGame == GAME_CAREER)
        {
            if (Career_IsGoalGap(pGap) && !Career_GotGoalGap(pGap) && !Career_GotGoalType(GOAL_GAPS))
            {
                if (GSkater[0]->mpGoalGap) Career_AwardGoalGap(GSkater[0]->mpGoalGap);
                GSkater[0]->mpGoalGap = pGap;
            }
            else if (Career_IsTrickGap(pGap) && !Career_GotTrickGap(pGap) && !Career_GotGoalType(GOAL_TRICK_GAPS))
            {
                GSkater[0]->mpTrickGap = pGap;
            }
        }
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
 * Test whether the cash icon of a trigger node was already collected. A replay
 * uses the icons that were left when it was recorded. The progress of the chosen
 * skater is looked up first, but not used.
 */
Sint32 Career_GotMoney(Sint32 Node)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
    Sint32 icon = Career_IconNumber(Node);
    Sint32 icons;

    if (Video_Playing())
        icons = GVideoMoneyMask[icon >> 5];
    else
    {
        progress = Career_GetCharacterProgress(GSkater[0]->mSkaterType);
        icons = progress->MoneyMask[GLevel][icon >> 5];
    }
    return (icons >> (icon & 31)) & 1;
}

/**
 * Collect the cash icon of a trigger node, and say so when it was the last.
 */
void Career_GiveMoney(Sint32 Node, Sint32 Value)
{
    if (Video_Playing()) return;

    SCharacterProgress *progress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
    Sint32 icon = Career_IconNumber(Node);

    progress->MoneyMask[GLevel][icon >> 5] |= 1 << (icon & 31);
    progress->CareerEarnings += Value;
    progress->Cash += Value;
    Career_CheckClear();
    if (Career_MoneyPickups == Career_LevelIcons() && (Levels[GLevel].isCompetition || !Career_GotGoalType(GOAL_ALL_GOALS)))
    {
        Mess_Message(GameText.pCashIconsCleared, Messprog_Goal, 1, 0, 0);
    }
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
        Mess_DeleteMessage(Got);
        Mess_Message(Got, Messprog_Goal, 1, 0, 0);
    }
}

/**
 * Note the career's state as the run begins, then count the gaps, cash icons
 * and items of the level. Each cash icon gets its number here.
 */
void Career_CountThings(void)
{
    Career_StartEarnings = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->CareerEarnings;
    Career_StartHighestOpenLevel = Career_HighestOpenLevel(GAME_CAREER);
    Career_Gaps = 0;
    Career_GoalGaps = 0;
    Career_TrickGaps = 0;
    Career_MoneyPickups = 0;
    Career_GameClearAtStart = Career_GameCleared(FrontEnd2_SkaterManager.GetSkaterID());
    Career_LevelPickups = 0;
    Career_LevelPickupsGot = 0;
    Career_LevelGoalsGot = 0;
    Career_GapGoalGotMask = 0;
    Career_GapTrickGotMask = 0;
    Career_TotalGaps = 0;

    for (SGapTrick *gap = GapTricks; gap->Type != SGapTrick::EndOfGaps; gap++)
    {
        Sint32 number = gap->Type;

        number %= CareerGapLevelStride;
        Career_TotalGaps++;
        if ((number >= Levels[LEVEL_CHOPPER_DROP].GapTypeStart && number <= Levels[LEVEL_CHOPPER_DROP].GapTypeEnd) ||
            (number >= Levels[LEVEL_SKATE_HEAVEN].GapTypeStart && number <= Levels[LEVEL_SKATE_HEAVEN].GapTypeEnd) || number < 0)
        {
            Career_TotalGaps--;
        }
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

            if (type >= MONEYPICKUP250 && type <= MONEYPICKUP100)
            {
                type |= Career_MoneyPickups << 8;
                *node = type;
                Career_MoneyPickups++;
            }
            if (type == LEVELPICKUP) Career_LevelPickups++;
        }
    }
}

/**
 * Count every gap ever found.
 */
Sint32 Career_GapsFound(void)
{
    Sint32 count = 0;

    for (Sint32 i = 0; i < GapLevelCount; i++)
    {
        for (Sint32 j = 0; j < NUMGAPWORDS; j++)
            count += Career_CountBits(GCareer.GapMask[i][j]);
    }
    return count;
}

/**
 * Test whether every gap was found.
 */
Sint32 Career_GotAllGaps(void)
{
    return Career_GapsFound() >= Career_TotalGaps;
}

/**
 * Raise a skill of the current skater, with a free point of a built skater or
 * with cash.
 *
 * @return Whether the skill was raised.
 */
Sint32 Career_BuyPoint(Sint32 whichStat, Sint32 cost)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());

    if (progress->Stats[whichStat] >= MaxSkillPoints) return 0;

    if (IsInitialCustomSkaterRevision(FrontEnd2_SkaterManager.GetSkaterID()))
    {
        if (GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID())].PointsLeft > 0)
        {
            GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID())].PointsLeft--;
            GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID())].AddedSkill[whichStat]++;
            progress->Stats[whichStat]++;
            return 1;
        }
        return 0;
    }

    if (progress->Cash >= cost)
    {
        progress->Stats[whichStat]++;
        progress->Cash -= cost;
        return 1;
    }
    return 0;
}

/**
 * Lower a skill of the current skater, giving back a free point of a built
 * skater or the price of the point.
 *
 * @return Whether the skill was lowered.
 */
Sint32 Career_SellPoint(Sint32 whichStat)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());

    if (progress->Stats[whichStat] == 0) return 0;

    if (IsInitialCustomSkaterRevision(FrontEnd2_SkaterManager.GetSkaterID()))
    {
        if (GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID())].PointsLeft < FreeSkillPoints)
        {
            GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID())].PointsLeft++;
            GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID())].AddedSkill[whichStat]--;
            progress->Stats[whichStat]--;
            return 1;
        }
        return 0;
    }

    progress->Stats[whichStat]--;
    progress->Cash += Career_GetPointCost();
    return 1;
}

/**
 * Price of the next skill point. The first costs 50, and each point gained over
 * the skills of the first built skater and the five free ones adds 50.
 */
Sint32 Career_GetPointCost(void)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());
    Sint32 custom = GetCustomSkaterIndex(0);
    Sint32 gained = 0;
    Sint32 base = 0;

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        gained += progress->Stats[i];
        base += Stats[custom].Ability[i];
    }
    gained -= base;
    if (Stats[FrontEnd2_SkaterManager.GetSkaterID()].Flags & SKATER_CUSTOM)
    {
        gained -= FreeSkillPoints - GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(FrontEnd2_SkaterManager.GetSkaterID())].PointsLeft;
    }
    else
    {
        gained -= FreeSkillPoints;
    }
    return (gained + 1) * CareerPointCostStep;
}

/**
 * Count the competitions in which a skater won a medal.
 */
Sint32 Career_CountMedals(SCharacterProgress *progress)
{
    Sint32 count = 0;

    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition && (progress->GoalMask[i] & ANY_MEDAL_MASK)) count++;
    }
    return count;
}

/**
 * Test whether a skater has opened a level: the medals or cash asked for by
 * every level up to it.
 */
Sint32 Career_SkaterLevelOpen(Sint32 Level, SCharacterProgress *progress)
{
    if (Cheat_LevelSelect) return 1;

    for (Sint32 i = 0; i <= Level; i++)
    {
        if (Levels[i].MedalsToUnlock == 0)
        {
            if (progress->CareerEarnings < Levels[i].MoneyToUnlock) return 0;
        }
        else if (Career_CountMedals(progress) < Levels[i].MedalsToUnlock)
        {
            return 0;
        }
    }
    return 1;
}

/**
 * Test whether a level is open. In the career it depends on the current
 * skater; elsewhere any skater's career can open it.
 */
Sint32 Career_LevelOpen(Sint32 Level, Sint32 mode)
{
    if (Cheat_LevelSelect) return 1;
    if (Level == LEVEL_CHOPPER_DROP && (GCareer.Unlocked & UNLOCKED_LEVEL_9)) return 1;
    if (Level == LEVEL_SKATE_HEAVEN && (GCareer.Unlocked & UNLOCKED_LEVEL_10)) return 1;

    switch (mode)
    {
    case GAME_CAREER: return Career_SkaterLevelOpen(Level, Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID()));
    case GAME_PRACTICE:
    case GAME_SINGLE:
    case GAME_MULTI_FREE_SKATE:
        for (Sint32 i = 0; i < SkaterStatsCount; i++)
        {
            if (Career_SkaterLevelOpen(Level, Career_GetCharacterProgress(i))) return 1;
        }
        return 0;
    }

    // The first four levels are always open for the games of two players.
    if (Level < LEVEL_VENICE) return 1;
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (Career_SkaterLevelOpen(Level, Career_GetCharacterProgress(i))) return 1;
    }
    return 0;
}

/**
 * Return the highest open level.
 */
Sint32 Career_HighestOpenLevel(Sint32 mode)
{
    if (Cheat_LevelSelect) return NUMLEVELS - 1;

    Sint32 best = 0;
    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Career_LevelOpen(i, mode)) best = i;
    }
    return best;
}

/**
 * Return the cash needed to open a level, or the number of medals as a
 * negative number.
 */
Sint32 Career_LevelNeeds(Sint32 Level)
{
    if (Career_SkaterLevelOpen(Level, Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID()))) return 0;

    if (Levels[Level].MedalsToUnlock) return -Levels[Level].MedalsToUnlock;
    return Levels[Level].MoneyToUnlock;
}

/**
 * Show the current level's goals, marking those reached, over the loading
 * picture. The prompt under the list tells which buttons can be pressed and is
 * drawn in one of the two display buffers only.
 *
 * @param state  Buttons that can be pressed, LOADINGPROMPT_.
 */
void Career_LoadingScreen(Sint32 state)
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
    font.SetCharMap(Font::CHARMAP_LOWERCASE);

    Sprite2 *background = new Sprite2("s2bgd6.bmp", 1, 0, 0);
    Sprite2 *check = new Sprite2("s2_scrib.bmp", 1, 0, 0);
    Sprite2 *prompt;
    switch (state)
    {
    case LOADINGPROMPT_XONLY: prompt = new Sprite2("s2press3.bmp", 1, 0, 0); break;
    case LOADINGPROMPT_BACKOUTONLY: prompt = new Sprite2("s2press2.bmp", 1, 0, 0); break;
    default: prompt = new Sprite2("s2pressx.bmp", 1, 0, 0); break;
    }
    prompt->JustX = JUST_CENTER;
    prompt->removeFromMemory();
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
        if (frame == 1) prompt->draw(256, 213, 0);
        background->draw(0, 0, 0);
        DrawSync(0);
        Pause(1);
        Db_DisplayDraw();
    }

    delete background;
    delete check;
    delete prompt;
    FontManager::UnloadFont("s2goal.fnt");
}

/**
 * Return the career record of a skater.
 */
SCharacterProgress *Career_GetCharacterProgress(Sint32 skater)
{
    return &GCareer.CharacterProgress[skater];
}

/**
 * Test whether the skater has bought a trick.
 */
Sint32 Career_IsTrickPurchased(SCharacterProgress *pProgress, Sint32 trickNum)
{
    Sint32 word = trickNum / 32;
    Sint32 bit = trickNum % 32;

    return (pProgress->PurchasedTricks[word] >> bit) & 1;
}

/**
 * Buy a trick if there is enough cash. Without that 0 is returned, and nothing is
 * returned otherwise.
 */
Sint32 Career_PurchaseTrick(SCharacterProgress *pProgress, Sint32 trickNum, Sint32 cost)
{
    if (pProgress->Cash < cost) return 0;

    pProgress->Cash -= cost;
    Sint32 word = trickNum / 32;
    Sint32 bit = trickNum % 32;
    pProgress->PurchasedTricks[word] |= 1 << bit;
}

/**
 * Put a trick on an ordinary combination.
 */
void Career_AssignTrick(STrickConfig *pConfig, Sint32 buttonCode, Sint32 trickNum)
{
    pConfig->AssignedTricks[buttonCode] = trickNum;
}

/**
 * Find the combination a special trick is on.
 */
Sint32 Career_SpecialTrickAssigned(STrickConfig *pConfig, Sint32 trickNum, Uint8 *comboCode)
{
    for (Sint32 i = 0; i < NUMSPECIALS; i++)
    {
        if (pConfig->SpecialTricks[i] == trickNum)
        {
            *comboCode = pConfig->SpecialKeyCombo[i];
            return 1;
        }
    }
    *comboCode = NO_TRICK;
    return 0;
}

/**
 * Put a special trick on a combination, or clear the combination with NO_TRICK.
 *
 * @return Whether the trick was placed: it must not be on another combination,
 *         and a slot must be free.
 */
Sint32 Career_AssignSpecialTrick(STrickConfig *pConfig, Sint32 comboCode, Sint32 trickNum)
{
    Uint8 old;
    Sint32 i;

    if (trickNum == NO_TRICK)
    {
        for (i = 0; i < NUMSPECIALS; i++)
        {
            if (pConfig->SpecialKeyCombo[i] == comboCode)
            {
                pConfig->SpecialTricks[i] = NO_TRICK;
                pConfig->SpecialKeyCombo[i] = NO_TRICK;
                return 1;
            }
        }
        return 1;
    }

    for (i = 0; i < NUMSPECIALS; i++)
    {
        if (pConfig->SpecialKeyCombo[i] == comboCode)
        {
            pConfig->SpecialTricks[i] = NO_TRICK;
            pConfig->SpecialKeyCombo[i] = NO_TRICK;
        }
    }
    if (Career_SpecialTrickAssigned(pConfig, trickNum, &old)) return 0;
    for (i = 0; i < NUMSPECIALS; i++)
    {
        if (pConfig->SpecialTricks[i] == NO_TRICK)
        {
            pConfig->SpecialTricks[i] = trickNum;
            pConfig->SpecialKeyCombo[i] = comboCode;
            return 1;
        }
    }
    return 0;
}

/**
 * Count a skater's gold medals.
 */
Sint32 Career_CountGoldMedals(SCharacterProgress *progress)
{
    Sint32 count = 0;

    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition && (progress->GoalMask[i] & GOLD_MEDAL_MASK)) count++;
    }
    return count;
}

/**
 * Count the competitions in which a skater won gold, silver or bronze.
 */
Sint32 Career_CountAllMedals(SCharacterProgress *progress)
{
    Sint32 count = 0;

    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition && ((progress->GoalMask[i] & GOLD_MEDAL_MASK) || (progress->GoalMask[i] & SILVER_MEDAL_MASK) || (progress->GoalMask[i] & BRONZE_MEDAL_MASK)))
        {
            count++;
        }
    }
    return count;
}

/**
 * After loading a career, start a new one if it is from another version;
 * otherwise choose the skaters it was saved with, as far as they are available.
 */
void Career_PostLoad(void)
{
    if (GCareer.Version != CareerVersion)
    {
        Career_Init();
        return;
    }

    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        if (Stats[GCareer.LastSkater[i]].Available)
        {
            FrontEnd2_SkaterManager.SetSkaterID(i, GCareer.LastSkater[i]);
            FrontEnd2_SkaterManager.SetCostumeID(i, GCareer.LastCostume[i], 1);
        }
        else
        {
            FrontEnd2_SkaterManager.SetSkaterID(i, 0);
            FrontEnd2_SkaterManager.SetCostumeID(i, 0, 1);
        }
    }
    Options_GetPreferences();
    Career_ApplyCheats();
    FrontEnd2_FirstCareerEver = 0;
}

/**
 * Store the chosen skaters, costumes and settings before saving.
 */
void Career_PreSave(void)
{
    Options_SetPreferences();
    GCareer.LastSkater[0] = Get_Selected_Skater(0);
    GCareer.LastSkater[1] = Get_Selected_Skater(1);
    GCareer.LastCostume[0] = FrontEnd2_SkaterManager.GetCostumeID(0);
    GCareer.LastCostume[1] = FrontEnd2_SkaterManager.GetCostumeID(1);
}

/**
 * Test whether a skater finished the whole career: 50 goals, three gold medals
 * and every cash icon of the competitions.
 */
bool Career_GameCleared(Sint32 skater)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(skater);

    if (progress->NumTapes == CareerGoalCount && progress->NumGold == NUMCOMPETITIONS && (progress->GoalMask[LEVEL_MARSEILLE] & CareerLevelFinishedMask) &&
        (progress->GoalMask[LEVEL_SKATESTREET] & CareerLevelFinishedMask) && (progress->GoalMask[LEVEL_BULLRING] & CareerLevelFinishedMask))
        return true;
    return false;
}

/**
 * Give a skater every goal, medal and cash icon of the eight career levels.
 */
void Career_ClearGame(Sint32 skater)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(skater);

    progress->CareerEarnings = ClearedGameEarnings;
    progress->Cash = ClearedGameCash;
    progress->NumTapes = CareerGoalCount;
    progress->NumGold = NUMCOMPETITIONS;
    for (Sint32 i = 0; i < LEVEL_CHOPPER_DROP; i++)
    {
        progress->MoneyMask[i][0] = ~0;
        progress->Medals[i] = 0xFF;
        if (Levels[i].isCompetition)
            progress->GoalMask[i] = CareerLevelFinishedMask | ANY_MEDAL_MASK;
        else
            progress->GoalMask[i] = (1 << NUMLEVELGOALS) - 1;
    }
    Career_StartHighestOpenLevel = Career_HighestOpenLevel(GAME_CAREER);
    if (skater == TonyHawk) progress->NumBronze |= CareerMcSqueebMovieBit;
}

/**
 * Finish the career of every skater.
 */
void Career_ClearGameWithEveryone(void)
{
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
        Career_ClearGame(i);
}

/**
 * Unlock a cheat, noting the first skater of the group whose career did it.
 * The first three cheats add a skater.
 */
void Career_UnlockCheat(Sint32 cheat, Sint32 skater)
{
    GCareer.Options.Cheats[cheat].Unlocked = 1;
    if (Stats[skater].Flags & SKATER_CUSTOM)
    {
        while (Stats[skater - 1].Flags & SKATER_CUSTOM)
            skater--;
    }
    GCareer.Options.Cheats[cheat].Skater = skater;

    switch (cheat)
    {
    case CHEAT_MCSQUEEB: Career_UnlockCharacter(SKATER_MCSQUEEB); break;
    case CHEAT_SPIDERMAN: Career_UnlockCharacter(SKATER_BLOODLESS); break;
    case CHEAT_OFFICER_DICK: Career_UnlockCharacter(SKATER_OFFICER_DICK); break;
    }
}

/**
 * Test whether a cheat is unlocked.
 */
Sint32 Career_CheatUnlocked(Sint32 cheat)
{
    return GCareer.Options.Cheats[cheat].Unlocked != 0;
}

/**
 * Return what a cheat is set to.
 */
Uint8 Career_CheatAmount(Sint32 cheat)
{
    return GCareer.Options.Cheats[cheat].Active;
}

/**
 * Return the skater whose career unlocked a cheat.
 */
Uint8 Career_CheatSkater(Sint32 cheat)
{
    return GCareer.Options.Cheats[cheat].Skater;
}

/**
 * Test whether a cheat is turned on.
 */
Uint8 Career_GetCheat(Sint32 cheat)
{
    return GCareer.Options.Cheats[cheat].Active;
}

/**
 * Turn a cheat on or off. The kid and big-head cheats exclude each other, and
 * during play they change the skaters' bodies at once.
 *
 * @param playing Whether a level is being played.
 */
void Career_SetCheat(Sint32 cheat, Uint8 active, Sint32 playing)
{
    Uint8 old = GCareer.Options.Cheats[cheat].Active;

    GCareer.Options.Cheats[cheat].Active = active;
    if (active == old) return;

    if (active)
    {
        switch (cheat)
        {
        case CHEAT_SKIP_TO_RESTART: break;
        case CHEAT_KID:
            if (Career_GetCheat(CHEAT_BIG_HEAD)) Career_SetCheat(CHEAT_BIG_HEAD, 0, playing);
            Cheat_Kids = 1;
            if (playing)
            {
                for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
                {
                    if (GSkater[i] && !(Stats[GSkater[i]->mSkaterType].Flags & SKATER_BLOODLESS))
                    {
                        GSkater[i]->mScale.Set(KidScale, KidScale, KidScale);
                        GSkater[i]->Fatten(CareerBuildWeight, 0, KidBuild);
                    }
                }
            }
            break;
        case CHEAT_STUD: Cheat_StatsOverride = FullStatsOverride; break;
        case CHEAT_DISCO:
            Cheat_Disco = 1;
            if (playing) Trickob_Disco();
            break;
        case CHEAT_LEVEL_FLIP: Cheat_FlipScreen = 1; break;
        case CHEAT_BIG_HEAD:
            if (Career_GetCheat(CHEAT_KID)) Career_SetCheat(CHEAT_KID, 0, playing);
            if (playing)
            {
                for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
                {
                    if (GSkater[i]) GSkater[i]->Fatten(CareerBuildWeight, 0, BigHeadBuild);
                }
            }
            break;
        }
    }
    else
    {
        switch (cheat)
        {
        case CHEAT_SKIP_TO_RESTART: Cheat_RestartSkip = 0; break;
        case CHEAT_KID:
            Cheat_Kids = 0;
            if (playing)
            {
                for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
                {
                    if (GSkater[i])
                    {
                        GSkater[i]->mScale.Set(ONE, ONE, ONE);
                        GSkater[i]->Fatten(CareerBuildWeight, 1, KidBuild);
                    }
                }
            }
            break;
        case CHEAT_STUD: Cheat_StatsOverride = 0; break;
        case CHEAT_WIREFRAME: M3d_WireframeMode = WIREFRAME_NONE; break;
        case CHEAT_DISCO: Cheat_Disco = 0; break;
        case CHEAT_LEVEL_FLIP: Cheat_FlipScreen = 0; break;
        case CHEAT_BIG_HEAD:
            if (playing)
            {
                for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
                {
                    if (GSkater[i]) GSkater[i]->Fatten(CareerBuildWeight, 1, BigHeadBuild);
                }
            }
            break;
        }
    }
}

/**
 * Turn a cheat on if it is off, and off if it is on.
 */
void Career_ToggleCheat(Sint32 cheat, Sint32 playing)
{
    Career_SetCheat(cheat, Career_CheatAmount(cheat) == 0, playing);
}

/**
 * Return the cheat that finishing the career unlocks. Some skaters have their
 * own; Hawk has the first and the built skaters the second, and the others
 * unlock the next one in the list.
 */
Sint32 Career_NewCheat(void)
{
    Uint32 flags = Stats[UnlockingSkater].Flags;
    Sint32 cheat;

    if (flags & SKATER_OFFICER_DICK)
        cheat = CHEAT_MOON_PHYSICS;
    else if (flags & SKATER_PRIVATE_CARRERA)
        cheat = CHEAT_DISCO;
    else if (flags & SKATER_BLOODLESS)
        cheat = CHEAT_LEVEL_FLIP;
    else if (UnlockingSkater == TonyHawk)
        cheat = CHEAT_MCSQUEEB;
    else if (flags & SKATER_CUSTOM)
        cheat = CHEAT_SPIDERMAN;
    else
    {
        cheat = CHEAT_OFFICER_DICK;
        while (Career_CheatUnlocked(cheat))
            cheat++;
    }
    return cheat;
}

/**
 * Count the unlocked cheats.
 */
Sint32 Career_CountUnlockedCheats(void)
{
    Sint32 count = 0;

    for (Sint32 i = 0; i < CheatCount; i++)
    {
        if (Career_CheatUnlocked(i)) count++;
    }
    return count;
}

/**
 * Return the name of a cheat. The kind is looked up but not used.
 */
char *Career_CheatName(Sint32 cheat)
{
    Career_CheatType(cheat);
    switch (cheat)
    {
    case CHEAT_PERFECT_BALANCE: return GameText.pPerfectBalance;
    case CHEAT_ALWAYS_SPECIAL: return GameText.pAlwaysSpecial;
    case CHEAT_STUD: return GameText.pStudCheat;
    case CHEAT_WEIGHT: return GameText.pWeightCheat;
    case CHEAT_SKIP_TO_RESTART: return GameText.pSkipToRestart;
    case CHEAT_WIREFRAME: return GameText.pWireframe;
    case CHEAT_SLOW_NIC: return GameText.pSlowNic;
    case CHEAT_BIG_HEAD: return GameText.pBigHead;
    case CHEAT_KID: return GameText.pKidMode;
    case CHEAT_SIM: return GameText.pSimMode;
    case CHEAT_SMOOTH: return GameText.pSmooth;
    case CHEAT_MOON_PHYSICS: return GameText.pMoonPhysics;
    case CHEAT_DISCO: return GameText.pDiscoMode;
    case CHEAT_LEVEL_FLIP: return GameText.pLevelFlip;
    case CHEAT_MCSQUEEB: return GameText.pMcSqueeb;
    case CHEAT_SPIDERMAN: return GameText.pSpiderMan;
    case CHEAT_OFFICER_DICK: return GameText.pOfficerDick;
    }
    return "?";
}

/**
 * Return how a cheat is used.
 */
Sint32 Career_CheatType(Sint32 cheat)
{
    switch (cheat)
    {
    case CHEAT_WEIGHT: return CHEAT_KIND_AMOUNT;
    case CHEAT_MCSQUEEB:
    case CHEAT_SPIDERMAN:
    case CHEAT_OFFICER_DICK: return CHEAT_KIND_SKATER;
    }
    return CHEAT_KIND_SWITCH;
}

/**
 * Make the skaters with one of these flags available, and unlock their third and
 * fourth costumes.
 */
void Career_UnlockCharacter(Sint32 flags)
{
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (Stats[i].Flags & flags)
        {
            Stats[i].Available = 1;
            Stats[i].Flags &= ~SKATER_COSTUME3_LOCKED;
            Stats[i].Flags &= ~SKATER_COSTUME4_LOCKED;
        }
    }
}

/**
 * Test whether the first skater with one of these flags is available. For
 * McSqueeb, a costume of a skater who always is, it depends on the costume.
 */
Sint32 Career_CharacterIsUnlocked(Sint32 flags)
{
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (flags & SKATER_MCSQUEEB)
        {
            if (Stats[i].Flags & flags) return !(Stats[i].Flags & SKATER_COSTUME3_LOCKED);
        }
        else if (Stats[i].Flags & flags)
        {
            return Stats[i].Available != 0;
        }
    }
    return 0;
}

/**
 * Make the skaters of the unlocked cheats available.
 */
void Career_ApplyCheats(void)
{
    if (Career_CheatUnlocked(CHEAT_MCSQUEEB)) Career_UnlockCharacter(SKATER_MCSQUEEB);
    if (Career_CheatUnlocked(CHEAT_SPIDERMAN)) Career_UnlockCharacter(SKATER_BLOODLESS);
    if (Career_CheatUnlocked(CHEAT_OFFICER_DICK)) Career_UnlockCharacter(SKATER_OFFICER_DICK);
    if (GCareer.Unlocked & UNLOCKED_SKATER) Career_UnlockCharacter(SKATER_PRIVATE_CARRERA);
}

/**
 * Start a skater's career: no progress, the skater's own skills with the points
 * added by the player, the first board and the starting tricks.
 */
void Career_InitProgress(Sint32 skater, TrickDatabase *tricks)
{
    SCharacterProgress *progress = Career_GetCharacterProgress(skater);

    ClearBytes(progress, sizeof(SCharacterProgress));

    for (Sint32 i = 0; i < NUMSTATS; i++)
    {
        progress->Stats[i] = Stats[skater].Ability[i];
        if (Stats[skater].Flags & SKATER_CUSTOM)
        {
            progress->Stats[i] += GCareer.CustomSkaterInfo[GetCustomSkaterSlotIndex(skater)].AddedSkill[i];
        }
    }
    if (Stats[skater].Flags & SKATER_CUSTOM)
        progress->PurchasedDecks = CareerAllBoards;
    else
        progress->PurchasedDecks = 1;
    tricks->PurchaseDefaultTricks(skater, 0);
    tricks->AssignDefaultTricks(skater, 0);
}

/**
 * Keep the trick settings of a built skater.
 */
void Career_KeepTricks(Sint32 slot)
{
    Mem_CopyBytes(&GCareer.SavedTricks[slot].Tricks, &Career_GetCharacterProgress(GetCustomSkaterIndex(slot))->Tricks, sizeof(STrickConfig));
}

/**
 * Bring back the kept trick settings of a built skater.
 */
void Career_RestoreSnapShot(Sint32 slot)
{
    if (GCareer.CustomSkaterInfo[slot].IsBuilt)
    {
        Mem_CopyBytes(&Career_GetCharacterProgress(GetCustomSkaterIndex(slot))->Tricks, &GCareer.SavedTricks[slot].Tricks, sizeof(STrickConfig));
    }
}
