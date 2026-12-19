// COMPETITION.cpp -- Competition heats: judging, the results ladder, win/lose and end-game screens, and the marquee.
// Object: COMPETITION.CPP, text 0x800750CC-0x800781E8

#include "globals.h"
#include "CMENU.h"
#include "RFRONT.h"
#include "STATS.h"
#include "GLEVEL.h"
#include "FRONTFLOWSTATE.h"
#include "LOCALTXT.h"
#include "POLYBUFFERSIZE.h"
#include "GAMEFMV.h"
#include "CAREER.h"
#include "CPOWERUP.h"
#include "CPANELDATA.h"
#include "CBRUCE.h"
#include "MAIN.h"
#include "DB.h"
#include "DOUBLEBUFFER.h"
#include "GSKATER_STATE.h"
#include "YESNOMENU.h"
#include "MESS.h"
#include "FRONT.h"
#include "CROWD.h"
#include "PAD.h"
#include "UTILS.h"
#include "SFX.h"
#include "FLASH.h"
#include "MEM.h"
#include <LIBCD.H>
#include <STDIO.H>
#include "COMPETITION.h"
#include "MEDALS.h"

/** Up to three lines of a medal milestone message; a null line is skipped. */
struct SMedalMessage {
    char *Line1;
    char *Line2;
    char *Line3;
};

/**
 * One judge's favoured and disfavoured entrant, with the amounts added to the
 * favoured entrant's scores and taken from the disfavoured one's.
 */
struct CJudge : CClass {
    unsigned char mProPlayer;
    unsigned char mProBias;
    unsigned char mConPlayer;
    unsigned char mConBias;
};

/** Owns the competition entrants, judge results, medal state, and marquee. */
struct CCompetition : CClass {
    unsigned char mCompetitorList[10];
    unsigned int mJudgeTimer;
    unsigned int mLadderTimer;
    bool mWinLoseCheer;
    unsigned char mLastLadderEntry;
    bool mJudgeFullyDisplayed;
    bool mLadderFullyDisplayed;
    struct CJudge mJudges[5];
    short mJudgesScore[5];
    unsigned char mHighScore;
    unsigned char mLowScore;
    unsigned char mPlacing[10];
    unsigned char mOrdering[10];
    unsigned short mScore[10][3];
    unsigned short mTotalScore[10];
    unsigned char mCurrentHeat;
    int medal_mask;
    struct CPowerUp *mMedal1;
    struct CPowerUp *mMedal2;
    struct CPowerUp *mMedal3;
    char *mMarqueeText;
    char mMarqueeTextBuf[75];
    unsigned int mMarqueeTimer;
    int our_skater_num;
    bool mFading;

    /** Start with no medal power-ups created. */
    CCompetition()
    {
        mMedal1 = 0;
        mMedal2 = 0;
        mMedal3 = 0;
    }

    /** Return whether the first medal power-up has been created. */
    bool GotMedal();
};

// Globals

/** Messages displayed for the first, second, and all-medal milestones. */
SMedalMessage MedalMessage[3] = {
        {
            0,
            "Congratulations!",
            "Next stop, the DOWNTOWN level.",
        },
        {
            0,
            "Congratulations!",
            "Next stop, SAN FRANCISCO.",
        },
        {
            "Congratulations! You've earned",
            "a medal in every competition.",
            "Now sit back and enjoy the show...",
        },
    };

/** Global competition state. */
CCompetition theCompetition;

/*
 * Heat scores (in tenths of a point) associated with each finishing place;
 * Competition_Init selects the set for the current level.
 */
Uint16 HOLYCOW_PLACE = 975;
Uint16 FIRST_PLACE = 920;
Uint16 SECOND_PLACE = 870;
Uint16 THIRD_PLACE = 820;
Uint16 LAST_PLACE = 520;

/** Prepare the level, city and heat for the scrolling marquee. */
static inline void CompetitionFormatMarquee(CCompetition &competition)
{
    competition.mMarqueeTimer = 0;
    competition.mMarqueeText = 0;
    sprintf(competition.mMarqueeTextBuf,
            "%s %s - HEAT %d",
            Levels[GLevel].pLevelName,
            Levels[GLevel].pCityName,
            competition.mCurrentHeat + 1);
    competition.mMarqueeText = competition.mMarqueeTextBuf;
}

/** Show the five-line message for winning every gold medal. */
static inline void CompetitionDrawAllGolds()
{
    Mess_DrawText(
        256, 40, "You scored all golds!",
        0, 0, 256, 0);
    Mess_DrawText(
        256, 60, "Your are the top pro skater.",
        0, 0, 256, 0);
    Mess_DrawText(
        256, 80, "Congratulations!",
        0, 0, 256, 0);
    Mess_DrawText(
        256, 180, "Watch this, then get off your",
        0, 0, 256, 0);
    Mess_DrawText(
        256, 200, "couch and go skate!",
        0, 0, 256, 0);
}

/** Show the third-medal message when at least one medal was not gold. */
static inline void CompetitionDrawThirdMedal()
{
    Mess_DrawText(
        256, 40, "Your third medal.. Good going!",
        0, 0, 256, 0);
    Mess_DrawText(
        256, 60, "You just might become",
        0, 0, 256, 0);
    Mess_DrawText(
        256, 80, "an average skater.",
        0, 0, 256, 0);
    Mess_DrawText(
        256, 180, "pro skaters get all golds...",
        0, 0, 256, 0);
}

/** Caption for the player's medal or a finish outside the podium. */
static inline const char *CompetitionResultCaption(EMedalType medal)
{
    switch (medal)
    {
    case MEDAL_GOLD:
        return "You win the Gold!";
    case MEDAL_SILVER:
        return "You win the Silver!";
    case MEDAL_BRONZE:
        return "You win the Bronze!";
    default:
        return "You lose!";
    }
}

/** Show podium names with their rank or a numeric finish below the podium. */
static inline const char *CompetitionPlaceFormat(EMedalType medal)
{
    if (medal == MEDAL_GOLD)
        return "%s: 1st place";
    if (medal == MEDAL_SILVER)
        return "%s: 2nd place";
    if (medal == MEDAL_BRONZE)
        return "%s: 3rd place";
    return "%dth";
}

/** Labels and score fields used in the competition standings. */
enum CompetitionLadderField
{
    LADDER_TITLE,
    LADDER_HEAT,
    LADDER_COLUMNS,
    LADDER_NAME,
    LADDER_SCORE,
    LADDER_PENDING
};

/** Text and formats shared by the standings and score displays. */
static inline const char *CompetitionLadderText(CompetitionLadderField field)
{
    switch (field)
    {
    case LADDER_TITLE:
        return "COMPETITION STANDINGS";
    case LADDER_HEAT:
        return "        Heat";
    case LADDER_COLUMNS:
        return "1         2         3           Total";
    case LADDER_NAME:
        return "%s";
    case LADDER_SCORE:
        return "%d.%d";
    default:
        return "-";
    }
}

