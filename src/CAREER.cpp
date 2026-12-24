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

/** Counts, codes and volume conversions used by the career and option code. */
enum CareerConstant
{
    CareerSkaterCount = 14,
    CareerMedalSlotCount = 9,
    CareerHighScoreLevelCount = 16,
    CareerScoresPerLevel = 8,
    CareerRandomSkaterCount = 13,
    CareerPadCount = 2,
    CareerControllerFunctionCount = 4,
    CareerGoalLevelCount = 8,
    CareerHorseWordUsedLength = 11,
    CareerRandomMedalNone = 0,
    CareerRandomMedalGold = 1,
    CareerRandomMedalSilver = 2,
    CareerRandomMedalBronze = 3,
    CareerControllerTriangle = 0,
    CareerControllerSquare = 1,
    CareerControllerCircle = 2,
    CareerControllerX = 3,
    CareerVersion = 0x60299,
    CareerDefaultSfxVolume = MaxSavedVolume,
    CareerDefaultMusicVolume = MaxSavedVolume / 2,
    CareerDefaultSfxLevel =
        CareerDefaultSfxVolume * CareerSfxLevelPerVolume,
    CareerDefaultMusicLevel =
        CareerDefaultMusicVolume * CareerMusicLevelPerVolume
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

// Functions

/**
 * Fill every skater's career earnings, cash and medals with random test values.
 */
void Career_Test(void)
{
    Sint32 i;
    Sint32 j;

    for (i = 0; i < CareerSkaterCount; i++)
    {
        GCareer.CharacterProgress[i].CareerEarnings = Rnd(400) * 1000;
        GCareer.CharacterProgress[i].Cash =
            (GCareer.CharacterProgress[i].CareerEarnings * Rnd(100)) / 100;
        for (j = 0; j < CareerMedalSlotCount; j++)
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
 * stepping down by 5000 to the level's HiScore. The career then receives
 * random test progress, the load flags are cleared and the current option
 * preferences are applied.
 */
void Career_Init(void)
{
    // Not used.
    static char first_game = 1;
    char *p;
    char **pHighScore;
    Sint32 HighScoreCount;
    Sint32 Level;
    Sint32 Score;

    {
        Sint32 i;

        p = (char *)&GCareer;
        for (i = 0; i < sizeof(GCareer); ++i)
        {
            *p = 0;
            ++p;
        }
    }

    GCareer.Version = CareerVersion;
    pHighScore = DefaultHighScoreInitials;
    HighScoreCount = 0;
    while (*pHighScore != 0)
    {
        ++pHighScore;
        ++HighScoreCount;
    }

    // The demo initializes 16 score tables but has only ten levels.
    // It keeps stepping through PSX memory at the same offset. The last
    // six base scores come from FileType and SLOT_DIR in the card data.
    const unsigned long firstScoreAddress =
        (unsigned long)&Levels[0].HiScore;
    for (Level = 0; Level < CareerHighScoreLevelCount; Level++)
    {
        for (Score = 0; Score < CareerScoresPerLevel; Score++)
        {
            pHighScore = DefaultHighScoreInitials + Rnd(HighScoreCount);
            GCareer.HighScore[Level][Score].Name[0] = (*pHighScore)[0];
            GCareer.HighScore[Level][Score].Name[1] = (*pHighScore)[1];
            GCareer.HighScore[Level][Score].Name[2] = (*pHighScore)[2];
            const unsigned long scoreAddress =
                firstScoreAddress + Level * sizeof(SLevel);
            GCareer.HighScore[Level][Score].Score =
                *(const Sint32 *)scoreAddress +
                (CareerScoresPerLevel - 1 - Score) * 5000;
            GCareer.HighScore[Level][Score].Skater =
                Rnd(CareerRandomSkaterCount);
        }
    }

    Career_Test();
    {
        Sint32 i = 0;

        GHasCareerLoaded = 0;
        GLoadedCareerIsSaved = 0;
        do
        {
            GCareer.LastTrucks[i] = 1;
            ++i;
        } while (i < CareerPadCount);
    }
    Options_SetPreferences();
}

/**
 * Copy current preferences into the career save and refresh derived values.
 */
void Options_SetPreferences(void)
{
    Sint32 padNum = 0;
    Sint32 i;

    GCareer.Options.SFXVolume = GPreferences.Options.SFXVolume;
    GCareer.Options.MusicVolume = GPreferences.Options.MusicVolume;
    GCareer.Options.TrickTipsEnabled = GPreferences.Options.TrickTipsEnabled;
    GCareer.Options.ScoreDisplayEnabled = GPreferences.Options.ScoreDisplayEnabled;
    do
    {
        GCareer.Options.AutoKickEnabled[padNum] =
            GPreferences.Options.AutoKickEnabled[padNum];
        GCareer.Options.VibrationEnabled[padNum] =
            GPreferences.Options.VibrationEnabled[padNum];
        GCareer.Options.ControllerFunction[padNum][0] =
            GPreferences.Options.ControllerFunction[padNum][0];
        GCareer.Options.ControllerFunction[padNum][1] =
            GPreferences.Options.ControllerFunction[padNum][1];
        GCareer.Options.ControllerFunction[padNum][2] =
            GPreferences.Options.ControllerFunction[padNum][2];
        GCareer.Options.ControllerFunction[padNum][3] =
            GPreferences.Options.ControllerFunction[padNum][3];
        ++padNum;
    } while (padNum < CareerPadCount);
    SFXLEVEL = GCareer.Options.SFXVolume * CareerSfxLevelPerVolume;
    XALEVEL = GCareer.Options.MusicVolume * CareerMusicLevelPerVolume;
    sprintf(GCareer.Options.HorseWord, GPreferences.Options.HorseWord);
    GCareer.Options.HorseLen = GPreferences.Options.HorseLen;
    for (i = GPreferences.Options.HorseLen;
         i < CareerHorseWordUsedLength; ++i)
    {
        GCareer.Options.HorseWord[i] = '\0';
    }
    sprintf(GCareer.Options.LastHighScoreInitials,
            GPreferences.Options.LastHighScoreInitials);
    Options_RemapControllers();
}

/**
 * Remap controller button pointers from the saved function table.
 */
void Options_RemapControllers(void)
{
    for (Sint32 padNum = 0; padNum < CareerPadCount; padNum++)
    {
        // The four face buttons are consecutive SButton members at the
        // start of SControl. Index their bytes inside this controller.
        Uint8 *buttons = (Uint8 *)&Pad[padNum];
        const Sint32 *mapping = GCareer.Options.ControllerFunction[padNum];

        for (Sint32 i = 0; i < CareerControllerFunctionCount; i++)
        {
            const Sint32 action = mapping[i];
            SButton *button =
                (SButton *)(buttons + i * sizeof(SButton));

            switch (action)
            {
            case CareerControllerTriangle:
                Pad[padNum].pTriangle = button;
                break;
            case CareerControllerSquare:
                Pad[padNum].pSquare = button;
                break;
            case CareerControllerCircle:
                Pad[padNum].pCircle = button;
                break;
            case CareerControllerX:
                Pad[padNum].pX = button;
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
    Sint32 padNum = 0;

    GPreferences.Options.SFXVolume = CareerDefaultSfxVolume;
    SFXLEVEL = CareerDefaultSfxLevel;
    GPreferences.Options.MusicVolume = CareerDefaultMusicVolume;
    XALEVEL = CareerDefaultMusicLevel;
    GPreferences.Options.TrickTipsEnabled = 1;
    GPreferences.Options.ScoreDisplayEnabled = 1;

    do
    {
        GPreferences.Options.AutoKickEnabled[padNum] = 1;
        GPreferences.Options.VibrationEnabled[padNum] = 1;
        GPreferences.Options.ControllerFunction[padNum][0] =
            CareerControllerTriangle;
        GPreferences.Options.ControllerFunction[padNum][1] =
            CareerControllerSquare;
        GPreferences.Options.ControllerFunction[padNum][2] =
            CareerControllerCircle;
        GPreferences.Options.ControllerFunction[padNum][3] =
            CareerControllerX;
        padNum += 1;
    } while (padNum < CareerPadCount);
    {
        sprintf(GPreferences.Options.HorseWord, "HORSE");
        GPreferences.Options.HorseLen = 5;
        sprintf(GPreferences.Options.LastHighScoreInitials, "AAA");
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
    return (GCareer.CharacterProgress[GSkater[0]->mSkaterType]
                .GoalMask[GLevel] >> Goal) & 1;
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
    Sint32 j = 0;

    GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[Level] |=
        1 << Goal;
    do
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
        ++j;
    } while (j < CareerGoalLevelCount);
    GCareer.CharacterProgress[GSkater[0]->mSkaterType].NumTapes = t;
    ++GSkater[0]->mSessionTapes;
}

/**
 * Award a medal to the current skater, then recount their gold, silver and bronze medals.
 *
 * @param Level  Level slot to mark with the medal bit.
 * @param medal Medal bit index to award.
 */
void Career_GiveMedal(Sint32 Level, EMedalType medal)
{
    Sint32 g = 0;
    Sint32 s = 0;
    Sint32 b = 0;
    Sint32 j = 0;

    GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[Level] |=
        1 << medal;
    do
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
        ++j;
    } while (j < CareerGoalLevelCount);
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
        if ((GCareer.CharacterProgress[GSkater[0]->mSkaterType]
                 .GoalMask[GLevel] >> i) & 1)
        {
            ++t;
        }
    }
    return t;
}
