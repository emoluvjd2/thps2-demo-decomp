// A competition: its entrants, judges, scores and medals.
#ifndef CCOMPETITION_INC_H
#define CCOMPETITION_INC_H

#include <STRINGS.H>
#include "COMPETITION.h"
#include "TYPES.h"
#include "CCLASS.h"
#include "CAREER.h"
#include "FRONT.h"
#include "STATS.h"
#include "GLEVEL.h"
#include <STDIO.H>

struct CPowerUp;

enum { NUM_COMPETITORS = 8, NUM_JUDGES = 5, NUM_HEATS = 3 };

/** One entrant and what the judges gave. */
struct CCompetitor : CClass
{
    /** What the numbers of an entrant hold while there is none. */
    enum { NoPlayer = 0xFF, NoSkater = 0xFF, NoPlace = 0xFF };

    Sint32 IsHuman;
    /** Pad of the player, or NoPlayer. Nothing reads it. */
    Uint8 mPad;
    Uint8 mCharacter;
    Uint8 mCostume;
    Uint8 mPlacing;
    /** Number of the player, or NoPlayer. */
    Uint8 mPlayer;
    Uint16 mScore[NUM_HEATS];
    Uint16 mTotalScore;
};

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

/** Owns the entrants, judge results, medals and marquee of a competition. */
struct CCompetition : CClass
{
    CCompetitor mCompetitors[NUM_COMPETITORS];
    Uint8 mNumHumans;
    Uint32 mJudgeTimer;
    Uint32 mLadderTimer;
    Sint32 mWinLoseTimer;
    bool mWinLoseCheer;
    Uint8 mLastLadderEntry;
    bool mJudgeFullyDisplayed;
    bool mLadderFullyDisplayed;
    CJudge mJudges[NUM_JUDGES];
    Sint16 mJudgesScore[NUM_JUDGES];
    Uint8 mHighScore;
    Uint8 mLowScore;
    Uint8 mOrdering[NUM_COMPETITORS];
    Uint8 mCurrentHeat;
    Uint8 mCurrentCompetitor;
    Uint8 mPreviousCompetitor;
    /** Bit of this level, once it has given the player a medal. */
    Sint32 medal_mask;
    /** Never used. */
    Sint32 mUnused[2];
    Sint32 mPrizeMoney;
    CPowerUp *mMedal1;
    CPowerUp *mMedal2;
    CPowerUp *mMedal3;
    char *mMarqueeText;
    char mMarqueeTextBuf[75];
    Uint32 mMarqueeTimer;
    bool mIntroSounded;
    bool mFading;
    bool mCashGiven;

    /** Start with no medals on the screen. */
    CCompetition()
    {
        mMedal1 = 0;
        mMedal2 = 0;
        mMedal3 = 0;
    }

    /** Enter the skaters of a new competition, clear the scores and give the judges their favorites. */
    void Reset();
    /** Give each entrant without a player a different place at random, which decides his scores. */
    void NewRound();
    /** Let the judges score one entrant's heat. */
    void CalcJudgeScores(Uint8 competitor);
    /** Score the heat for an entrant without a player. */
    void CalcLadderScores(Uint8 competitor_num);
    /** Score the heat as the judges' screen opens and run its timer. */
    void JudgeLogic();
    /** Draw the five judges' scores, then the heat's score. */
    void JudgeDisplay();
    /** Draw the texts of a heat's introduction. */
    void MarqueeDisplay();
    /** Put the entrants in order of their total scores, best first. */
    void CalcPlacing();
    /** Draw the standings, revealing the entrants one by one. */
    void LadderDisplay();
    /** Run the win-or-lose screen and go to the next one once Activated. */
    void WinLoseLogic(EPausedStatus &Status, Sint32 &Activated);
    /** Draw the result with the player's medal. */
    void WinLoseDisplay();
    /** Run the screen after all medals and go to the next one once Activated. */
    void EndGameLogic(EPausedStatus &Status, Sint32 &Activated);
    /** Draw the message for all medals, and the medals. */
    void EndGameDisplay();
    /** Go on to the next player of the heat, if there is one. */
    bool NextPlayer();

    /** Give the player a medal, count the prize money and show the medal. */
    void CreateMedal(EMedalType m);
    /** Remove the medals from the screen. */
    void KillMedal();
    /** Report whether the medal has been on the screen long enough, or there is none. */
    bool MedalShown();
    /** Show the prize money and add it to the skater's cash once. */
    void ShowCash(Sint32 cash);

    /** Report whether all heats have finished. */
    bool IsOver()
    {
        if (mCurrentHeat < NUM_HEATS) return false;
        return true;
    }

    /** Report whether all the judges' scores are shown. */
    bool JudgeFullyDisplayed() { return mJudgeFullyDisplayed; }

    /** Report whether all the standings are shown. */
    bool LadderFullyDisplayed() { return mLadderFullyDisplayed; }

    /** A time by which everything on the judges' screen and in the standings is shown. */
    enum { FullyDisplayedTime = 1000 };

    /** Skip to the end of the judges' screen. */
    void FullyDisplayJudge() { mJudgeTimer = FullyDisplayedTime; }

    /** Skip to the end of the standings. */
    void FullyDisplayLadder() { mLadderTimer = FullyDisplayedTime; }

    /** Score the entrants without a player as the standings open and run their timer. */
    void LadderLogic()
    {
        if (mLadderTimer == 0)
        {
            mLadderFullyDisplayed = false;
            for (Uint8 i = 0; i < NUM_COMPETITORS; i++)
            {
                CalcLadderScores(i);
            }
            mLastLadderEntry = 0;
        }
        mLadderTimer++;
    }

    /** Let the screens of the next heat start from the beginning. */
    void ResetScreens()
    {
        mWinLoseTimer = 0;
        mLadderTimer = 0;
        mJudgeTimer = 0;
        mWinLoseCheer = false;
        mJudgeFullyDisplayed = false;
        mLadderFullyDisplayed = false;
    }

    /** Compose the level, city and heat for the marquee. The first player's first heat starts a new competition. */
    void ResetMarquee()
    {
        if (mCurrentHeat == 0 && mCurrentCompetitor == 0) Reset();
        mMarqueeTimer = 0;
        mMarqueeText = 0;
        sprintf(mMarqueeTextBuf, "%s %s - HEAT %d", Levels[GLevel].pLevelName, Levels[GLevel].pCityName, mCurrentHeat + 1);
        mMarqueeText = mMarqueeTextBuf;
    }

    /**
     * Let the marquee say that something is being loaded. Nothing calls this. The
     * text was in the program; the name and what is done with it are a best guess.
     */
    void ShowLoading() { mMarqueeText = "loading"; }

    /** Begin the next heat and report whether there is one. */
    bool NewHeat()
    {
        ResetScreens();
        return ++mCurrentHeat < NUM_HEATS;
    }

    /** Names of the object files the trigger files of the levels ask for. */
    Sint32 mSpoolIndex;
    char mSpoolList[15][15];

    /** Remember the object file of a level in a contest of several players. */
    void TrackSpoolIn(char *name)
    {
        if (Competition_InMultiplayerContest)
        {
            strcpy(mSpoolList[mSpoolIndex], name);
            mSpoolIndex++;
        }
    }
};

extern CCompetition TheCompetition;

#endif // CCOMPETITION_INC_H