/** Competition medals are stored in the upper three bits of each goal mask. */
enum {
    GoldMedalMask = 1 << MEDAL_GOLD,
    SilverMedalMask = 1 << MEDAL_SILVER,
    BronzeMedalMask = 1 << MEDAL_BRONZE,
    AnyMedalMask = GoldMedalMask | SilverMedalMask | BronzeMedalMask
};

/**
 * Report whether the player has a medal from each of the three competitions.
 *
 * Address:   0x800750CC
 * Competition_WonGame(void)
 *
 * @return Whether the player has three competition medals.
 */
bool Competition_WonGame(void)
{
    unsigned int medal_count = 0;
    int i = 0;
    do
    {
        if (Levels[i].isCompetition)
        {
            const int skaterType = GSkater[0]->mSkaterType;
            if (GCareer.CharacterProgress[skaterType].GoalMask[i] & AnyMedalMask)
                ++medal_count;
        }
        ++i;
    } while (i < 8);
    return medal_count == 3;
}

/**
 * Report whether the player has a gold medal from each of the three
 * competitions.
 *
 * Address:   0x80075144
 * Competition_WonGameAllGold(void)
 *
 * @return Whether the player has three competition gold medals.
 */
bool Competition_WonGameAllGold(void)
{
    unsigned int medal_count = 0;
    for (int i = 0; i < 8; i++)
    {
        if (Levels[i].isCompetition &&
            (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[i] & GoldMedalMask))
        {
            medal_count++;
        }
    }
    return medal_count == 3;
}

/**
 * Report whether all three heats have been played.
 *
 * Address:   0x800751BC
 * Competition_IsOver(void)
 *
 * @return True once the current heat index has reached 3.
 */
bool Competition_IsOver(void)
{
    return theCompetition.mCurrentHeat >= 3;
}

/**
 * Initialize the competition entrants, judges, scores, and randomized order.
 *
 * Each opponent is given a random preset finishing place, and the player's
 * entrant is left without one.
 *
 * Address:   0x800751D4
 * Competition_Init(void)
 */
void Competition_Init(void)
{
    CCompetition &competition = theCompetition;

    competition.mJudgeTimer = 0;
    competition.mLadderTimer = 0;
    competition.mWinLoseCheer = false;
    competition.mFading = false;
    Utils_InitialRand(Vblanks);

    {
        int i = 0;
        do
        {
            competition.mCompetitorList[i] = i;
            i++;
        } while (i < 10);
    }

    competition.our_skater_num = SelectedSkater;
    if (SelectedSkater == 10)
    {
        competition.our_skater_num = Rnd(10);
        competition.mCompetitorList[competition.our_skater_num] = 10;
    }

    if (GLevel == 8)
    {
        HOLYCOW_PLACE = 975;
        FIRST_PLACE = 935;
        SECOND_PLACE = 910;
        THIRD_PLACE = 860;
        LAST_PLACE = 770;
    }
    else
    {
        HOLYCOW_PLACE = 975;
        FIRST_PLACE = 920;
        SECOND_PLACE = 870;
        THIRD_PLACE = 820;
        LAST_PLACE = 520;
    }

    {
        unsigned char i = 0;
        do
        {
            competition.mJudges[i].mProPlayer = Rnd(10);
            competition.mJudges[i].mConPlayer = Rnd(10);
            competition.mJudges[i].mProBias = Rnd(30);
            competition.mJudges[i].mConBias = Rnd(30);
            i++;
        } while (i < 5);
    }

    {
        unsigned char i = 0;
        do
        {
            unsigned char j = 0;
            do
            {
                competition.mScore[i][j] = 0;
                j++;
            } while (j < 3);

            competition.mTotalScore[i] = 0;
            competition.mOrdering[i] = i;
            i++;
        } while (i < 10);
    }

    competition.mCurrentHeat = 0;

    {
        int i = 0;
        do
        {
            competition.mPlacing[i] = 0xFF;
            i++;
        } while (i < 10);
    }

    {
        int i = 0;
        do
        {
            int j = Rnd(10 - i);
            int k = 0;
            int slot = -1;

            if (j >= 0)
            {
                do
                {
                    slot++;
                    if (competition.mPlacing[slot] == 0xFF)
                    {
                        k++;
                    }
                } while (k <= j);
            }

            competition.mPlacing[slot] = i;
            i++;
        } while (i < 10);
    }

    {
        int i = 0;
        do
        {
            if (competition.mPlacing[i] == 9)
            {
                competition.mPlacing[i] =
                    competition.mPlacing[competition.our_skater_num];
            }
            i++;
        } while (i < 10);
    }
    competition.mPlacing[competition.our_skater_num] = 0xFF;
}

/**
 * Calculate the five judges' scores for the player's completed heat.
 *
 * The scores are worked out when the judge timer is zero; every call then
 * advances the timer. The heat score is the average of the three middle
 * judges.
 *
 * Address:   0x80075470
 * Competition_JudgeLogic(void)
 */
