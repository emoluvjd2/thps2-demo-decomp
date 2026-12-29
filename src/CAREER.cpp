// Career progression, persistent preferences, and controller remapping.

#include "TYPES.h"
#include "globals.h"
#include "CAREER.h"
#include "STATS.h"
#include "PAD.h"
#include "UTILS.h"
#include <STDIO.H>

// The career save (GCareer) and the skaters whose progress it records.
#include "MAIN.h"
#include "GSKATER_STATE.h"
#include "CBRUCE.h"

/** Counts, codes, version and default volumes of the career and option code. */
enum CareerConstant
{
    CareerRandomSkaterCount = 13,
    CareerGoalLevelCount = 8,
    CareerHorseWordUsedLength = MAX_HORSE_LETTERS + 1,
    /** Points between two entries of a default high-score table. */
    CareerScoreStep = 5000,
    CareerRandomMedalNone = 0,
    CareerRandomMedalGold = 1,
    CareerRandomMedalSilver = 2,
    CareerRandomMedalBronze = 3,
    CareerVersion = 0x60299,
    CareerDefaultSfxVolume = MaxSavedVolume,
    CareerDefaultMusicVolume = MaxSavedVolume / 2,
    CareerDefaultSfxLevel = CareerDefaultSfxVolume * CareerSfxLevelPerVolume,
    CareerDefaultMusicLevel = CareerDefaultMusicVolume * CareerMusicLevelPerVolume
};

/** Functions of the four buttons, each named after the button that has it at first. */
enum
{
    TRI_FUNCTION = 0,
    SQUARE_FUNCTION = 1,
    CIRCLE_FUNCTION = 2,
    X_FUNCTION = 3,
    NUMFUNCTIONS = 4
};

/**
 * Initials used to seed each level's default high-score table.
 *
 * The list ends with a null entry; the last two initials repeat earlier ones.
 */
char *DefaultHighScoreInitials[25] = {
    "RJM", "RAD", "JKU", "JRK", "DRS", "MIK", "SIL", "SMP",
    "JOW", "DMT", "NIC", "NAH", "CJR", "AJC", "KEN", "JJJ",
    "CCT", "TVO", "CAB", "DWP", "GAJ", "JAF", "DWP", "TVO",
    0
};

/** Persistent option values mirrored into each career save. */
GamePreferences GPreferences = {};

// Prototypes
void Options_SetPreferences(void);
void Options_RemapControllers(void);

/**
 * Give every skater random earnings, a random share of them as cash, and random
 * medals, to test the career.
 */
void Career_Test(void)
{
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        GCareer.CharacterProgress[i].CareerEarnings = Rnd(400) * 1000;
        GCareer.CharacterProgress[i].Cash =
            (GCareer.CharacterProgress[i].CareerEarnings * Rnd(100)) / 100;
        for (Sint32 j = 0; j < CareerMedalSlotCount; j++)
        {
            switch (Rnd(4))
            {
            case CareerRandomMedalNone:
                GCareer.CharacterProgress[i].Medals[j] = MEDAL_NONE;
                break;
            case CareerRandomMedalGold:
                GCareer.CharacterProgress[i].Medals[j] = MEDAL_GOLD;
                break;
            case CareerRandomMedalSilver:
                GCareer.CharacterProgress[i].Medals[j] = MEDAL_SILVER;
                break;
            case CareerRandomMedalBronze:
                GCareer.CharacterProgress[i].Medals[j] = MEDAL_BRONZE;
                break;
            }
        }
    }
}

/**
 * Clear the career save and fill in its default high scores and settings.
 *
 * Each level's high scores get random initials and skaters, with scores
 * stepping down by CareerScoreStep to the level's HiScore. The career then receives
 * random test progress, the load flags are cleared and the current option
 * preferences are applied.
 */
