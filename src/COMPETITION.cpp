// COMPETITION.cpp -- Competition heats: judging, the results ladder, win/lose and end-game screens, and the marquee.

#include "TYPES.h"
#include "globals.h"
#include "CMENU.h"
#include "RFRONT.h"
#include "STATS.h"
#include "GLEVEL.h"
#include "FRONTFLOWSTATE.h"
#include "LOCALTXT.h"
#include "POLYBUFFERSIZE.h"
#include "GAMEFMV.h"
#include "MOVIETRACKS.h"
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
#include "FONTTOOLS.h"
#include "FRONT.h"
#include "CROWD.h"
#include "PAD.h"
#include "UTILS.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "FLASH.h"
#include "MEM.h"
#include <LIBCD.H>
#include <STDIO.H>
#include "COMPETITION.h"
#include "MEDALS.h"

enum
{
    NUM_COMPETITORS = 10,
    NUM_JUDGES = 5,
    NUM_HEATS = 3,
    /** Levels of the career, the ones before the generated park. */
    NUMLEVELS = 8
};

/** Finishing places that bring a medal, and an entrant that has no place yet. */
enum { GoldPlace = 0, SilverPlace = 1, BronzePlace = 2, NoPlace = 0xFF };

/** Limits of what a judge gives, in tenths of a point. */
enum
{
    PERFECT_SCORE = 1000,
    MAX_JUDGE_SCORE = 999,
    /** Where the scores below bronze start, before the bails are taken off. */
    BASE_SCORE = 300,
    MAX_BAIL_PENALTY = 300,
    /** Each judge takes off less than this at random. */
    JUDGE_VARIANCE = 8,
    /** A judge likes or dislikes an entrant by less than this. */
    JUDGE_MAX_BIAS = 30
};

/** Judges whose scores count: all but the highest and the lowest score. */
enum { CountingJudgeCount = NUM_JUDGES - 2 };

/** Frames until the next judge's score, and until the next line of the ladder, appears. */
enum { JUDGE_SCORE_TIME = 15, LADDER_SCORE_TIME = 20 };

/** What a score that does not count gets darker by in a frame, and at most. */
enum { DimnessStep = 4, MaxDimness = 100 };

/** Least that a judge takes off for a bail, and what a random part on top stays below, in tenths of a point. */
enum { BAIL_PENALTY = 10, BAIL_PENALTY_VARIANCE = 15 };

/** The heat of a skater without a player loses less than this at random. */
enum { HEAT_VARIANCE = 18 };

/** Frames that a medal is on the screen before it can be taken away. */
enum { MedalFrames = 40 };

/**
 * Heat scores of a career, in tenths of a point: for twice the points of the gold
 * medal, for the points of each medal, and the lowest one of the other skaters.
 */
enum
{
    CareerHolyCowScore = 975,
    CareerFirstScore = 920,
    CareerSecondScore = 870,
    CareerThirdScore = 820,
    CareerLastScore = 520
};

/** The higher ones of Roswell, the last competition of the first game. */
enum
{
    RoswellHolyCowScore = 975,
    RoswellFirstScore = 935,
    RoswellSecondScore = 910,
    RoswellThirdScore = 860,
    RoswellLastScore = 770
};

/** Competition medals are stored in the upper three bits of each goal mask. */
enum
{
    GOLD_MEDAL_MASK = 1 << MEDAL_GOLD,
    SILVER_MEDAL_MASK = 1 << MEDAL_SILVER,
    BRONZE_MEDAL_MASK = 1 << MEDAL_BRONZE,
    ANY_MEDAL_MASK = GOLD_MEDAL_MASK | SILVER_MEDAL_MASK | BRONZE_MEDAL_MASK
};

/**
 * Bits of the competitions that have a message. They are levels 3, 6 and 8 of
 * the first game, whose next levels the messages name.
 */
enum
{
    FirstCompetition = 1 << 3,
    SecondCompetition = 1 << 6,
    LastCompetition = 1 << RoswellLevel
};

/** Up to three lines of a medal milestone message; a null line is skipped. */
struct SMedalMessage
{
    char *Line1;
    char *Line2;
    char *Line3;
};