void Competition_JudgeLogic(void)
{
    CCompetition &competition = theCompetition;

    if (competition.mJudgeTimer == 0)
    {
        CBruce *pSkater = GSkater[0];
        unsigned int temp;
        unsigned int score;
        competition.mJudgeFullyDisplayed = 0;
        score = pSkater->mPanelData.mTotalScore;

        {
            int i = 0;
            do
            {
                if (score > Levels[GLevel].GoldScore * 2)
                {
                    temp = ((score - Levels[GLevel].GoldScore * 2) << 12) /
                        (Levels[GLevel].GoldScore * 3);
                    temp = ((1000 - HOLYCOW_PLACE) * temp) >> 12;
                    temp += HOLYCOW_PLACE;
                }
                else if (score > Levels[GLevel].GoldScore)
                {
                    temp = ((score - Levels[GLevel].GoldScore) << 12) /
                        Levels[GLevel].GoldScore;
                    temp = ((HOLYCOW_PLACE - FIRST_PLACE) * temp) >> 12;
                    temp += FIRST_PLACE;
                }
                else if (score > Levels[GLevel].SilverScore)
                {
                    temp = ((score - Levels[GLevel].SilverScore) << 12) /
                        (Levels[GLevel].GoldScore - Levels[GLevel].SilverScore);
                    temp = ((FIRST_PLACE - SECOND_PLACE) * temp) >> 12;
                    temp += SECOND_PLACE;
                }
                else if (score > Levels[GLevel].BronzeScore)
                {
                    temp = ((score - Levels[GLevel].BronzeScore) << 12) /
                        (Levels[GLevel].SilverScore - Levels[GLevel].BronzeScore);
                    temp = ((SECOND_PLACE - THIRD_PLACE) * temp) >> 12;
                    temp += THIRD_PLACE;
                }
                else
                {
                    temp = (score << 12) / Levels[GLevel].BronzeScore;
                    temp = ((THIRD_PLACE - 300) * temp) >> 12;
                    temp += 300;
                }

                competition.mJudgesScore[i] = temp;
                temp = pSkater->mPanelData.mNumBails *
                    (Rnd(15) + 10);
                if (temp > 300)
                    temp = 300;

                if (temp >= competition.mJudgesScore[i])
                    competition.mJudgesScore[i] = 0;
                else
                    competition.mJudgesScore[i] =
                        (short)(competition.mJudgesScore[i] - temp);

                if (competition.mJudgesScore[i] > 8)
                    competition.mJudgesScore[i] -= Rnd(8);

                if (competition.mJudges[i].mProPlayer ==
                    competition.our_skater_num)
                {
                    competition.mJudgesScore[i] +=
                        competition.mJudges[i].mProBias;
                }

                if (competition.mJudges[i].mConPlayer ==
                        competition.our_skater_num &&
                    competition.mJudgesScore[i] >
                        competition.mJudges[i].mConBias)
                {
                    competition.mJudgesScore[i] -=
                        competition.mJudges[i].mConBias;
                }

                if (competition.mJudgesScore[i] < 0)
                    competition.mJudgesScore[i] = 0;
                if (competition.mJudgesScore[i] > 999)
                    competition.mJudgesScore[i] = 999;
                if (score == 0)
                    competition.mJudgesScore[i] = 0;

                i++;
            } while (i < 5);
        }

        competition.mLowScore = 0;
        {
            int i = 0;
            do
            {
                if (competition.mJudgesScore[i] <
                    competition.mJudgesScore[competition.mLowScore])
                {
                    competition.mLowScore = i;
                }
                i++;
            } while (i < 5);
        }

        if (competition.mLowScore == 0)
            competition.mHighScore = 1;
        else
            competition.mHighScore = 0;
        {
            int i = 0;
            do
            {
                if (i != competition.mLowScore &&
                    competition.mJudgesScore[competition.mHighScore] <
                        competition.mJudgesScore[i])
                {
                    competition.mHighScore = i;
                }
                i++;
            } while (i < 5);
        }

        {
            int average_score = 0;
            int i = 0;
            do
            {
                if (i != competition.mLowScore &&
                    i != competition.mHighScore)
                {
                    average_score += competition.mJudgesScore[i];
                }
                i++;
            } while (i < 5);

            average_score = average_score / 3;
            competition.mScore[competition.our_skater_num]
                              [competition.mCurrentHeat] =
                average_score;
        }
    }

    competition.mJudgeTimer++;
}

/**
 * Draw the five judge scores and reveal the averaged heat score once the
 * judge-display timer has completed.
 *
 * Address:   0x800758F0
 * Competition_JudgeDisplay(void)
 */
void Competition_JudgeDisplay(void)
{
    char text_buf[15];
    CCompetition &competition = theCompetition;

    Mess_DeleteAll();
    Mess_SetScale(256);
    Mess_SetTextJustify(0);
    Mess_SetRGB(182, 132, 36, 0);
    sprintf(text_buf, "HEAT %d OVER!",
        competition.mCurrentHeat + 1);
    Mess_DrawText(256, 40, text_buf, 0, 0, 256, 0);
    Mess_DrawText(
        256, 70, "JUDGES SCORES", 0, 0, 256, 0);
    Mess_SetRGB(122, 122, 122, 0);
    Mess_SetTextJustify(1);

    int dimness = 0;
    if (competition.mJudgeTimer > 75)
        dimness = (competition.mJudgeTimer - 75) * 4;
    if (dimness > 100)
        dimness = 100;
    int i = 0;
    do {
        if (competition.mJudgeTimer == (unsigned int)(i * 15 + 1))
            SFX_PlayX(52, 0x2000, 0);
        if ((unsigned int)(i * 15) < competition.mJudgeTimer) {
            short sval = competition.mJudgesScore[i];
            short a = sval / 10;
            short b = sval % 10;
            sprintf(text_buf, "JUDGE %d     %d.%d",
                i + 1, a, b);
        } else {
            sprintf(text_buf, "JUDGE %d", i + 1);
        }
        if (i == competition.mLowScore || i == competition.mHighScore)
        {
            unsigned char dimmed = (unsigned char)(122 - dimness);
            Mess_SetRGB(dimmed, dimmed, dimmed, 0);
        }
        else
        {
            Mess_SetRGB(122, 122, 122, 0);
        }
        Mess_DrawText(
            0x96, i * 0x14 + 0x5A, text_buf, 0, 0, 0x100, 0);
        i++;
    } while (i < 5);

    if (dimness >= 100) {
        if (competition.mJudgeFullyDisplayed == 0)
            SFX_PlayX(51, 0x2000, 0);
        Mess_SetTextJustify(0);
        Mess_SetRGB(182, 132, 36, 0);
        int average_score = 0;
        {
            int i = 0;
            do {
                if (i != competition.mLowScore &&
                    i != competition.mHighScore)
                    average_score += competition.mJudgesScore[i];
                i++;
            } while (i < 5);
        }
        average_score = average_score / 3;
        Mess_SetTextJustify(0);
        sprintf(text_buf, "HEAT %d SCORE - ",
            competition.mCurrentHeat + 1);
        Mess_DrawText(200, 195, text_buf, 0, 0, 256, 0);
        sprintf(text_buf, CompetitionLadderText(LADDER_SCORE),
            average_score / 10, average_score % 10);
        Mess_SetScale(384);
        Mess_DrawText(335, 195, text_buf, 0, 0, 256, 0);
        competition.mJudgeFullyDisplayed = true;
    } else {
        competition.mJudgeFullyDisplayed = 0;
    }
    Mess_SetScale(256);
    Front_PrintCentredPrompt(GameText.pContinue);
}

/**
 * Score the opponents' current heat as the ladder display opens.
 *
 * The scores, which include judge bias, are worked out when the ladder timer
 * is zero; every call advances the timer.
 *
 * Address:   0x80075CD4
 * Competition_LadderLogic(void)
 */
void Competition_LadderLogic(void)
{
    CCompetition &competition = theCompetition;

    if (competition.mLadderTimer == 0)
    {
        competition.mLadderFullyDisplayed = 0;
        unsigned char i = (unsigned char)-1;
        while (++i < 10)
        {
            if (i != competition.our_skater_num)
            {
                unsigned short base;
                if (competition.mPlacing[i] == 0)
                {
                    base = FIRST_PLACE;
                }
                else if (competition.mPlacing[i] == 1)
                {
                    base = SECOND_PLACE;
                }
                else if (competition.mPlacing[i] == 2)
                {
                    base = THIRD_PLACE;
                }
                else
                {
                    base = (unsigned short)(LAST_PLACE +
                        Rnd(THIRD_PLACE - LAST_PLACE));
                }
                base = (unsigned short)(base - Rnd(18));
                unsigned char j = 0;
                do
                {
                    if (i == competition.mJudges[j].mProPlayer)
                        base = (unsigned short)(
                            base + competition.mJudges[j].mProBias);
                    if (i == competition.mJudges[j].mConPlayer)
                        base = (unsigned short)(
                            base - competition.mJudges[j].mConBias);
                    j++;
                } while (j < 5);
                competition.mScore[i][competition.mCurrentHeat] = base;
            }
        }
        competition.mLastLadderEntry = 0;
    }
    competition.mLadderTimer++;
}