void Career_Init(void)
{
    // Nothing reads this switch.
    static char first_game = 1;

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

    // A mistake: there are sixteen score tables but only ten levels, so the last
    // six take their lowest score from what follows the list of levels.
    for (Sint32 Level = 0; Level < HighScoreLevelCount; Level++)
    {
        for (Sint32 Score = 0; Score < NUMHIGHSCORES; Score++)
        {
            pHighScore = DefaultHighScoreInitials + Rnd(HighScoreCount);
            GCareer.HighScore[Level][Score].Name[0] = (*pHighScore)[0];
            GCareer.HighScore[Level][Score].Name[1] = (*pHighScore)[1];
            GCareer.HighScore[Level][Score].Name[2] = (*pHighScore)[2];
            GCareer.HighScore[Level][Score].Score =
                Levels[Level].HiScore + (NUMHIGHSCORES - 1 - Score) * CareerScoreStep;
            GCareer.HighScore[Level][Score].Skater = Rnd(CareerRandomSkaterCount);
        }
    }

    Career_Test();
    GHasCareerLoaded = 0;
    GLoadedCareerIsSaved = 0;
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
        GCareer.LastTrucks[i] = 1;
    Options_SetPreferences();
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
        GCareer.Options.ControllerFunction[padNum][0] =
            GPreferences.Options.ControllerFunction[padNum][0];
        GCareer.Options.ControllerFunction[padNum][1] =
            GPreferences.Options.ControllerFunction[padNum][1];
        GCareer.Options.ControllerFunction[padNum][2] =
            GPreferences.Options.ControllerFunction[padNum][2];
        GCareer.Options.ControllerFunction[padNum][3] =
            GPreferences.Options.ControllerFunction[padNum][3];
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
            case TRI_FUNCTION:
                Pad[padNum].pTriangle = &button[i];
                break;
            case SQUARE_FUNCTION:
                Pad[padNum].pSquare = &button[i];
                break;
            case CIRCLE_FUNCTION:
                Pad[padNum].pCircle = &button[i];
                break;
            case X_FUNCTION:
                Pad[padNum].pX = &button[i];
                break;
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
    return (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[GLevel] >> Goal) & 1;
}

/**
 * Award a goal tape to the current skater, recount their tapes and add one to
 * the session's tape count.
 *
 * Only the five ordinary goals of the non-competition levels among the first
 * eight are counted.
 *
 * @param Level  Level whose goal mask is updated.
 * @param Goal  Goal bit to award within that level.
 */
void Career_GiveTape(Sint32 Level, Sint32 Goal)
{
    Sint32 t = 0;

    GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[Level] |= 1 << Goal;
    for (Sint32 j = 0; j < CareerGoalLevelCount; j++)
    {
        for (Sint32 i = 0; i < CareerOrdinaryGoalCount; i++)
        {
            if (Levels[j].isCompetition == 0 &&
                ((GCareer.CharacterProgress[GSkater[0]->mSkaterType]
                      .GoalMask[j] >> i) & 1))
            {
                ++t;
            }
        }
    }
    GCareer.CharacterProgress[GSkater[0]->mSkaterType].NumTapes = t;
    ++GSkater[0]->mSessionTapes;
}

/**
 * Award a medal to the current skater, then recount their gold, silver and bronze medals.
 *
 * A mistake: the levels with a competition, which have the medals, are left out of
 * the count.
 *
 * @param Level  Level that gets the medal's goal bit.
 * @param medal  Medal to award; its number is that of the bit.
 */
void Career_GiveMedal(Sint32 Level, EMedalType medal)
{
    Sint32 g = 0;
    Sint32 s = 0;
    Sint32 b = 0;

    GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[Level] |= 1 << medal;
    for (Sint32 j = 0; j < CareerGoalLevelCount; j++)
    {
        if (!Levels[j].isCompetition)
        {
            if ((GCareer.CharacterProgress[GSkater[0]->mSkaterType]
                     .GoalMask[j] & (1 << MEDAL_GOLD)) != 0)
            {
                ++g;
            }
            if ((GCareer.CharacterProgress[GSkater[0]->mSkaterType]
                     .GoalMask[j] & (1 << MEDAL_SILVER)) != 0)
            {
                ++s;
            }
            if ((GCareer.CharacterProgress[GSkater[0]->mSkaterType]
                     .GoalMask[j] & (1 << MEDAL_BRONZE)) != 0)
            {
                ++b;
            }
        }
    }
    GCareer.CharacterProgress[GSkater[0]->mSkaterType].NumGold = g;
    GCareer.CharacterProgress[GSkater[0]->mSkaterType].NumSilver = s;
    GCareer.CharacterProgress[GSkater[0]->mSkaterType].NumBronze = b;
}

/**
 * Count the five ordinary goal bits in the current level.
 *
 * @param Level Unused; GLevel selects the level.
 * @return Number of ordinary goals already awarded.
 */
Sint32 Career_LevelTapes(Sint32 Level)
{
    Sint32 t = 0;
    for (Sint32 i = 0; i < CareerOrdinaryGoalCount; i++)
    {
        if ((GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[GLevel] >> i) & 1)
        {
            ++t;
        }
    }
    return t;
}