/** Messages for the first, the second and the last competition medal. */
SMedalMessage MedalMessage[CareerCompetitionCount] = {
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

/** The same five scores for the current level; CCompetition::Reset chooses them. */
Uint16 HOLYCOW_PLACE = CareerHolyCowScore;
Uint16 FIRST_PLACE = CareerFirstScore;
Uint16 SECOND_PLACE = CareerSecondScore;
Uint16 THIRD_PLACE = CareerThirdScore;
Uint16 LAST_PLACE = CareerLastScore;

/**
 * One judge's favored and disfavored entrant, with the amounts added to the
 * favored entrant's scores and taken from the disfavored one's.
 */
struct CJudge : CClass
{
    Uint8 mProPlayer;
    Uint8 mProBias;
    Uint8 mConPlayer;
    Uint8 mConBias;
};

/** Draw the message for one of the three medals under the medal. */
#define DrawMedalMessage(medal)                                               \
    {                                                                         \
        if (MedalMessage[medal].Line1 != 0)                                   \
            Mess_DrawText(256, 155, MedalMessage[medal].Line1, 0, 0, 256, 0); \
        if (MedalMessage[medal].Line2 != 0)                                   \
            Mess_DrawText(256, 175, MedalMessage[medal].Line2, 0, 0, 256, 0); \
        if (MedalMessage[medal].Line3 != 0)                                   \
            Mess_DrawText(256, 195, MedalMessage[medal].Line3, 0, 0, 256, 0); \
    }

/** Raise the medal and calm its wobble, to show it with the message for the last medal. */
#define RaiseMedal()                                                  \
    {                                                                 \
        mMedal1->mMaxWobbleAmplitude = mMedal1->mWobbleAmplitude = 2; \
        mMedal1->mPos.vy = mMedal1->mOrgPos.vy - 5 * ONE;             \
    }

/** Owns the entrants, judge results, medals and marquee of a competition. */
struct CCompetition : CClass
{
    /** Skater of each entrant. */
    Uint8 mCompetitorList[NUM_COMPETITORS];
    Uint32 mJudgeTimer;
    Uint32 mLadderTimer;
    /** Set once the sounds of the result have been played. */
    bool mWinLoseCheer;
    Uint8 mLastLadderEntry;
    bool mJudgeFullyDisplayed;
    bool mLadderFullyDisplayed;
    CJudge mJudges[NUM_JUDGES];
    /** The judges' scores for the player's heat, in tenths of a point. */
    Sint16 mJudgesScore[NUM_JUDGES];
    /** The judges whose scores do not count, the highest and the lowest. */
    Uint8 mHighScore;
    Uint8 mLowScore;
    /** Place of each opponent for the scoring; later the entrant in each place. */
    Uint8 mPlacing[NUM_COMPETITORS];
    /** The entrants in the order of the standings. */
    Uint8 mOrdering[NUM_COMPETITORS];
    Uint16 mScore[NUM_COMPETITORS][NUM_HEATS];
    Uint16 mTotalScore[NUM_COMPETITORS];
    Uint8 mCurrentHeat;
    /** Bit of this level, once it has given the player a medal. */
    Sint32 medal_mask;
    CPowerUp *mMedal1;
    CPowerUp *mMedal2;
    CPowerUp *mMedal3;
    char *mMarqueeText;
    char mMarqueeTextBuf[75];
    Uint32 mMarqueeTimer;
    /** The player's place among the entrants. */
    Sint32 our_skater_num;
    /** Set while the picture fades out before a movie. */
    bool mFading;

    /** Start with no medals on the screen. */
    CCompetition()
    {
        mMedal1 = 0;
        mMedal2 = 0;
        mMedal3 = 0;
    }

    /** Give each opponent a random preset finishing place, and none to the player's entrant. */
    void PlaceOpponents()
    {
        for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
            mPlacing[i] = NoPlace;
        for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
        {
            // Give place i to one of the entrants still without a place.
            Sint32 slot;
            Sint32 j = Rnd(NUM_COMPETITORS - i);
            Sint32 k = 0;
            slot = -1;
            while (k <= j)
            {
                slot++;
                if (mPlacing[slot] == NoPlace)
                    k++;
            }
            mPlacing[slot] = i;
        }

        // The opponents share the first nine places: the one in the last place
        // gets the player's.
        for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
        {
            if (mPlacing[i] == NUM_COMPETITORS - 1)
                mPlacing[i] = mPlacing[our_skater_num];
        }
        mPlacing[our_skater_num] = NoPlace;
    }

    /** Reset the entrants, judges and scores and give the opponents random places. */
    void Reset()
    {
        mJudgeTimer = 0;
        mLadderTimer = 0;
        mWinLoseCheer = false;
        mFading = false;
        Utils_InitialRand(Vblanks);

        for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
            mCompetitorList[i] = i;

        // The created skater takes the place of one of the ten.
        our_skater_num = SelectedSkater;
        if (SelectedSkater == NUM_COMPETITORS)
        {
            our_skater_num = Rnd(NUM_COMPETITORS);
            mCompetitorList[our_skater_num] = NUM_COMPETITORS;
        }

        if (GLevel == RoswellLevel)
        {
            HOLYCOW_PLACE = RoswellHolyCowScore;
            FIRST_PLACE = RoswellFirstScore;
            SECOND_PLACE = RoswellSecondScore;
            THIRD_PLACE = RoswellThirdScore;
            LAST_PLACE = RoswellLastScore;
        }
        else
        {
            HOLYCOW_PLACE = CareerHolyCowScore;
            FIRST_PLACE = CareerFirstScore;
            SECOND_PLACE = CareerSecondScore;
            THIRD_PLACE = CareerThirdScore;
            LAST_PLACE = CareerLastScore;
        }

        for (Uint8 i = 0; i < NUM_JUDGES; i++)
        {
            mJudges[i].mProPlayer = Rnd(NUM_COMPETITORS);
            mJudges[i].mConPlayer = Rnd(NUM_COMPETITORS);
            mJudges[i].mProBias = Rnd(JUDGE_MAX_BIAS);
            mJudges[i].mConBias = Rnd(JUDGE_MAX_BIAS);
        }

        for (Uint8 i = 0; i < NUM_COMPETITORS; i++)
        {
            for (Uint8 j = 0; j < NUM_HEATS; j++)
                mScore[i][j] = 0;
            mTotalScore[i] = 0;
            mOrdering[i] = i;
        }
        mCurrentHeat = 0;

        PlaceOpponents();
    }

    /** Choose the text that the marquee shows. */
    void SetMarqueeText(char *Text) { mMarqueeText = Text; }

    /** Compose the level, city and heat for the marquee; before the first heat reset the competition. */
    void ResetMarquee()
    {
        if (mCurrentHeat == 0)
            Reset();
        mMarqueeTimer = 0;
        mMarqueeText = 0;
        sprintf(mMarqueeTextBuf, "%s %s - HEAT %d", Levels[GLevel].pLevelName, Levels[GLevel].pCityName,
                mCurrentHeat + 1);
        SetMarqueeText(mMarqueeTextBuf);
    }

    /**
     * Scroll and draw the marquee, if there is one.
     *
     * The text moves MarqueeStep pixels left per call and starts again from the right
     * once it has left the screen.
     */
    void MarqueeDisplay()
    {
        if (mMarqueeText != 0)
        {
            // The text moves this many pixels in a frame and comes in again after so many.
            enum { MarqueeStep = 5, MarqueeLength = 768 };

            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            Mess_SetTextJustify(LEFTJUSTIFY);
            if (mMarqueeTimer > MarqueeLength)
                mMarqueeTimer = 0;
            Mess_DrawText(SCREENWIDTH - mMarqueeTimer, 200, mMarqueeText, 0, 0, 256, 0);
            mMarqueeTimer += MarqueeStep;
        }
    }

    /** Remove the medals from the screen and note that this level's message was shown. */
    void KillMedal()
    {
        delete mMedal1;
        delete mMedal2;
        delete mMedal3;
        mMedal1 = 0;
        mMedal2 = 0;
        mMedal3 = 0;
        GCareer.Options.MedalMessagesUsed[GSkater[0]->mSkaterType] |= 1 << GLevel;
    }

    /** Report whether the medal has been on the screen long enough. */
    bool MedalShown()
    {
        if (mMedal1 != 0 && mMedal1->mTimer < MedalFrames)
            return false;
        return true;
    }

    /** Run the screen after all medals and go to the next one once Activated. */
    void EndGameLogic(EPausedStatus &Status, Sint32 &Activated)
    {
        if (mFading)
        {
            Flash_Update();
            if (Flash_FadeFinished())
            {
                mFading = false;
                KillMedal();
                // Stop the picture, pads, texts and disc and use the polygon buffers' memory.
                GameFMV_StopFMV();
                Pad_ClearAll();
                Pad_ClearTriggers(&Pad[0]);
                Pad_ClearTriggers(&Pad[1]);
                Pad_ActuatorOff(0, SmallMotor);
                Pad_ActuatorOff(0, LargeMotor);
                Mess_DeleteAll();
                CdControlB(CdlStop, 0, 0);
                Pause(10);
                Mem_Delete(DoubleBuffer[0].Polys);
                GameFMV_PlayMovie(-(MOVIE_FIRST_SKATER + GSkater[0]->mSkaterType));
                // Set up the picture and the polygon buffers again.
                Flash_Reset();
                DoubleBuffer[0].Polys = (Uint8 *)Mem_New(POLYBUFFERSIZE * 2, BIGHEAP, 1);
                DoubleBuffer[1].Polys = DoubleBuffer[0].Polys + POLYBUFFERSIZE;
                Status = STATUS_MEDALSAVE;
            }
        }
        else
        {
            if (Activated)
            {
                if (MedalShown())
                {
                    GRollCredits = true;
                    pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
                    if (Competition_WonGameAllGold())
                    {
                        mFading = true;
                        Flash_Fade(SlowFadeFrames, 0);
                    }
                    else
                    {
                        Status = STATUS_MEDALSAVE;
                        KillMedal();
                    }
                }
            }
        }
    }

    /** Draw the message for medals from all three competitions, and the medals. */
    void EndGameDisplay()
    {
        Mess_DeleteAll();
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
        Mess_SetTextJustify(CENTREJUSTIFY);
        if (Competition_WonGameAllGold())
        {
            Mess_DrawText(256, 40, "You scored all golds!", 0, 0, 256, 0);
            Mess_DrawText(256, 60, "Your are the top pro skater.", 0, 0, 256, 0);
            Mess_DrawText(256, 80, "Congratulations!", 0, 0, 256, 0);
            Mess_DrawText(256, 180, "Watch this, then get off your", 0, 0, 256, 0);
            Mess_DrawText(256, 200, "couch and go skate!", 0, 0, 256, 0);
            if (mMedal1 == 0)
                mMedal1 = Medal_Create(MEDAL_GOLD, -30, 5, 140, 3 * ONE / 8, 3);
            if (mMedal2 == 0)
                mMedal2 = Medal_Create(MEDAL_GOLD, 0, 5, 140, 3 * ONE / 8, 3);
            if (mMedal3 == 0)
                mMedal3 = Medal_Create(MEDAL_GOLD, 30, 5, 140, 3 * ONE / 8, 3);
        }
        else
        {
            Mess_DrawText(256, 40, "Your third medal.. Good going!", 0, 0, 256, 0);
            Mess_DrawText(256, 60, "You just might become", 0, 0, 256, 0);
            Mess_DrawText(256, 80, "an average skater.", 0, 0, 256, 0);
            Mess_DrawText(256, 180, "pro skaters get all golds...", 0, 0, 256, 0);

            EMedalType m[CareerCompetitionCount];
            Sint32 count = 0;
            for (Sint32 i = 0; i < NUMLEVELS; i++)
            {
                if (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[i] & GOLD_MEDAL_MASK)
                    m[count++] = MEDAL_GOLD;
                else if (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[i] & SILVER_MEDAL_MASK)
                    m[count++] = MEDAL_SILVER;
                else if (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[i] & BRONZE_MEDAL_MASK)
                    m[count++] = MEDAL_BRONZE;
            }
            if (mMedal1 == 0)
                mMedal1 = Medal_Create(m[0], -30, 5, 140, 5 * ONE / 16, 5);
            if (mMedal2 == 0)
                mMedal2 = Medal_Create(m[1], 0, 5, 140, 5 * ONE / 16, 5);
            if (mMedal3 == 0)
                mMedal3 = Medal_Create(m[2], 30, 5, 140, 5 * ONE / 16, 5);
        }
        mMedal1->AI();
        mMedal2->AI();
        mMedal3->AI();
        if (MedalShown() && !mFading)
            Front_PrintCentredPrompt(GameText.pContinue);
    }

    /**
     * Run the win-or-lose screen and go to the next one once Activated.
     *
     * A medal that completes the three starts the fade to the movie before the
     * ending screen; other medals lead to the save, a finish without a medal
     * to the end of the run.
     */
    void WinLoseLogic(EPausedStatus &Status, Sint32 &Activated)
    {
        if (mFading)
        {
            Flash_Update();
            if (Flash_FadeFinished())
            {
                mFading = false;
                pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
                KillMedal();
                // Stop the picture, pads, texts and disc and use the polygon buffers' memory.
                GameFMV_StopFMV();
                Pad_ClearAll();
                Pad_ClearTriggers(&Pad[0]);
                Pad_ClearTriggers(&Pad[1]);
                Pad_ActuatorOff(0, SmallMotor);
                Pad_ActuatorOff(0, LargeMotor);
                Mess_DeleteAll();
                CdControlB(CdlStop, 0, 0);
                Pause(10);
                Mem_Delete(DoubleBuffer[0].Polys);
                GameFMV_PlayMovie(-MOVIE_BAILS);
                // Set up the picture and the polygon buffers again.
                Flash_Reset();
                DoubleBuffer[0].Polys = (Uint8 *)Mem_New(POLYBUFFERSIZE * 2, BIGHEAP, 1);
                DoubleBuffer[1].Polys = DoubleBuffer[0].Polys + POLYBUFFERSIZE;
                Status = STATUS_ENDGAME;
            }
        }
        else
        {
            Crowd_Stop();
            if (Activated)
            {
                if (GotMedal())
                {
                    if (MedalShown())
                    {
                        if (Competition_WonGame())
                        {
                            mFading = true;
                            Flash_Fade(SlowFadeFrames, 0);
                        }
                        else
                        {
                            Status = STATUS_MEDALSAVE;
                            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
                            KillMedal();
                        }
                    }
                }
                else
                {
                    Status = STATUS_ENDINGSCREEN;
                    KillMedal();
                }
            }
        }
    }

    /** Give each opponent a score for the heat, by its preset place and the judges' tastes. */
    void ScoreOpponents()
    {
        for (Uint8 i = 0; i < NUM_COMPETITORS; i++)
        {
            if (i == our_skater_num)
                continue;

            Uint16 base;
            if (mPlacing[i] == GoldPlace)
                base = FIRST_PLACE;
            else if (mPlacing[i] == SilverPlace)
                base = SECOND_PLACE;
            else if (mPlacing[i] == BronzePlace)
                base = THIRD_PLACE;
            else
                base = LAST_PLACE + Rnd(THIRD_PLACE - LAST_PLACE);
            base -= Rnd(HEAT_VARIANCE);
            for (Uint8 j = 0; j < NUM_JUDGES; j++)
            {
                if (i == mJudges[j].mProPlayer)
                    base += mJudges[j].mProBias;
                if (i == mJudges[j].mConPlayer)
                    base -= mJudges[j].mConBias;
            }
            mScore[i][mCurrentHeat] = base;
        }
    }

    /** Give the player the medal of the result and show it, once. */
    void CreateMedal(EMedalType m)
    {
        if (mMedal1 == 0)
        {
            Career_GiveMedal(GLevel, m);
            mMedal1 = Medal_Create(m, 0, -5, 140, ONE / 2, 10);
        }
    }

    /**
     * Finish the heats not played, rank the entrants and draw the result with the player's
     * medal. The names for the second and the third place are those of the standings shown
     * last, which are wrong if heats were not played: a mistake of the original.
     */
    void WinLoseDisplay()
    {
        char buf[40];
        Sint32 our_placing;

        Mess_DeleteAll();
        while (mCurrentHeat < NUM_HEATS)
        {
            ScoreOpponents();
            mCurrentHeat++;
            for (Sint32 b = 0; b < NUM_COMPETITORS; b++)
            {
                Uint32 score0 = mScore[b][0];
                Uint32 score1 = mScore[b][1];
                Uint32 score2 = mScore[b][2];

                if (score0 < score1 && score0 < score2)
                    mTotalScore[b] = score1 + score2;
                else if (score1 < score0 && score1 < score2)
                    mTotalScore[b] = score0 + score2;
                else
                    mTotalScore[b] = score0 + score1;
            }
        }

        for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
            mPlacing[i] = i;
        for (Sint32 i = 1; i < NUM_COMPETITORS; i++)
        {
            Sint32 j = i;
            while (mTotalScore[mPlacing[j]] > mTotalScore[mPlacing[j - 1]])
            {
                Uint8 previous = mPlacing[j - 1];
                mPlacing[j - 1] = mPlacing[j];
                mPlacing[j] = previous;
                j--;
                if (j <= 0)
                    break;
            }
        }

        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
        for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
        {
            if (mPlacing[i] == our_skater_num)
                our_placing = i;
        }

        switch (our_placing)
        {
        case GoldPlace:
            Mess_DrawText(256, 40, "You win the Gold!", 0, 0, 256, 0);
            CreateMedal(MEDAL_GOLD);
            if (!mWinLoseCheer)
            {
                SFX_PlayX(SND_SCREAM3, NormalSoundVolume, 0);
                SFX_PlayX(SND_CROWDCHEER, NormalSoundVolume, 0);
                mWinLoseCheer = true;
            }
            break;
        case SilverPlace:
            Mess_DrawText(256, 40, "You win the Silver!", 0, 0, 256, 0);
            CreateMedal(MEDAL_SILVER);
            if (!mWinLoseCheer)
            {
                SFX_PlayX(SND_CROWDCHEER, NormalSoundVolume, 0);
                mWinLoseCheer = true;
            }
            break;
        case BronzePlace:
            Mess_DrawText(256, 40, "You win the Bronze!", 0, 0, 256, 0);
            CreateMedal(MEDAL_BRONZE);
            if (!mWinLoseCheer)
            {
                SFX_PlayX(SND_SCREAM3, NormalSoundVolume, 0);
                mWinLoseCheer = true;
            }
            break;
        default:
        {
            if (!mWinLoseCheer)
            {
                SFX_PlayX(SND_CROWDOW, NormalSoundVolume, 0);
                mWinLoseCheer = true;
            }
            Mess_DrawText(256, 40, "You lose!", 0, 0, 256, 0);

            Sint32 first;
            Sint32 second;
            Sint32 third;
            for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
            {
                if (mPlacing[0] == i)
                    first = i;
                if (mOrdering[1] == i)
                    second = i;
                if (mOrdering[2] == i)
                    third = i;
            }

            Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
            Mess_SetScale(160);
            sprintf(buf, "%s: 1st place", Stats[mCompetitorList[first]].Name);
            Mess_DrawText(256, 60, buf, 0, 0, 256, 0);
            sprintf(buf, "%s: 2nd place", Stats[mCompetitorList[second]].Name);
            Mess_DrawText(256, 70, buf, 0, 0, 256, 0);
            sprintf(buf, "%s: 3rd place", Stats[mCompetitorList[third]].Name);
            Mess_DrawText(256, 80, buf, 0, 0, 256, 0);

            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            sprintf(buf, "%dth", our_placing + 1);
            Mess_SetScale(ZOOM_OVERSIZE_SCALE);
            Mess_DrawText(256, 120, Stats[mCompetitorList[our_skater_num]].Name, 0, 0, 256, 0);
            Mess_DrawText(256, 150, buf, 0, 0, 256, 0);
            break;
        }
        }

        if (mMedal1 != 0)
        {
            mMedal1->AI();
            medal_mask = 0;
            if (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[GLevel] & ANY_MEDAL_MASK)
                medal_mask = 1 << GLevel;

            Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            if (GCareer.Options.MedalMessagesUsed[GSkater[0]->mSkaterType] ==
                (FirstCompetition | SecondCompetition | LastCompetition))
            {
                RaiseMedal();
                DrawMedalMessage(2);
            }
            else
            {
                switch ((GCareer.Options.MedalMessagesUsed[GSkater[0]->mSkaterType] &
                         medal_mask) ^ medal_mask)
                {
                case FirstCompetition:
                    DrawMedalMessage(0);
                    break;
                case SecondCompetition:
                    DrawMedalMessage(1);
                    break;
                case LastCompetition:
                    RaiseMedal();
                    DrawMedalMessage(2);
                    break;
                }
            }
            if (MedalShown() && !mFading)
                Front_PrintCentredPrompt(GameText.pContinue);
        }
        else if (MedalShown() && !mFading)
            Front_PrintCentredPrompt(GameText.pContinue);
    }

    /** Score the opponents as the standings open and run their timer. */
    void LadderLogic()
    {
        if (mLadderTimer == 0)
        {
            mLadderFullyDisplayed = false;
            ScoreOpponents();
            mLastLadderEntry = 0;
        }
        mLadderTimer++;
    }

    /** Draw the standings, revealing and sorting the entrants one by one. */
    void LadderDisplay()
    {
        char text_buf[45];
        Uint8 i;
        Uint8 a;
        Uint8 b;

        Mess_DeleteAll();
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
        sprintf(text_buf, "COMPETITION STANDINGS");
        Mess_DrawText(256, 40, text_buf, 0, 0, 256, 0);

        Mess_SetTextJustify(LEFTJUSTIFY);
        Mess_SetScale(120);
        sprintf(text_buf, "        Heat");
        Mess_DrawText(260, 50, text_buf, 0, 0, 256, 0);
        sprintf(text_buf, "1         2         3           Total");
        Mess_DrawText(260, 60, text_buf, 0, 0, 256, 0);

        Mess_SetScale(160);
        for (i = 0; i < NUM_COMPETITORS; i++)
        {
            sprintf(text_buf, "%s", Stats[mCompetitorList[mOrdering[i]]].Name);
            if (mOrdering[i] == our_skater_num)
                Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
            else
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            Mess_DrawText(90, i * 14 + 70, text_buf, 0, 0, 256, 0);
        }

        for (a = 0; a < NUM_HEATS; a++)
        {
            for (b = 0; b < NUM_COMPETITORS; b++)
            {
                if (b * LADDER_SCORE_TIME < mLadderTimer)
                {
                    if (mLadderTimer == b * LADDER_SCORE_TIME + 1)
                        SFX_PlayX(SND_LEADER5, NormalSoundVolume, 0);
                    if (mCurrentHeat == 0)
                        mTotalScore[mOrdering[b]] = mScore[mOrdering[b]][0];
                    else
                    {
                        Uint32 score0 = mScore[mOrdering[b]][0];
                        Uint32 score1 = mScore[mOrdering[b]][1];
                        Uint32 score2 = mScore[mOrdering[b]][2];

                        if (score0 < score1 && score0 < score2)
                            mTotalScore[mOrdering[b]] = score1 + score2;
                        else if (score1 < score0 && score1 < score2)
                            mTotalScore[mOrdering[b]] = score0 + score2;
                        else
                            mTotalScore[mOrdering[b]] = score0 + score1;
                    }
                }

                if (b != 0 && b * LADDER_SCORE_TIME < mLadderTimer)
                {
                    Sint32 temp_b = b;
                    while (mTotalScore[mOrdering[temp_b]] > mTotalScore[mOrdering[temp_b - 1]])
                    {
                        Uint8 previous = mOrdering[temp_b - 1];
                        mOrdering[temp_b - 1] = mOrdering[temp_b];
                        mOrdering[temp_b] = previous;
                        temp_b--;
                        if (temp_b <= 0)
                            break;
                    }
                }

                Sint32 dimness = 0;
                if (mCurrentHeat == NUM_HEATS - 1)
                {
                    if (mLadderTimer < (b + 1) * LADDER_SCORE_TIME && mLadderTimer >= b * LADDER_SCORE_TIME)
                        dimness = (mLadderTimer % LADDER_SCORE_TIME) * DimnessStep;
                    else if (mLadderTimer >= b * LADDER_SCORE_TIME)
                        dimness = MaxDimness;
                }

                Uint32 score0 = mScore[mOrdering[b]][0];
                Uint32 score1 = mScore[mOrdering[b]][1];
                Uint32 score2 = mScore[mOrdering[b]][2];
                Uint32 low_score = 0;
                if (score1 < score0 || score2 < score0)
                {
                    low_score = 2;
                    if (score1 <= score0 && score1 <= score2)
                        low_score = 1;
                }

                if (a == low_score)
                    Mess_SetRGB(GrayLevel - dimness, GrayLevel - dimness, GrayLevel - dimness, 0);
                else if (mOrdering[b] == our_skater_num)
                    Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
                else
                    Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);

                if (a < mCurrentHeat)
                {
                    sprintf(text_buf, "%d.%d", mScore[mOrdering[b]][a] / 10, mScore[mOrdering[b]][a] % 10);
                    Mess_DrawText(a * 60 + 250, b * 14 + 70, text_buf, 0, 0, 256, 0);
                }

                if (a == mCurrentHeat)
                {
                    if (b * LADDER_SCORE_TIME < mLadderTimer)
                    {
                        sprintf(text_buf, "%d.%d", mScore[mOrdering[b]][a] / 10, mScore[mOrdering[b]][a] % 10);
                    }
                    else
                    {
                        if (mOrdering[b] == our_skater_num)
                            Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
                        else
                            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
                        sprintf(text_buf, "-");
                    }
                    Mess_DrawText(a * 60 + 250, b * 14 + 70, text_buf, 0, 0, 256, 0);

                    if (mOrdering[b] == our_skater_num)
                        Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
                    else
                        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
                    if (b * LADDER_SCORE_TIME < mLadderTimer || mCurrentHeat != 0)
                        sprintf(text_buf, "%d.%d", mTotalScore[mOrdering[b]] / 10, mTotalScore[mOrdering[b]] % 10);
                    else
                        sprintf(text_buf, "-");
                    Mess_DrawText(450, b * 14 + 70, text_buf, 0, 0, 256, 0);
                }

                if (mCurrentHeat < a)
                {
                    sprintf(text_buf, "-");
                    Mess_DrawText(a * 60 + 250, b * 14 + 70, text_buf, 0, 0, 256, 0);
                }
            }
        }

        if (mLadderTimer > NUM_COMPETITORS * LADDER_SCORE_TIME)
            mLadderFullyDisplayed = true;
        else
            mLadderFullyDisplayed = false;
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        if (mLadderFullyDisplayed)
            Front_PrintCentredPrompt(GameText.pContinue);
    }

    /**
     * Let the judges score the player's heat by his points and bails and their tastes.
     *
     * The heat's score is the average of the three middle judges.
     */
    void ScorePlayer()
    {
        CBruce *pSkater = GSkater[0];
        Uint32 temp;
        Uint32 score;

        mJudgeFullyDisplayed = false;
        score = pSkater->mPanelData.mTotalScore;
        for (Sint32 i = 0; i < NUM_JUDGES; i++)
        {
            if (score > Levels[GLevel].GoldScore * 2)
            {
                temp = ((score - Levels[GLevel].GoldScore * 2) << FRACBITS) / (Levels[GLevel].GoldScore * 3);
                temp = ((PERFECT_SCORE - HOLYCOW_PLACE) * temp) >> FRACBITS;
                temp += HOLYCOW_PLACE;
            }
            else if (score > Levels[GLevel].GoldScore)
            {
                temp = ((score - Levels[GLevel].GoldScore) << FRACBITS) / Levels[GLevel].GoldScore;
                temp = ((HOLYCOW_PLACE - FIRST_PLACE) * temp) >> FRACBITS;
                temp += FIRST_PLACE;
            }
            else if (score > Levels[GLevel].SilverScore)
            {
                temp = ((score - Levels[GLevel].SilverScore) << FRACBITS) /
                       (Levels[GLevel].GoldScore - Levels[GLevel].SilverScore);
                temp = ((FIRST_PLACE - SECOND_PLACE) * temp) >> FRACBITS;
                temp += SECOND_PLACE;
            }
            else if (score > Levels[GLevel].BronzeScore)
            {
                temp = ((score - Levels[GLevel].BronzeScore) << FRACBITS) /
                       (Levels[GLevel].SilverScore - Levels[GLevel].BronzeScore);
                temp = ((SECOND_PLACE - THIRD_PLACE) * temp) >> FRACBITS;
                temp += THIRD_PLACE;
            }
            else
            {
                temp = (score << FRACBITS) / Levels[GLevel].BronzeScore;
                temp = ((THIRD_PLACE - BASE_SCORE) * temp) >> FRACBITS;
                temp += BASE_SCORE;
            }
            mJudgesScore[i] = temp;

            // From here on temp is what the judge takes off for the bails.
            temp = pSkater->mPanelData.mNumBails * (Rnd(BAIL_PENALTY_VARIANCE) + BAIL_PENALTY);
            if (temp > MAX_BAIL_PENALTY)
                temp = MAX_BAIL_PENALTY;
            if (temp >= mJudgesScore[i])
                mJudgesScore[i] = 0;
            else
                mJudgesScore[i] -= temp;
            if (mJudgesScore[i] > JUDGE_VARIANCE)
                mJudgesScore[i] -= Rnd(JUDGE_VARIANCE);

            if (mJudges[i].mProPlayer == our_skater_num)
                mJudgesScore[i] += mJudges[i].mProBias;
            if (mJudges[i].mConPlayer == our_skater_num && mJudgesScore[i] > mJudges[i].mConBias)
                mJudgesScore[i] -= mJudges[i].mConBias;

            if (mJudgesScore[i] < 0)
                mJudgesScore[i] = 0;
            if (mJudgesScore[i] > MAX_JUDGE_SCORE)
                mJudgesScore[i] = MAX_JUDGE_SCORE;
            if (score == 0)
                mJudgesScore[i] = 0;
        }

        mLowScore = 0;
        for (Sint32 i = 0; i < NUM_JUDGES; i++)
        {
            if (mJudgesScore[i] < mJudgesScore[mLowScore])
                mLowScore = i;
        }

        if (mLowScore == 0)
            mHighScore = 1;
        else
            mHighScore = 0;
        for (Sint32 i = 0; i < NUM_JUDGES; i++)
        {
            if (i != mLowScore && mJudgesScore[mHighScore] < mJudgesScore[i])
                mHighScore = i;
        }

        Sint32 average_score = 0;
        for (Sint32 i = 0; i < NUM_JUDGES; i++)
        {
            if (i != mLowScore && i != mHighScore)
                average_score += mJudgesScore[i];
        }
        average_score /= CountingJudgeCount;
        mScore[our_skater_num][mCurrentHeat] = average_score;
    }

    /** Score the player's heat as the judges' screen opens and run its timer. */
    void JudgeLogic()
    {
        if (mJudgeTimer == 0)
            ScorePlayer();
        mJudgeTimer++;
    }

    /**
     * Draw the five judges' scores, then the heat's score. The longest texts are one or two
     * characters longer than text_buf: a mistake of the original.
     */
    void JudgeDisplay()
    {
        char text_buf[15];

        Mess_DeleteAll();
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
        sprintf(text_buf, "HEAT %d OVER!", mCurrentHeat + 1);
        Mess_DrawText(256, 40, text_buf, 0, 0, 256, 0);
        Mess_DrawText(256, 70, "JUDGES SCORES", 0, 0, 256, 0);
        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
        Mess_SetTextJustify(LEFTJUSTIFY);

        Sint32 dimness = 0;
        if (mJudgeTimer > NUM_JUDGES * JUDGE_SCORE_TIME)
            dimness = (mJudgeTimer - NUM_JUDGES * JUDGE_SCORE_TIME) * DimnessStep;
        if (dimness > MaxDimness)
            dimness = MaxDimness;

        for (Sint32 i = 0; i < NUM_JUDGES; i++)
        {
            if (mJudgeTimer == i * JUDGE_SCORE_TIME + 1)
                SFX_PlayX(SND_LEADER5, NormalSoundVolume, 0);
            if (i * JUDGE_SCORE_TIME < mJudgeTimer)
                sprintf(text_buf, "JUDGE %d     %d.%d", i + 1, mJudgesScore[i] / 10, mJudgesScore[i] % 10);
            else
                sprintf(text_buf, "JUDGE %d", i + 1);
            if (i == mLowScore || i == mHighScore)
                Mess_SetRGB(GrayLevel - dimness, GrayLevel - dimness, GrayLevel - dimness, 0);
            else
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            Mess_DrawText(150, i * 20 + 90, text_buf, 0, 0, 256, 0);
        }

        if (dimness >= MaxDimness)
        {
            if (!mJudgeFullyDisplayed)
                SFX_PlayX(SND_SCORE4, NormalSoundVolume, 0);
            Mess_SetTextJustify(CENTREJUSTIFY);
            Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);

            Sint32 average_score = 0;
            for (Sint32 i = 0; i < NUM_JUDGES; i++)
            {
                if (i != mLowScore && i != mHighScore)
                    average_score += mJudgesScore[i];
            }
            average_score /= CountingJudgeCount;
            Mess_SetTextJustify(CENTREJUSTIFY);
            sprintf(text_buf, "HEAT %d SCORE - ", mCurrentHeat + 1);
            Mess_DrawText(200, 195, text_buf, 0, 0, 256, 0);
            sprintf(text_buf, "%d.%d", average_score / 10, average_score % 10);
            Mess_SetScale(ZOOM_OVERSIZE_SCALE);
            Mess_DrawText(335, 195, text_buf, 0, 0, 256, 0);
            mJudgeFullyDisplayed = true;
        }
        else
        {
            mJudgeFullyDisplayed = false;
        }
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Front_PrintCentredPrompt(GameText.pContinue);
    }

    /** Begin the next heat and report whether there is one. */
    bool NewHeat()
    {
        mLadderTimer = 0;
        mJudgeTimer = 0;
        mWinLoseCheer = false;
        mJudgeFullyDisplayed = false;
        mLadderFullyDisplayed = false;
        mCurrentHeat++;
        return mCurrentHeat < NUM_HEATS;
    }

    /** Report whether all three heats have been played. */
    bool IsOver() { return mCurrentHeat >= NUM_HEATS; }

    /** Report whether all the judges' scores are shown. */
    bool JudgeFullyDisplayed() { return mJudgeFullyDisplayed; }

    /** Report whether all the standings are shown. */
    bool LadderFullyDisplayed() { return mLadderFullyDisplayed; }

    /** A time by which everything on the judges' screen and in the standings is shown. */
    enum { FullyDisplayedTime = 1000 };

    /** Skip to the end of the judges' screen by running its timer past every score. */
    void FullyDisplayJudge() { mJudgeTimer = FullyDisplayedTime; }

    /** Skip to the end of the standings by running their timer past every entrant. */
    void FullyDisplayLadder() { mLadderTimer = FullyDisplayedTime; }

    /** Report whether the player's result has brought a medal. */
    bool GotMedal() { return mMedal1 != 0; }
};