/**
 * Draw the three-heat competition standings, revealing and sorting entrants
 * as the ladder timer advances.
 *
 * Address:   0x80075E50
 * Competition_LadderDisplay(void)
 */
void Competition_LadderDisplay(void)
{
    CCompetition &competition = theCompetition;
    unsigned char b;
    unsigned char a;
    unsigned char i;
    char text_buf[45];

    Mess_DeleteAll();
    Mess_SetScale(256);
    Mess_SetTextJustify(0);
    Mess_SetRGB(182, 132, 36, 0);
    sprintf(text_buf, CompetitionLadderText(LADDER_TITLE));
    Mess_DrawText(
        256, 40, text_buf, 0, 0, 256, 0);

    Mess_SetTextJustify(1);
    Mess_SetScale(120);
    sprintf(text_buf, CompetitionLadderText(LADDER_HEAT));
    Mess_DrawText(
        260, 50, text_buf, 0, 0, 256, 0);
    sprintf(text_buf, CompetitionLadderText(LADDER_COLUMNS));
    Mess_DrawText(
        260, 60, text_buf, 0, 0, 256, 0);

    Mess_SetScale(160);
    i = 0;
    do
    {
        sprintf(text_buf, CompetitionLadderText(LADDER_NAME),
            Stats[competition.mCompetitorList[competition.mOrdering[i]]].Name);
        if (competition.mOrdering[i] == competition.our_skater_num)
            Mess_SetRGB(182, 132, 36, 0);
        else
            Mess_SetRGB(122, 122, 122, 0);
        Mess_DrawText(
            90, i * 14 + 70, text_buf, 0, 0, 256, 0);
        i++;
    } while (i < 10);

    a = 0;
    do
    {
        b = 0;
        do
        {
            unsigned int low_score;
            unsigned int score2;
            unsigned int score1;
            unsigned int score0;
            int dimness;

            if ((unsigned int)(b * 20) < competition.mLadderTimer)
            {
                if (competition.mLadderTimer == (unsigned int)(b * 20 + 1))
                    SFX_PlayX(52, 0x2000, 0);

                if (competition.mCurrentHeat == 0)
                {
                    competition.mTotalScore[competition.mOrdering[b]] =
                        competition.mScore[competition.mOrdering[b]][0];
                }
                else
                {
                    unsigned int score2;
                    unsigned int score1;
                    unsigned int score0;

                    score0 = competition.mScore[competition.mOrdering[b]][0];
                    score1 = competition.mScore[competition.mOrdering[b]][1];
                    score2 = competition.mScore[competition.mOrdering[b]][2];
                    if (score0 < score1 && score0 < score2)
                    {
                        competition.mTotalScore[competition.mOrdering[b]] =
                            (unsigned short)(score1 + score2);
                    }
                    else
                    {
                        if (score1 < score0 && score1 < score2)
                        {
                            competition.mTotalScore[competition.mOrdering[b]] =
                                (unsigned short)(score0 + score2);
                        }
                        else
                        {
                            competition.mTotalScore[competition.mOrdering[b]] =
                                (unsigned short)(score0 + score1);
                        }
                    }
                }
            }

            if (b != 0 &&
                (unsigned int)(b * 20) < competition.mLadderTimer)
            {
                int temp_b = b;
                do
                {
                    if (competition.mTotalScore[
                            competition.mOrdering[temp_b]] <=
                        competition.mTotalScore[
                            competition.mOrdering[temp_b - 1]])
                    {
                        break;
                    }
                    unsigned char previous =
                        competition.mOrdering[temp_b - 1];
                    competition.mOrdering[temp_b - 1] =
                        competition.mOrdering[temp_b];
                    competition.mOrdering[temp_b] = previous;
                    temp_b--;
                } while (temp_b > 0);
            }

            dimness = 0;
            if (competition.mCurrentHeat == 2)
            {
                if (competition.mLadderTimer < (unsigned int)((b + 1) * 20))
                {
                    if ((unsigned int)(b * 20) <= competition.mLadderTimer)
                        dimness = (competition.mLadderTimer % 20) * 4;
                }
                else if ((unsigned int)(b * 20) <= competition.mLadderTimer)
                {
                    dimness = 100;
                }
            }

            low_score = 0;
            score0 = competition.mScore[competition.mOrdering[b]][0];
            score1 = competition.mScore[competition.mOrdering[b]][1];
            score2 = competition.mScore[competition.mOrdering[b]][2];
            if (score1 < score0 || score2 < score0)
            {
                low_score = 2;
                if (score1 <= score0 && score1 <= score2)
                    low_score = 1;
            }

            if (a == low_score)
            {
                unsigned char shade = (unsigned char)(122 - dimness);
                Mess_SetRGB(shade, shade, shade, 0);
            }
            else if (competition.mOrdering[b] == competition.our_skater_num)
            {
                Mess_SetRGB(182, 132, 36, 0);
            }
            else
            {
                Mess_SetRGB(122, 122, 122, 0);
            }

            if (a < competition.mCurrentHeat)
            {
                sprintf(text_buf, CompetitionLadderText(LADDER_SCORE),
                    competition.mScore[competition.mOrdering[b]][a] / 10,
                    competition.mScore[competition.mOrdering[b]][a] % 10);
                Mess_DrawText(
                    a * 60 + 250, b * 14 + 70,
                    text_buf, 0, 0, 256, 0);
            }

            if (a == competition.mCurrentHeat)
            {
                if ((unsigned int)(b * 20) < competition.mLadderTimer)
                {
                    sprintf(text_buf, CompetitionLadderText(LADDER_SCORE),
                        competition.mScore[competition.mOrdering[b]][a] / 10,
                        competition.mScore[competition.mOrdering[b]][a] % 10);
                }
                else
                {
                    if (competition.mOrdering[b] == competition.our_skater_num)
                        Mess_SetRGB(182, 132, 36, 0);
                    else
                        Mess_SetRGB(122, 122, 122, 0);
                    sprintf(text_buf, CompetitionLadderText(LADDER_PENDING));
                }
                Mess_DrawText(
                    a * 60 + 250, b * 14 + 70,
                    text_buf, 0, 0, 256, 0);

                if (competition.mOrdering[b] == competition.our_skater_num)
                    Mess_SetRGB(182, 132, 36, 0);
                else
                    Mess_SetRGB(122, 122, 122, 0);

                if ((unsigned int)(b * 20) < competition.mLadderTimer ||
                    competition.mCurrentHeat != 0)
                {
                    sprintf(text_buf, CompetitionLadderText(LADDER_SCORE),
                        competition.mTotalScore[competition.mOrdering[b]] / 10,
                        competition.mTotalScore[competition.mOrdering[b]] % 10);
                }
                else
                {
                    sprintf(text_buf, CompetitionLadderText(LADDER_PENDING));
                }
                Mess_DrawText(
                    450, b * 14 + 70,
                    text_buf, 0, 0, 256, 0);
            }

            if (competition.mCurrentHeat < a)
            {
                sprintf(text_buf, CompetitionLadderText(LADDER_PENDING));
                Mess_DrawText(
                    a * 60 + 250, b * 14 + 70,
                    text_buf, 0, 0, 256, 0);
            }

            b++;
        } while (b < 10);
        a++;
    } while (a < 3);

    if (competition.mLadderTimer > 200)
        competition.mLadderFullyDisplayed = true;
    else
        competition.mLadderFullyDisplayed = 0;
    Mess_SetScale(256);
    if (competition.mLadderFullyDisplayed != 0)
        Front_PrintCentredPrompt(GameText.pContinue);
}

/**
 * Run the win/lose screen and choose the state that follows it.
 *
 * Once the player confirms, a medal winner who has now won the game fades
 * into the ending movie (STATUS_ENDGAME); other medal winners go to
 * STATUS_MEDALSAVE, and non-medallists to STATUS_ENDINGSCREEN. The medals are
 * released and this level's medal message is marked as used.
 *
 * Address:   0x800766A8
 * Competition_WinLoseLogic(EPausedStatus &, int &)
 *
 * @param Status  Receives the next paused-game state.
 * @param Activated  Nonzero once the player confirms the screen.
 */
void Competition_WinLoseLogic(EPausedStatus &Status, int &Activated)
{
    CCompetition &competition = theCompetition;

    if (competition.mFading != 0)
    {
        Flash_Update();
        if (Flash_FadeFinished() != 0)
        {
            competition.mFading = false;
            int entry = pYesNoMenu->FindEntry(
                GameText.pYes);
            pYesNoMenu->SetLine(entry);

            delete competition.mMedal1;
            delete competition.mMedal2;
            delete competition.mMedal3;
            competition.mMedal1 = 0;
            competition.mMedal2 = 0;
            competition.mMedal3 = 0;

            GCareer.Options.MedalMessagesUsed[
                GSkater[0]->mSkaterType] |= 1 << GLevel;

            GameFMV_StopFMV();
            Pad_ClearAll();
            Pad_ClearTriggers(&Pad[0]);
            Pad_ClearTriggers(&Pad[1]);
            Pad_ActuatorOff(0, 0);
            Pad_ActuatorOff(0, 1);
            Mess_DeleteAll();
            CdControlB(8, 0, 0);
            Pause(10);
            Mem_Delete(DoubleBuffer[0].Polys);
            GameFMV_PlayMovie(-11);
            Flash_Reset();

            void *polys = Mem_New(POLYBUFFERSIZE << 1, 1, 1);
            DoubleBuffer[0].Polys = (unsigned char *)polys;
            DoubleBuffer[1].Polys =
                DoubleBuffer[0].Polys + POLYBUFFERSIZE;
            Status = STATUS_ENDGAME;
        }
    }
    else
    {
        Crowd_Stop();
        if (Activated != 0)
        {
            if (competition.GotMedal() != 0)
            {
                int ready = 1;
                if (competition.mMedal1 != 0)
                {
                    unsigned int medalStillAnimating =
                        competition.mMedal1->mTimer < 40;
                    ready = !medalStillAnimating;
                }

                if (ready == 0)
                    return;

                if (Competition_WonGame() != 0)
                {
                    competition.mFading = true;
                    Flash_Fade(32, 0);
                    return;
                }

                Status = STATUS_MEDALSAVE;
                int entry = pYesNoMenu->FindEntry(
                    GameText.pYes);
                pYesNoMenu->SetLine(entry);
            }
            else
            {
                Status = STATUS_ENDINGSCREEN;
            }

            delete competition.mMedal1;
            delete competition.mMedal2;
            delete competition.mMedal3;
            competition.mMedal1 = 0;
            competition.mMedal2 = 0;
            competition.mMedal3 = 0;

            GCareer.Options.MedalMessagesUsed[
                GSkater[0]->mSkaterType] |= 1 << GLevel;
        }
    }
}

/**
 * Finish any unplayed competition heats, rank the entrants, award the
 * player's medal, and draw either the medal presentation or final standings.
 *
 * Address:   0x80076A10
 * Competition_WinLoseDisplay(void)
 */