/** The competition of the current level. */
CCompetition theCompetition;

/** Report whether the player has a medal from each of the three competitions. */
bool Competition_WonGame(void)
{
    Uint32 medal_count = 0;
    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition &&
            (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[i] & ANY_MEDAL_MASK))
            medal_count++;
    }
    return medal_count == CareerCompetitionCount;
}

/** Report whether the player has a gold medal from each of the three competitions. */
bool Competition_WonGameAllGold(void)
{
    Uint32 medal_count = 0;
    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition &&
            (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[i] & GOLD_MEDAL_MASK))
            medal_count++;
    }
    return medal_count == CareerCompetitionCount;
}

/** Report whether all three heats have been played. */
bool Competition_IsOver(void)
{
    return theCompetition.IsOver();
}

/** Reset the entrants, judges and scores and give the opponents random places. */
void Competition_Init(void)
{
    theCompetition.Reset();
}

/** Score the player's heat as the judges' screen opens and run its timer. */
void Competition_JudgeLogic(void)
{
    theCompetition.JudgeLogic();
}

/** Draw the five judges' scores, then the heat's score. */
void Competition_JudgeDisplay(void)
{
    theCompetition.JudgeDisplay();
}

/** Score the opponents as the standings open and run their timer. */
void Competition_LadderLogic(void)
{
    theCompetition.LadderLogic();
}