void Competition_WinLoseDisplay(void)
{
    CCompetition &competition = theCompetition;
    int our_placing;
    char buf[40];

    Mess_DeleteAll();

    while (competition.mCurrentHeat < 3)
    {
        {
            unsigned char i = (unsigned char)-1;
            while (++i < 10)
            {
                if (i != competition.our_skater_num)
                {
                    // Opponent's heat score: the base score for its preset
                    // placing, less a random amount, adjusted by judge bias.
                    unsigned short base;
                    if (competition.mPlacing[i] == 0)
                    {
                        base = FIRST_PLACE;
                    }
                    else if (competition.mPlacing[i] == 1)
                    {
                        base = SECOND_PLACE;
                    }
                    else if (competition.mPlacing[i] == 2)
                    {
                        base = THIRD_PLACE;
                    }
                    else
                    {
                        base = (unsigned short)(LAST_PLACE +
                            Rnd(THIRD_PLACE - LAST_PLACE));
                    }

                    base = (unsigned short)(base - Rnd(18));
                    unsigned char j = 0;
                    do
                    {
                        if (i == competition.mJudges[j].mProPlayer)
                            base = (unsigned short)(
                                base + competition.mJudges[j].mProBias);
                        if (i == competition.mJudges[j].mConPlayer)
                            base = (unsigned short)(
                                base - competition.mJudges[j].mConBias);
                        j++;
                    } while (j < 5);

                    competition.mScore[i][competition.mCurrentHeat] = base;
                }
            }
        }

        {
            int b = 0;
            unsigned short *totalScore = competition.mTotalScore;
            unsigned short *score0Base = &competition.mScore[0][0];
            unsigned short *score1Base = &competition.mScore[0][1];
            unsigned short *score2Base = &competition.mScore[0][2];
            unsigned short *score2Cursor = score2Base;
            unsigned short *score1Cursor = score1Base;
            unsigned short *score0Cursor = score0Base;

            competition.mCurrentHeat++;
            do
            {
                unsigned int score2;
                unsigned int score1;
                unsigned int score0;

                score0 = *score0Cursor;
                score1 = *score1Cursor;
                score2 = *score2Cursor;

                if (score0 < score1 && score0 < score2)
                {
                    *totalScore = (unsigned short)(score1 + score2);
                }
                else if (score1 < score0 && score1 < score2)
                {
                    *totalScore = (unsigned short)(score0 + score2);
                }
                else
                {
                    *totalScore = (unsigned short)(score0 + score1);
                }
                totalScore++;
                score2Cursor += 3;
                score1Cursor += 3;
                b++;
                score0Cursor += 3;
            } while (b < 10);
        }
    }

    {
        int i = 0;
        do
        {
            competition.mPlacing[i] = i;
            i++;
        } while (i < 10);
    }

    {
        int i = 1;
        do
        {
            int entry = i;
            do
            {
                if (competition.mTotalScore[competition.mPlacing[entry]] <=
                    competition.mTotalScore[competition.mPlacing[entry - 1]])
                {
                    break;
                }
                unsigned char previous = competition.mPlacing[entry - 1];
                competition.mPlacing[entry - 1] = competition.mPlacing[entry];
                competition.mPlacing[entry] = previous;
                entry--;
            } while (entry > 0);
            i++;
        } while (i < 10);
    }

    Mess_SetScale(256);
    Mess_SetRGB(122, 122, 122, 0);

    {
        int i = 0;
        do
        {
            if (competition.mPlacing[i] == competition.our_skater_num)
                our_placing = i;
            i++;
        } while (i < 10);
    }

    switch (our_placing)
    {
    case 0:
    {
        Mess_DrawText(
            256, 40, CompetitionResultCaption(MEDAL_GOLD),
            0, 0, 256, 0);
        if (competition.mMedal1 == 0)
        {
            Career_GiveMedal(GLevel, MEDAL_GOLD);
            competition.mMedal1 =
                Medal_Create(MEDAL_GOLD, 0, -5, 140, 0x800, 10);
        }
        if (competition.mWinLoseCheer == 0)
        {
            SFX_PlayX(45, 0x2000, 0);
            SFX_PlayX(48, 0x2000, 0);
            competition.mWinLoseCheer = true;
        }
        break;
    }
    case 1:
    {
        Mess_DrawText(
            256, 40, CompetitionResultCaption(MEDAL_SILVER),
            0, 0, 256, 0);
        if (competition.mMedal1 == 0)
        {
            Career_GiveMedal(GLevel, MEDAL_SILVER);
            competition.mMedal1 =
                Medal_Create(MEDAL_SILVER, 0, -5, 140, 0x800, 10);
        }
        if (competition.mWinLoseCheer == 0)
        {
            SFX_PlayX(48, 0x2000, 0);
            competition.mWinLoseCheer = true;
        }
        break;
    }
    case 2:
    {
        Mess_DrawText(
            256, 40, CompetitionResultCaption(MEDAL_BRONZE),
            0, 0, 256, 0);
        if (competition.mMedal1 == 0)
        {
            Career_GiveMedal(GLevel, MEDAL_BRONZE);
            competition.mMedal1 =
                Medal_Create(MEDAL_BRONZE, 0, -5, 140, 0x800, 10);
        }
        if (competition.mWinLoseCheer == 0)
        {
            SFX_PlayX(45, 0x2000, 0);
            competition.mWinLoseCheer = true;
        }
        break;
    }
    default:
    {
        if (competition.mWinLoseCheer == 0)
        {
            SFX_PlayX(47, 0x2000, 0);
            competition.mWinLoseCheer = true;
        }

        Mess_DrawText(
            256, 40, CompetitionResultCaption(MEDAL_NONE),
            0, 0, 256, 0);

        int first;
        int second;
        int third;
        int i = 0;
        do
        {
            if (competition.mPlacing[0] == i)
                first = i;
            if (competition.mOrdering[1] == i)
                second = i;
            if (competition.mOrdering[2] == i)
                third = i;
            i++;
        } while (i < 10);

        Mess_SetRGB(182, 132, 36, 0);
        Mess_SetScale(160);

        sprintf(buf, CompetitionPlaceFormat(MEDAL_GOLD),
            Stats[competition.mCompetitorList[first]].Name);
        Mess_DrawText(
            256, 60, buf, 0, 0, 256, 0);

        sprintf(buf, CompetitionPlaceFormat(MEDAL_SILVER),
            Stats[competition.mCompetitorList[second]].Name);
        Mess_DrawText(
            256, 70, buf, 0, 0, 256, 0);

        sprintf(buf, CompetitionPlaceFormat(MEDAL_BRONZE),
            Stats[competition.mCompetitorList[third]].Name);
        Mess_DrawText(
            256, 80, buf, 0, 0, 256, 0);

        Mess_SetRGB(122, 122, 122, 0);
        sprintf(buf, CompetitionPlaceFormat(MEDAL_NONE), our_placing + 1);
        Mess_SetScale(384);
        Mess_DrawText(
            256, 120,
            Stats[competition.mCompetitorList[competition.our_skater_num]].Name,
            0, 0, 256, 0);
        Mess_DrawText(
            256, 150, buf, 0, 0, 256, 0);
        break;
    }
    }

    if (competition.mMedal1 != 0)
    {
        competition.mMedal1->AI();

        competition.medal_mask = 0;
        if ((GCareer.CharacterProgress[
                GSkater[0]->mSkaterType].GoalMask[GLevel] & AnyMedalMask) != 0)
        {
            competition.medal_mask = 1 << GLevel;
        }

        Mess_SetScale(256);
        Mess_SetRGB(122, 122, 122, 0);

        unsigned int used = GCareer.Options.MedalMessagesUsed[
            GSkater[0]->mSkaterType];

        if (used == 328)
        {
            CPowerUp *medal = competition.mMedal1;
            medal->mWobbleAmplitude = 2;
            medal->mMaxWobbleAmplitude = 2;
            competition.mMedal1->mPos.vy =
                competition.mMedal1->mOrgPos.vy - 0x5000;

            if (MedalMessage[2].Line1 != 0)
                Mess_DrawText(
                    256, 155, MedalMessage[2].Line1,
                    0, 0, 256, 0);
            if (MedalMessage[2].Line2 != 0)
                Mess_DrawText(
                    256, 175, MedalMessage[2].Line2,
                    0, 0, 256, 0);
            if (MedalMessage[2].Line3 != 0)
                Mess_DrawText(
                    256, 195, MedalMessage[2].Line3,
                    0, 0, 256, 0);
        }
        else
        {
            int newMessage =
                (used & competition.medal_mask) ^ competition.medal_mask;
            switch (newMessage)
            {
        case 8:
        {
            if (MedalMessage[0].Line1 != 0)
                Mess_DrawText(
                    256, 155, MedalMessage[0].Line1,
                    0, 0, 256, 0);
            if (MedalMessage[0].Line2 != 0)
                Mess_DrawText(
                    256, 175, MedalMessage[0].Line2,
                    0, 0, 256, 0);
            if (MedalMessage[0].Line3 != 0)
                Mess_DrawText(
                    256, 195, MedalMessage[0].Line3,
                    0, 0, 256, 0);
            break;
        }
        case 0x40:
        {
            if (MedalMessage[1].Line1 != 0)
                Mess_DrawText(
                    256, 155, MedalMessage[1].Line1,
                    0, 0, 256, 0);
            if (MedalMessage[1].Line2 != 0)
                Mess_DrawText(
                    256, 175, MedalMessage[1].Line2,
                    0, 0, 256, 0);
            if (MedalMessage[1].Line3 != 0)
                Mess_DrawText(
                    256, 195, MedalMessage[1].Line3,
                    0, 0, 256, 0);
            break;
        }
        case 0x100:
        {
            CPowerUp *medal = competition.mMedal1;
            medal->mWobbleAmplitude = 2;
            medal->mMaxWobbleAmplitude = 2;
            competition.mMedal1->mPos.vy =
                competition.mMedal1->mOrgPos.vy - 0x5000;

            if (MedalMessage[2].Line1 != 0)
                Mess_DrawText(
                    256, 155, MedalMessage[2].Line1,
                    0, 0, 256, 0);
            if (MedalMessage[2].Line2 != 0)
                Mess_DrawText(
                    256, 175, MedalMessage[2].Line2,
                    0, 0, 256, 0);
            if (MedalMessage[2].Line3 != 0)
                Mess_DrawText(
                    256, 195, MedalMessage[2].Line3,
                    0, 0, 256, 0);
            break;
        }
        default:
            break;
            }
        }
        int ready = 1;
        if (competition.mMedal1 != 0)
        {
            unsigned int medalStillAnimating =
                competition.mMedal1->mTimer < 40;
            ready = !medalStillAnimating;
        }
        if (ready == 0)
            return;
    }

    if (competition.mFading == 0)
        Front_PrintCentredPrompt(GameText.pContinue);
}

/**
 * Report whether the judge presentation has finished.
 *
 * Address:   0x8007751C
 * Competition_JudgeFullyDisplayed(void)
 *
 * @return True once the averaged heat score is on screen.
 */
bool Competition_JudgeFullyDisplayed(void)
{
    return theCompetition.mJudgeFullyDisplayed;
}

/**
 * Report whether the ladder presentation has finished.
 *
 * Address:   0x8007752C
 * Competition_LadderFullyDisplayed(void)
 *
 * @return True once the ladder timer has run past the last entrant's reveal.
 */
bool Competition_LadderFullyDisplayed(void)
{
    return theCompetition.mLadderFullyDisplayed;
}

/**
 * Skip the judge presentation to its end by running its timer past every
 * reveal.
 *
 * Address:   0x8007753C
 * Competition_FullyDisplayJudge(void)
 */
void Competition_FullyDisplayJudge(void)
{
    theCompetition.mJudgeTimer = 1000;
}

/**
 * Skip the ladder presentation to its end by running its timer past every
 * reveal.
 *
 * Address:   0x8007754C
 * Competition_FullyDisplayLadder(void)
 */
void Competition_FullyDisplayLadder(void)
{
    theCompetition.mLadderTimer = 1000;
}

/**
 * Advance to the next heat, resetting the judge and ladder displays.
 *
 * Address:   0x8007755C
 * Competition_NewHeat(void)
 *
 * @return Nonzero when another heat remains to be played.
 */
bool Competition_NewHeat(void)
{
    CCompetition &competition = theCompetition;
    competition.mLadderTimer = 0;
    competition.mJudgeTimer = 0;
    competition.mWinLoseCheer = false;
    competition.mJudgeFullyDisplayed = 0;
    competition.mLadderFullyDisplayed = 0;
    competition.mCurrentHeat++;
    return competition.mCurrentHeat < 3;
}

/**
 * Scroll and draw the heat marquee text.
 *
 * The text moves 5 units left per call and wraps once the marquee timer
 * passes 0x300. Nothing is drawn when no text is set.
 *
 * Address:   0x80077590
 * Competition_MarqueeDisplay(void)
 */
void Competition_MarqueeDisplay(void)
{
    CCompetition &competition = theCompetition;
    if (competition.mMarqueeText != 0)
    {
        Mess_SetRGB(122, 122, 122, 0);
        Mess_SetScale(256);
        Mess_SetTextJustify(1);
        if (competition.mMarqueeTimer >= 769)
        {
            competition.mMarqueeTimer = 0;
        }
        int x = 512 - competition.mMarqueeTimer;
        Mess_DrawText(
            x, 200, competition.mMarqueeText,
            0, 0, 256, 0);
        competition.mMarqueeTimer += 5;
    }
}

/**
 * Compose the level, city, and heat marquee text and restart its scroll.
 *
 * On the first heat it also reinitializes the competition as
 * Competition_Init does.
 *
 * Address:   0x80077634
 * Competition_ResetMarquee(void)
 */
void Competition_ResetMarquee(void)
{
    CCompetition &competition = theCompetition;

    if (competition.mCurrentHeat == 0)
    {
        competition.mJudgeTimer = 0;
        competition.mLadderTimer = 0;
        competition.mWinLoseCheer = false;
        competition.mFading = false;
        Utils_InitialRand(Vblanks);

        {
            int i = 0;
            do
            {
                competition.mCompetitorList[i] = i;
                i++;
            } while (i < 10);
        }

        competition.our_skater_num = SelectedSkater;
        if (SelectedSkater == 10)
        {
            competition.our_skater_num = Rnd(10);
            competition.mCompetitorList[competition.our_skater_num] = 10;
        }

        if (GLevel == 8)
        {
            HOLYCOW_PLACE = 975;
            FIRST_PLACE = 935;
            SECOND_PLACE = 910;
            THIRD_PLACE = 860;
            LAST_PLACE = 770;
        }
        else
        {
            HOLYCOW_PLACE = 975;
            FIRST_PLACE = 920;
            SECOND_PLACE = 870;
            THIRD_PLACE = 820;
            LAST_PLACE = 520;
        }

        {
            unsigned char i = 0;
            do
            {
                competition.mJudges[i].mProPlayer = Rnd(10);
                competition.mJudges[i].mConPlayer = Rnd(10);
                competition.mJudges[i].mProBias = Rnd(30);
                competition.mJudges[i].mConBias = Rnd(30);
                i++;
            } while (i < 5);
        }

        {
            unsigned char i = 0;
            do
            {
                unsigned char j = 0;
                do
                {
                    competition.mScore[i][j] = 0;
                    j++;
                } while (j < 3);

                competition.mTotalScore[i] = 0;
                competition.mOrdering[i] = i;
                i++;
            } while (i < 10);
        }

        competition.mCurrentHeat = 0;

        {
            int i = 0;
            do
            {
                competition.mPlacing[i] = 0xFF;
                i++;
            } while (i < 10);
        }

        {
            int i = 0;
            do
            {
                int j = Rnd(10 - i);
                int k = 0;
                int slot = -1;

                if (j >= 0)
                {
                    do
                    {
                        slot++;
                        if (competition.mPlacing[slot] == 0xFF)
                        {
                            k++;
                        }
                    } while (k <= j);
                }

                competition.mPlacing[slot] = i;
                i++;
            } while (i < 10);
        }

        {
            int i = 0;
            do
            {
                if (competition.mPlacing[i] == 9)
                {
                    competition.mPlacing[i] =
                        competition.mPlacing[competition.our_skater_num];
                }
                i++;
            } while (i < 10);
        }
        competition.mPlacing[competition.our_skater_num] = 0xFF;
    }

    CompetitionFormatMarquee(competition);

}