/** Draw the standings, revealing and sorting the entrants one by one. */
void Competition_LadderDisplay(void)
{
    theCompetition.LadderDisplay();
}

/**
 * Run the win-or-lose screen and choose the one that follows.
 *
 * @param Status  Receives the next paused-game state.
 * @param Activated  Nonzero once the player confirms the screen.
 */
void Competition_WinLoseLogic(EPausedStatus &Status, Sint32 &Activated)
{
    theCompetition.WinLoseLogic(Status, Activated);
}

/** Rank the entrants and draw the result with the player's medal. */
void Competition_WinLoseDisplay(void)
{
    theCompetition.WinLoseDisplay();
}

/** Report whether all the judges' scores are shown. */
bool Competition_JudgeFullyDisplayed(void)
{
    return theCompetition.JudgeFullyDisplayed();
}

/** Report whether all the standings are shown. */
bool Competition_LadderFullyDisplayed(void)
{
    return theCompetition.LadderFullyDisplayed();
}

/** Skip to the end of the judges' screen by running its timer past every score. */
void Competition_FullyDisplayJudge(void)
{
    theCompetition.FullyDisplayJudge();
}

/** Skip to the end of the standings by running their timer past every entrant. */
void Competition_FullyDisplayLadder(void)
{
    theCompetition.FullyDisplayLadder();
}

/** Begin the next heat and report whether there is one. */
bool Competition_NewHeat(void)
{
    return theCompetition.NewHeat();
}

/** Scroll and draw the text about the level and the heat. */
void Competition_MarqueeDisplay(void)
{
    theCompetition.MarqueeDisplay();
}

/** Compose the text about the level and the heat; before the first heat reset the competition. */
void Competition_ResetMarquee(void)
{
    theCompetition.ResetMarquee();
}

/**
 * Run the screen after all medals and choose the one that follows.
 *
 * @param Status  Receives the next paused-game state.
 * @param Activated  Nonzero once the player confirms the screen.
 */
void Competition_EndGameLogic(EPausedStatus &Status, Sint32 &Activated)
{
    theCompetition.EndGameLogic(Status, Activated);
}

/** Draw the message for medals from all three competitions, and the medals. */
void Competition_EndGameDisplay(void)
{
    theCompetition.EndGameDisplay();
}