/**
 * Advance the all-gold ending fade or dismiss the ending medal screen.
 *
 * Address:   0x80077940
 * Competition_EndGameLogic(EPausedStatus &, int &)
 *
 * @param Status     Receives the next paused-game state.
 * @param Activated  Nonzero once the player confirms the screen.
 */
void Competition_EndGameLogic(EPausedStatus &Status, int &Activated)
{
    CCompetition &competition = theCompetition;

    if (competition.mFading != 0)
    {
        Flash_Update();
        if (Flash_FadeFinished() != 0)
        {
            CPowerUp *firstMedal = competition.mMedal1;
            competition.mFading = false;

            delete firstMedal;
            delete competition.mMedal2;
            delete competition.mMedal3;
            competition.mMedal1 = 0;
            competition.mMedal2 = 0;
            competition.mMedal3 = 0;

            GCareer.Options.MedalMessagesUsed[
                GSkater[0]->mSkaterType] |= 1 << GLevel;

            GameFMV_StopFMV();
            Pad_ClearAll();
            Pad_ClearTriggers(&Pad[0]);
            Pad_ClearTriggers(&Pad[1]);
            Pad_ActuatorOff(0, 0);
            Pad_ActuatorOff(0, 1);
            Mess_DeleteAll();
            CdControlB(8, 0, 0);
            Pause(10);
            Mem_Delete(DoubleBuffer[0].Polys);
            GameFMV_PlayMovie(-(GSkater[0]->mSkaterType + 12));
            Flash_Reset();

            void *polys = Mem_New(POLYBUFFERSIZE << 1, 1, 1);
            DoubleBuffer[0].Polys = (unsigned char *)polys;
            DoubleBuffer[1].Polys =
                DoubleBuffer[0].Polys + POLYBUFFERSIZE;
            Status = STATUS_MEDALSAVE;
        }
    }
    else if (Activated != 0)
    {
        int ready = 1;
        if (competition.mMedal1 != 0)
        {
            unsigned int medalStillAnimating = competition.mMedal1->mTimer < 40;
            ready = !medalStillAnimating;
        }

        if (ready != 0)
        {
            GRollCredits = true;
            int entry = pYesNoMenu->FindEntry(
                GameText.pYes);
            pYesNoMenu->SetLine(entry);

            if (Competition_WonGameAllGold() != 0)
            {
                competition.mFading = true;
                Flash_Fade(32, 0);
                return;
            }

            Status = STATUS_MEDALSAVE;
            delete competition.mMedal1;
            delete competition.mMedal2;
            delete competition.mMedal3;
            competition.mMedal1 = 0;
            competition.mMedal2 = 0;
            competition.mMedal3 = 0;

            GCareer.Options.MedalMessagesUsed[
                GSkater[0]->mSkaterType] |= 1 << GLevel;
        }
    }
}

/**
 * Draw the end-of-competition message and create and animate the player's
 * three earned medals.
 *
 * Address:   0x80077C70
 * Competition_EndGameDisplay(void)
 */
void Competition_EndGameDisplay(void)
{
    CCompetition &competition = theCompetition;

    Mess_DeleteAll();
    Mess_SetScale(256);
    Mess_SetRGB(122, 122, 122, 0);
    Mess_SetTextJustify(0);

    if (Competition_WonGameAllGold() != 0)
    {
        CompetitionDrawAllGolds();

        if (competition.mMedal1 == 0)
        {
            competition.mMedal1 =
                Medal_Create(MEDAL_GOLD, -30, 5, 140, 0x600, 3);
        }
        if (competition.mMedal2 == 0)
        {
            competition.mMedal2 =
                Medal_Create(MEDAL_GOLD, 0, 5, 140, 0x600, 3);
        }
        if (competition.mMedal3 == 0)
        {
            competition.mMedal3 =
                Medal_Create(MEDAL_GOLD, 30, 5, 140, 0x600, 3);
        }
    }
    else
    {
        CompetitionDrawThirdMedal();

        EMedalType m[3];
        int i = 0;
        int medalCount = 0;
        do
        {
            const int skaterType = GSkater[0]->mSkaterType;
            const char goalMask = GCareer.CharacterProgress[skaterType].GoalMask[i];
            if ((goalMask & GoldMedalMask) != 0)
            {
                m[medalCount++] = MEDAL_GOLD;
            }
            else if ((goalMask & SilverMedalMask) != 0)
            {
                m[medalCount++] = MEDAL_SILVER;
            }
            else if ((goalMask & BronzeMedalMask) != 0)
            {
                m[medalCount++] = MEDAL_BRONZE;
            }
            i++;
        } while (i < 8);

        if (competition.mMedal1 == 0)
        {
            competition.mMedal1 =
                Medal_Create(m[0], -30, 5, 140, 0x500, 5);
        }
        if (competition.mMedal2 == 0)
        {
            competition.mMedal2 =
                Medal_Create(m[1], 0, 5, 140, 0x500, 5);
        }
        if (competition.mMedal3 == 0)
        {
            competition.mMedal3 =
                Medal_Create(m[2], 30, 5, 140, 0x500, 5);
        }
    }

    competition.mMedal1->AI();
    competition.mMedal2->AI();
    competition.mMedal3->AI();

    int ready = 1;
    if (competition.mMedal1 != 0)
    {
        unsigned int medalStillAnimating = competition.mMedal1->mTimer < 40;
        ready = !medalStillAnimating;
    }
    if (ready != 0 && competition.mFading == 0)
    {
        Front_PrintCentredPrompt(GameText.pContinue);
    }
}

/**
 * Return whether the first medal power-up has been created.
 *
 * Address:   0x80078120
 * CCompetition::GotMedal(void)
 */
inline bool CCompetition::GotMedal()
{
    return mMedal1 != 0;
}
