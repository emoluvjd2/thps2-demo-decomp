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
#include "DBAPI.h"
#include "STARTSCREEN.h"
#include "FRONTSTATUS.h"
#include "FRONTEND2STATE.h"
#include "CAMERAAPI.h"
#include "TRIG.h"
#include <STRINGS.H>
#include "PSXREGION.h"
#include "PLAYERSELECT.h"
#include "PLAYERSELECT_DATA.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "M3DMATHS.h"
#include "LEVELEDITOR.h"
#include "SPOOL.h"
#include "SCREENTOOLS.h"
#include "MENU.h"

/** The entrants, the judges and the heats of a competition. */
enum { NUM_COMPETITORS = 8, NUM_JUDGES = 5, NUM_HEATS = 3 };

/** Set when the heat goes on to another player, whose skater must be loaded. */
Sint32 Competition_NeedToLoadNewSkater = 0;

/** Finishing places that bring a medal. */
enum { GoldPlace = 0, SilverPlace = 1, BronzePlace = 2 };

/** Limits of what a judge gives, in tenths of a point. */
enum {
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
enum { CareerHolyCowScore = 975, CareerFirstScore = 920, CareerSecondScore = 870, CareerThirdScore = 820, CareerLastScore = 520 };

/** The higher ones of Roswell, the last competition of the first game. */
enum { RoswellHolyCowScore = 975, RoswellFirstScore = 935, RoswellSecondScore = 910, RoswellThirdScore = 860, RoswellLastScore = 770 };

/** Levels of the first game with its first two competitions. */
enum { SkateParkLevel = 3, BurnsideLevel = 6 };

/**
 * Bits of the competitions that have a message. They are levels of the first
 * game, whose next levels the messages name.
 */
enum { FirstCompetition = 1 << SkateParkLevel, SecondCompetition = 1 << BurnsideLevel, LastCompetition = 1 << RoswellLevel };

/** Up to three lines of a medal milestone message; a null line is skipped. */
struct SMedalMessage
{
    char *Line1;
    char *Line2;
    char *Line3;
};

/** Messages for the first, the second and the last competition medal. */
SMedalMessage MedalMessage[NUMCOMPETITIONS] = {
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
 * Background of the menu that asks for the number of players in a contest. It shows
 * nothing. The names of this class and the next are a best guess.
 */
struct ContestPlayersScreen : ScreenElementList
{
    /** Create the empty screen. */
    ContestPlayersScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome) {}
    /** Destroy the font. */
    ~ContestPlayersScreen() {}
    /** Nothing moves. */
    void update() {}
    /** Nothing depends on the choice. */
    void refresh() {}

    Font mFont;
};

/** Background of the menu that asks how hard a contest is. It shows nothing. */
struct ContestDifficultyScreen : ScreenElementList
{
    /** Create the empty screen. */
    ContestDifficultyScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome) {}
    /** Destroy the font. */
    ~ContestDifficultyScreen() {}
    /** Nothing moves. */
    void update() {}
    /** Nothing depends on the choice. */
    void refresh() {}

    Font mFont;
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

/** One entrant and what the judges gave. */
struct CCompetitor : CClass
{
    /** What the numbers of an entrant hold while there is none. */
    enum { NoPlayer = 0xFF, NoSkater = 0xFF, NoPlace = 0xFF };

    Sint32 IsHuman;
    /** Pad of the player, or NoPlayer. Nothing reads it. */
    Uint8 mPad;
    Uint8 mCharacter;
    Uint8 mPlacing;
    /** Number of the player, or NoPlayer. */
    Uint8 mPlayer;
    Uint16 mScore[NUM_HEATS];
    Uint16 mTotalScore;
};

/** Draw the message for a medal under it: 0 for the first competition, 1 for the second, 2 for the last. */
#define DrawMedalMessage(medal)                                                                    \
    {                                                                                              \
        if (MedalMessage[medal].Line1 != 0) Mess_DrawText(256, 155, MedalMessage[medal].Line1, 0); \
        if (MedalMessage[medal].Line2 != 0) Mess_DrawText(256, 175, MedalMessage[medal].Line2, 0); \
        if (MedalMessage[medal].Line3 != 0) Mess_DrawText(256, 195, MedalMessage[medal].Line3, 0); \
    }

/** Raise the medal and calm its wobble, to show it with the message for the last medal. */
#define RaiseMedal()                                                  \
    {                                                                 \
        mMedal1->mMaxWobbleAmplitude = mMedal1->mWobbleAmplitude = 2; \
        mMedal1->mPos.vy = mMedal1->mOrgPos.vy - 5 * ONE;             \
    }

/** The scale of the text that sends the next player off grows between these. */
enum { MinMarqueeScale = 50, MaxMarqueeScale = 350 };

/**
 * The marquee moves this many pixels in a frame and comes in again after so many. The text
 * that sends the player off changes from "get ready" to "go" on the way.
 */
enum { MarqueeStep = 5, MarqueeLength = 768, MarqueeGoTime = 600 };

/** Whether several players share a contest. */
bool Competition_InMultiplayerContest;

/** Region with the animations of the skaters in a contest. */
static Sint32 ContestAnimRegion;

/** Stands in CompetitionEntrants for a skater without a player. */
enum { ComputerEntrant = -1 };

/**
 * Who enters a competition of one to eight players, in turn: a player's number,
 * or -1 for a skater without a player.
 */
static const Sint32 CompetitionEntrants[NUM_COMPETITORS][NUM_COMPETITORS] = {
    {0, -1, -1, -1, -1, -1, -1, -1},
    {0, -1, -1, -1, 1, -1, -1, -1},
    {0, -1, -1, 1, -1, -1, 2, -1},
    {0, -1, 1, -1, 2, -1, 3, -1},
    {0, -1, 1, 2, -1, 3, 4, -1},
    {0, -1, 1, 2, -1, 3, 4, 5},
    {0, 1, 2, -1, 3, 4, 5, 6},
    {0, 1, 2, 3, 4, 5, 6, 7},
};

/** Owns the entrants, judge results, medals and marquee of a competition. */
struct CCompetition : CClass
{
    CCompetitor mCompetitors[NUM_COMPETITORS];
    Uint8 mNumHumans;
    Uint32 mJudgeTimer;
    Uint32 mLadderTimer;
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
    CPowerUp *mMedal1;
    CPowerUp *mMedal2;
    CPowerUp *mMedal3;
    char *mMarqueeText;
    char mMarqueeTextBuf[75];
    Uint32 mMarqueeTimer;
    bool mFading;

    /** Start with no medals on the screen. */
    CCompetition()
    {
        mMedal1 = 0;
        mMedal2 = 0;
        mMedal3 = 0;
    }

    /** Give each skater without a player a different finishing place at random. */
    void NewRound()
    {
        for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
            mCompetitors[i].mPlacing = CCompetitor::NoPlace;

        for (Uint8 left = NUM_COMPETITORS - mNumHumans; left > 0; left--)
        {
            Uint8 pick = Rnd(left);
            for (Uint8 i = 0; i < NUM_COMPETITORS; i++)
            {
                if (!mCompetitors[i].IsHuman && mCompetitors[i].mPlacing == CCompetitor::NoPlace)
                {
                    if (pick == 0)
                    {
                        mCompetitors[i].mPlacing = left - 1;
                        i = NUM_COMPETITORS;
                    }
                    pick--;
                }
            }
        }
    }

    /**
     * Start from the first heat: enter the players and the first of the other skaters,
     * clear the scores and give the judges their favorites.
     */
    void Reset()
    {
        Sint32 used[SkaterStatsCount];

        printf("resetting contest \n");
        mJudgeTimer = 0;
        mLadderTimer = 0;
        mWinLoseCheer = false;
        mFading = false;
        Utils_InitialRand(Vblanks);

        mNumHumans = 1;
        if (Competition_InMultiplayerContest)
            mNumHumans = MultiPlayerListCount;
        else
        {
            MultiPlayerListCount = 1;
            MultiPlayerList[0] = SelectedSkater;
        }

        for (Sint32 i = 0; i < SkaterStatsCount; i++)
            used[i] = 0;
        for (Sint32 i = 0; i < mNumHumans; i++)
            used[MultiPlayerList[i]] = 1;

        for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
        {
            Sint32 player = CompetitionEntrants[MultiPlayerListCount - 1][i];
            if (player == ComputerEntrant)
            {
                mCompetitors[i].IsHuman = false;
                mCompetitors[i].mCharacter = CCompetitor::NoSkater;
                for (Sint32 skater = 0; skater < SkaterStatsCount; skater++)
                {
                    if (!used[skater])
                    {
                        mCompetitors[i].mCharacter = skater;
                        used[skater] = 1;
                        break;
                    }
                }
                mCompetitors[i].mPad = CCompetitor::NoPlayer;
                mCompetitors[i].mPlayer = player;
            }
            else
            {
                mCompetitors[i].IsHuman = true;
                mCompetitors[i].mCharacter = MultiPlayerList[player];
                mCompetitors[i].mPad = player % 2;
                mCompetitors[i].mPlayer = player;
            }
            for (Uint8 heat = 0; heat < NUM_HEATS; heat++)
                mCompetitors[i].mScore[heat] = 0;
            mCompetitors[i].mTotalScore = 0;
            mOrdering[i] = i;
        }

        mCurrentHeat = 0;
        mCurrentCompetitor = 0;
        SelectedSkater = mCompetitors[0].mCharacter;
        NewRound();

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
        printf("contest was reset\n");
    }

    /** Choose the text that the marquee shows. */
    void SetMarqueeText(char *Text) { mMarqueeText = Text; }

    /** Compose the level, city and heat for the marquee; the first player's first heat starts a new competition. */
    void ResetMarquee()
    {
        if (mCurrentHeat == 0 && mCurrentCompetitor == 0) Reset();
        mMarqueeTimer = 0;
        mMarqueeText = 0;
        sprintf(mMarqueeTextBuf, "%s %s - HEAT %d", Levels[GLevel].pLevelName, Levels[GLevel].pCityName, mCurrentHeat + 1);
        SetMarqueeText(mMarqueeTextBuf);
    }

    /**
     * Draw the texts of a heat's introduction: the level, city and heat scroll by
     * below. With several players a growing line above tells who is next.
     */
    void MarqueeDisplay()
    {
        char text[24];

        if (mMarqueeText != 0)
        {
            if (mNumHumans > 1)
            {
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
                Sint32 scale = mMarqueeTimer * 2;
                if (scale < MinMarqueeScale) scale = MinMarqueeScale;
                if (scale > MaxMarqueeScale) scale = MaxMarqueeScale;
                Mess_SetScale(scale);
                Mess_SetTextJustify(CENTREJUSTIFY);
                if (mMarqueeTimer > MarqueeGoTime)
                {
                    Mess_SetRGB(122, 255, 122, 0);
                    sprintf(text, "PLAYER %d GO!", mCompetitors[mCurrentCompetitor].mPlayer + 1);
                }
                else
                {
                    Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
                    sprintf(text, "PLAYER %d GET READY!", mCompetitors[mCurrentCompetitor].mPlayer + 1);
                }
                Mess_DrawText(256, 120, text, 0);
            }

            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            Mess_SetTextJustify(LEFTJUSTIFY);
            if (mMarqueeTimer > MarqueeLength) mMarqueeTimer = 0;
            Mess_DrawText(SCREENWIDTH - mMarqueeTimer, 200, mMarqueeText, 0);
            mMarqueeTimer += MarqueeStep;
        }
    }

    /** Let the screens of the next heat start from the beginning. */
    void ResetScreens()
    {
        mLadderTimer = 0;
        mJudgeTimer = 0;
        mWinLoseCheer = false;
        mJudgeFullyDisplayed = false;
        mLadderFullyDisplayed = false;
    }

    /** Load the model of the skater whose turn it is, to be moved by the animations that are loaded. */
    void LoadSkater() { GSkaterRegion[0] = Spool_GetReducedSkater(Stats[mCompetitors[mCurrentCompetitor].mCharacter].Costumes[0].PSXName, ContestAnimRegion); }

    /** Take the skater who has just had his turn out of memory and load the one whose turn it is. */
    void LoadNewSkater()
    {
        Db_Reset();
        printf("db_reset\n");
        Spool_ClearPSX(Stats[mCompetitors[mPreviousCompetitor].mCharacter].Costumes[0].PSXName);
        printf("skater cleared \n");
        Spool_ClearPSX("sk2anim");
        printf("anims cleared \n");
        ContestAnimRegion = Spool_GetReducedAnim("sk2anim", 1);
        printf("new anims loaded \n");
        LoadSkater();
        printf("new skater loaded \n");
        GSkater[0]->mSkaterType = SelectedSkater = mCompetitors[mCurrentCompetitor].mCharacter;
        printf("trying to load new skater %s for contest \n", Stats[mCompetitors[mCurrentCompetitor].mCharacter].Costumes[0].PSXName);
        Db_Init(0, 0);
    }

    /**
     * Go on to the next player of the heat. The end of the list is tested too late,
     * so that one entrant beyond it is looked at: a mistake of the original.
     *
     * @return Whether there was one; otherwise the first player comes next.
     */
    bool NextPlayer()
    {
        bool more;

        mPreviousCompetitor = mCurrentCompetitor;
        do
        {
            mCurrentCompetitor++;
        } while (!mCompetitors[mCurrentCompetitor].IsHuman && mCurrentCompetitor < NUM_COMPETITORS);

        printf("current competitor %d\n", mCurrentCompetitor);
        ResetScreens();
        if (mCurrentCompetitor >= NUM_COMPETITORS)
        {
            mCurrentCompetitor = 0;
            more = false;
        }
        else
        {
            more = true;
        }
        if (mCurrentCompetitor != mPreviousCompetitor) Competition_NeedToLoadNewSkater = 1;
        return more;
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
        if (mMedal1 != 0 && mMedal1->mTimer < MedalFrames) return false;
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
            Mess_DrawText(256, 40, "You scored all golds!", 0);
            Mess_DrawText(256, 60, "Your are the top pro skater.", 0);
            Mess_DrawText(256, 80, "Congratulations!", 0);
            Mess_DrawText(256, 180, "Watch this, then get off your", 0);
            Mess_DrawText(256, 200, "couch and go skate!", 0);
            if (mMedal1 == 0) mMedal1 = Medal_Create(MEDAL_GOLD, -30, 5, 140, 3 * ONE / 8, 3);
            if (mMedal2 == 0) mMedal2 = Medal_Create(MEDAL_GOLD, 0, 5, 140, 3 * ONE / 8, 3);
            if (mMedal3 == 0) mMedal3 = Medal_Create(MEDAL_GOLD, 30, 5, 140, 3 * ONE / 8, 3);
        }
        else
        {
            Mess_DrawText(256, 40, "Your third medal.. Good going!", 0);
            Mess_DrawText(256, 60, "You just might become", 0);
            Mess_DrawText(256, 80, "an average skater.", 0);
            Mess_DrawText(256, 180, "pro skaters get all golds...", 0);

            EMedalType m[NUMCOMPETITIONS];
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
            if (mMedal1 == 0) mMedal1 = Medal_Create(m[0], -30, 5, 140, 5 * ONE / 16, 5);
            if (mMedal2 == 0) mMedal2 = Medal_Create(m[1], 0, 5, 140, 5 * ONE / 16, 5);
            if (mMedal3 == 0) mMedal3 = Medal_Create(m[2], 30, 5, 140, 5 * ONE / 16, 5);
        }
        mMedal1->AI();
        mMedal2->AI();
        mMedal3->AI();
        if (MedalShown() && !mFading) Front_PrintCentredPrompt(GameText.pContinue);
    }

    /**
     * Run the win-or-lose screen and go to the next one once Activated.
     *
     * A medal that completes the three starts the fade to a movie, after which the
     * screen about a new level comes; the screen for all three medals is never shown.
     * Other medals lead to the save, a finish without a medal to the end of the run.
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
                Status = STATUS_NEWLEVEL;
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

    /** Score the heat for an entrant without a player, by the preset place and the judges' tastes. */
    void CalcLadderScores(Uint8 competitor_num)
    {
        if (!mCompetitors[competitor_num].IsHuman)
        {
            Uint16 base;
            if (mCompetitors[competitor_num].mPlacing == GoldPlace)
                base = FIRST_PLACE;
            else if (mCompetitors[competitor_num].mPlacing == SilverPlace)
                base = SECOND_PLACE;
            else if (mCompetitors[competitor_num].mPlacing == BronzePlace)
                base = THIRD_PLACE;
            else
                base = LAST_PLACE + Rnd(THIRD_PLACE - LAST_PLACE);
            base -= Rnd(HEAT_VARIANCE);
            for (Uint8 i = 0; i < NUM_JUDGES; i++)
            {
                if (competitor_num == mJudges[i].mProPlayer) base += mJudges[i].mProBias;
                if (competitor_num == mJudges[i].mConPlayer) base -= mJudges[i].mConBias;
            }
            mCompetitors[competitor_num].mScore[mCurrentHeat] = base;
        }
    }

    /** Score the heat for all the entrants without a player. */
    void ScoreOpponents()
    {
        for (Uint8 i = 0; i < NUM_COMPETITORS; i++)
            CalcLadderScores(i);
    }

    /** Give the player the medal of the result and show it, once. */
    void CreateMedal(EMedalType m)
    {
        if (mMedal1 == 0)
        {
            if (GGame == GAME_CAREER)
            {
                GSkater[0]->mSessionMedals = 1;
                Career_GiveMedal(GLevel, m);
            }
            mMedal1 = Medal_Create(m, 0, -5, 140, ONE / 2, 10);
        }
    }

    /**
     * Finish the heats not played, rank the entrants and draw the result with the player's
     * medal. The names of the winners are those of the standings shown last, which are wrong
     * if heats were not played: a mistake of the original.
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
                Uint32 score0 = mCompetitors[b].mScore[0];
                Uint32 score1 = mCompetitors[b].mScore[1];
                Uint32 score2 = mCompetitors[b].mScore[2];

                if (score0 < score1 && score0 < score2)
                    mCompetitors[b].mTotalScore = score1 + score2;
                else if (score1 < score0 && score1 < score2)
                    mCompetitors[b].mTotalScore = score0 + score2;
                else
                    mCompetitors[b].mTotalScore = score0 + score1;
            }
        }

        for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
            mCompetitors[i].mPlacing = i;
        for (Sint32 i = 1; i < NUM_COMPETITORS; i++)
        {
            Sint32 j = i;
            while (mCompetitors[mCompetitors[j].mPlacing].mTotalScore > mCompetitors[mCompetitors[j - 1].mPlacing].mTotalScore)
            {
                Uint8 previous = mCompetitors[j - 1].mPlacing;
                mCompetitors[j - 1].mPlacing = mCompetitors[j].mPlacing;
                mCompetitors[j].mPlacing = previous;
                j--;
                if (j <= 0) break;
            }
        }

        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
        if (Competition_InMultiplayerContest)
            our_placing = mCompetitors[mCurrentCompetitor].mPlacing;
        else
        {
            for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
            {
                if (mOrdering[i] == 0) our_placing = i;
            }
        }

        switch (our_placing)
        {
        case GoldPlace:
            Mess_DrawText(256, 40, "You win the Gold!", 0);
            CreateMedal(MEDAL_GOLD);
            if (!mWinLoseCheer)
            {
                SFX_PlayX(SND_LEVELCHEER, NormalSoundVolume, 0);
                SFX_PlayX(SND_CROWDCHEER, NormalSoundVolume, 0);
                mWinLoseCheer = true;
            }
            break;
        case SilverPlace:
            Mess_DrawText(256, 40, "You win the Silver!", 0);
            CreateMedal(MEDAL_SILVER);
            if (!mWinLoseCheer)
            {
                SFX_PlayX(SND_LEVELCHEER, NormalSoundVolume, 0);
                SFX_PlayX(SND_CROWDCHEER, NormalSoundVolume, 0);
                mWinLoseCheer = true;
            }
            break;
        case BronzePlace:
            Mess_DrawText(256, 40, "You win the Bronze!", 0);
            CreateMedal(MEDAL_BRONZE);
            if (!mWinLoseCheer)
            {
                SFX_PlayX(SND_LEVELCHEER, NormalSoundVolume, 0);
                SFX_PlayX(SND_CROWDCHEER, NormalSoundVolume, 0);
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
            Mess_DrawText(256, 40, "You lose!", 0);

            Sint32 first;
            Sint32 second;
            Sint32 third;
            for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
            {
                if (mOrdering[0] == i) first = i;
                if (mOrdering[1] == i) second = i;
                if (mOrdering[2] == i) third = i;
            }

            Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
            Mess_SetScale(160);
            sprintf(buf, "%s: 1st place", Stats[mCompetitors[first].mCharacter].Name);
            Mess_DrawText(256, 60, buf, 0);
            sprintf(buf, "%s: 2nd place", Stats[mCompetitors[second].mCharacter].Name);
            Mess_DrawText(256, 70, buf, 0);
            sprintf(buf, "%s: 3rd place", Stats[mCompetitors[third].mCharacter].Name);
            Mess_DrawText(256, 80, buf, 0);

            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            sprintf(buf, "%dth", our_placing + 1);
            Mess_SetScale(ZOOM_OVERSIZE_SCALE);
            Mess_DrawText(256, 120, Stats[mCompetitors[0].mCharacter].Name, 0);
            Mess_DrawText(256, 150, buf, 0);
            break;
        }
        }

        if (mMedal1 != 0)
        {
            mMedal1->AI();
            medal_mask = 0;
            if (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[GLevel] & ANY_MEDAL_MASK) medal_mask = 1 << GLevel;

            Mess_SetScale(ZOOM_FULLSIZE_SCALE);
            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            if (GCareer.Options.MedalMessagesUsed[GSkater[0]->mSkaterType] == (FirstCompetition | SecondCompetition | LastCompetition))
            {
                RaiseMedal();
                DrawMedalMessage(2);
            }
            else
            {
                switch ((GCareer.Options.MedalMessagesUsed[GSkater[0]->mSkaterType] & medal_mask) ^ medal_mask)
                {
                case FirstCompetition: DrawMedalMessage(0); break;
                case SecondCompetition: DrawMedalMessage(1); break;
                case LastCompetition:
                    RaiseMedal();
                    DrawMedalMessage(2);
                    break;
                }
            }
            if (MedalShown() && !mFading) Front_PrintCentredPrompt(GameText.pContinue);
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
        char next[20];
        Uint8 i;
        Uint8 a;
        Uint8 b;

        Mess_DeleteAll();
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
        sprintf(text_buf, "COMPETITION STANDINGS");
        Mess_DrawText(256, 40, text_buf, 0);

        Mess_SetTextJustify(LEFTJUSTIFY);
        Mess_SetScale(120);
        sprintf(text_buf, "        Heat");
        Mess_DrawText(260, 50, text_buf, 0);
        sprintf(text_buf, "1         2         3           Total");
        Mess_DrawText(260, 60, text_buf, 0);

        Mess_SetScale(160);
        for (i = 0; i < NUM_COMPETITORS; i++)
        {
            sprintf(text_buf, "%s", Stats[mCompetitors[mOrdering[i]].mCharacter].Name);
            if (mOrdering[i] == mCurrentCompetitor)
                Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
            else
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            Mess_DrawText(90, i * 14 + 70, text_buf, 0);
        }

        for (a = 0; a < NUM_HEATS; a++)
        {
            for (b = 0; b < NUM_COMPETITORS; b++)
            {
                if (b * LADDER_SCORE_TIME < mLadderTimer)
                {
                    if (mLadderTimer == b * LADDER_SCORE_TIME + 1) SFX_PlayX(SND_LEADER5, NormalSoundVolume, 0);
                    if (mCurrentHeat == 0)
                        mCompetitors[mOrdering[b]].mTotalScore = mCompetitors[mOrdering[b]].mScore[0];
                    else
                    {
                        Uint32 score0 = mCompetitors[mOrdering[b]].mScore[0];
                        Uint32 score1 = mCompetitors[mOrdering[b]].mScore[1];
                        Uint32 score2 = mCompetitors[mOrdering[b]].mScore[2];

                        if (score0 < score1 && score0 < score2)
                            mCompetitors[mOrdering[b]].mTotalScore = score1 + score2;
                        else if (score1 < score0 && score1 < score2)
                            mCompetitors[mOrdering[b]].mTotalScore = score0 + score2;
                        else
                            mCompetitors[mOrdering[b]].mTotalScore = score0 + score1;
                    }
                }

                if (b != 0 && b * LADDER_SCORE_TIME < mLadderTimer)
                {
                    Sint32 temp_b = b;
                    while (mCompetitors[mOrdering[temp_b]].mTotalScore > mCompetitors[mOrdering[temp_b - 1]].mTotalScore)
                    {
                        Uint8 previous = mOrdering[temp_b - 1];
                        mOrdering[temp_b - 1] = mOrdering[temp_b];
                        mOrdering[temp_b] = previous;
                        temp_b--;
                        if (temp_b <= 0) break;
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

                Uint32 score0 = mCompetitors[mOrdering[b]].mScore[0];
                Uint32 score1 = mCompetitors[mOrdering[b]].mScore[1];
                Uint32 score2 = mCompetitors[mOrdering[b]].mScore[2];
                Uint32 low_score = 0;
                if (score1 < score0 || score2 < score0)
                {
                    low_score = 2;
                    if (score1 <= score0 && score1 <= score2) low_score = 1;
                }

                if (a == low_score)
                    Mess_SetRGB(GrayLevel - dimness, GrayLevel - dimness, GrayLevel - dimness, 0);
                else if (mOrdering[b] == mCurrentCompetitor)
                    Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
                else
                    Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);

                if (a < mCurrentHeat)
                {
                    sprintf(text_buf, "%d.%d", mCompetitors[mOrdering[b]].mScore[a] / 10, mCompetitors[mOrdering[b]].mScore[a] % 10);
                    Mess_DrawText(a * 60 + 250, b * 14 + 70, text_buf, 0);
                }

                if (a == mCurrentHeat)
                {
                    if (b * LADDER_SCORE_TIME < mLadderTimer)
                    {
                        sprintf(text_buf, "%d.%d", mCompetitors[mOrdering[b]].mScore[a] / 10, mCompetitors[mOrdering[b]].mScore[a] % 10);
                    }
                    else
                    {
                        if (mOrdering[b] == mCurrentCompetitor)
                            Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
                        else
                            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
                        sprintf(text_buf, "-");
                    }
                    Mess_DrawText(a * 60 + 250, b * 14 + 70, text_buf, 0);

                    if (mOrdering[b] == mCurrentCompetitor)
                        Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
                    else
                        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
                    if (b * LADDER_SCORE_TIME < mLadderTimer || mCurrentHeat != 0)
                        sprintf(text_buf, "%d.%d", mCompetitors[mOrdering[b]].mTotalScore / 10, mCompetitors[mOrdering[b]].mTotalScore % 10);
                    else
                        sprintf(text_buf, "-");
                    Mess_DrawText(450, b * 14 + 70, text_buf, 0);
                }

                if (mCurrentHeat < a)
                {
                    sprintf(text_buf, "-");
                    Mess_DrawText(a * 60 + 250, b * 14 + 70, text_buf, 0);
                }
            }
        }

        if (mLadderTimer > NUM_COMPETITORS * LADDER_SCORE_TIME)
            mLadderFullyDisplayed = true;
        else
            mLadderFullyDisplayed = false;
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        if (mLadderFullyDisplayed)
        {
            if (Competition_InMultiplayerContest)
            {
                Uint8 player = mCompetitors[mCurrentCompetitor].mPlayer + 2;
                if (player > mNumHumans) player = 1;
                if (mCurrentHeat + 1 < NUM_HEATS || mCompetitors[mCurrentCompetitor].mPlayer + 1 < mNumHumans)
                {
                    sprintf(next, "PLAYER %d UP NEXT!", player);
                    Mess_SetTextJustify(CENTREJUSTIFY);
                    Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
                    Mess_DrawText(256, 198, next, 0);
                }
            }
            Front_PrintCentredPrompt(GameText.pContinue);
        }
    }

    /**
     * Let the judges score one entrant's heat by his points and bails and their tastes.
     *
     * The heat's score is the average of the three middle judges.
     *
     * @param competitor  The entrant.
     * @param pSkater  Skater who has played the heat.
     * @param score  Points that he made.
     */
    void CalcJudgeScores(Uint8 competitor, CBruce *pSkater, Uint32 score)
    {
        Uint32 temp;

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
                temp = ((score - Levels[GLevel].SilverScore) << FRACBITS) / (Levels[GLevel].GoldScore - Levels[GLevel].SilverScore);
                temp = ((FIRST_PLACE - SECOND_PLACE) * temp) >> FRACBITS;
                temp += SECOND_PLACE;
            }
            else if (score > Levels[GLevel].BronzeScore)
            {
                temp = ((score - Levels[GLevel].BronzeScore) << FRACBITS) / (Levels[GLevel].SilverScore - Levels[GLevel].BronzeScore);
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
            if (temp > MAX_BAIL_PENALTY) temp = MAX_BAIL_PENALTY;
            if (temp >= mJudgesScore[i])
                mJudgesScore[i] = 0;
            else
                mJudgesScore[i] -= temp;
            if (mJudgesScore[i] > JUDGE_VARIANCE) mJudgesScore[i] -= Rnd(JUDGE_VARIANCE);

            if (mJudges[i].mProPlayer == competitor) mJudgesScore[i] += mJudges[i].mProBias;
            if (mJudges[i].mConPlayer == competitor && mJudgesScore[i] > mJudges[i].mConBias) mJudgesScore[i] -= mJudges[i].mConBias;

            if (mJudgesScore[i] < 0) mJudgesScore[i] = 0;
            if (mJudgesScore[i] > MAX_JUDGE_SCORE) mJudgesScore[i] = MAX_JUDGE_SCORE;
            if (score == 0) mJudgesScore[i] = 0;
        }

        mLowScore = 0;
        for (Sint32 i = 0; i < NUM_JUDGES; i++)
        {
            if (mJudgesScore[i] < mJudgesScore[mLowScore]) mLowScore = i;
        }

        if (mLowScore == 0)
            mHighScore = 1;
        else
            mHighScore = 0;
        for (Sint32 i = 0; i < NUM_JUDGES; i++)
        {
            if (i != mLowScore && mJudgesScore[mHighScore] < mJudgesScore[i]) mHighScore = i;
        }

        Sint32 average_score = 0;
        for (Sint32 i = 0; i < NUM_JUDGES; i++)
        {
            if (i != mLowScore && i != mHighScore) average_score += mJudgesScore[i];
        }
        average_score /= CountingJudgeCount;
        mCompetitors[competitor].mScore[mCurrentHeat] = average_score;
    }

    /** Score the player's heat as the judges' screen opens and run its timer. */
    void JudgeLogic()
    {
        if (mJudgeTimer == 0)
        {
            mJudgeFullyDisplayed = false;
            Utils_InitialRand(Vblanks + GSkater[0]->mPos.vx);
            CBruce *pSkater = GSkater[0];
            Uint32 score = pSkater->mPanelData.mTotalScore;
            // With several players too it is the first entrant who gets the score: a mistake of the original.
            if (mNumHumans > 1)
                CalcJudgeScores(0, pSkater, score);
            else
                CalcJudgeScores(0, pSkater, score);
        }
        mJudgeTimer++;
    }

    /**
     * Draw the five judges' scores, then the heat's score. The longest texts are
     * longer than text_buf: a mistake of the original.
     */
    void JudgeDisplay()
    {
        char text_buf[15];

        Mess_DeleteAll();
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Mess_SetTextJustify(CENTREJUSTIFY);
        Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
        sprintf(text_buf, "PLAYER %d HEAT %d OVER!", mCompetitors[mCurrentCompetitor].mPlayer + 1, mCurrentHeat + 1);
        Mess_DrawText(256, 40, text_buf, 0);
        Mess_DrawText(256, 70, "JUDGES SCORES", 0);
        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
        Mess_SetTextJustify(LEFTJUSTIFY);

        Sint32 dimness = 0;
        if (mJudgeTimer > NUM_JUDGES * JUDGE_SCORE_TIME) dimness = (mJudgeTimer - NUM_JUDGES * JUDGE_SCORE_TIME) * DimnessStep;
        if (dimness > MaxDimness) dimness = MaxDimness;

        for (Sint32 i = 0; i < NUM_JUDGES; i++)
        {
            if (mJudgeTimer == i * JUDGE_SCORE_TIME + 1) SFX_PlayX(SND_LEADER5, NormalSoundVolume, 0);
            if (i * JUDGE_SCORE_TIME < mJudgeTimer)
                sprintf(text_buf, "JUDGE %d     %d.%d", i + 1, mJudgesScore[i] / 10, mJudgesScore[i] % 10);
            else
                sprintf(text_buf, "JUDGE %d", i + 1);
            if (i == mLowScore || i == mHighScore)
                Mess_SetRGB(GrayLevel - dimness, GrayLevel - dimness, GrayLevel - dimness, 0);
            else
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            Mess_DrawText(150, i * 20 + 90, text_buf, 0);
        }

        if (dimness >= MaxDimness)
        {
            if (!mJudgeFullyDisplayed) SFX_PlayX(SND_SCORE4, NormalSoundVolume, 0);
            Mess_SetTextJustify(CENTREJUSTIFY);
            Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);

            Sint32 average_score = 0;
            for (Sint32 i = 0; i < NUM_JUDGES; i++)
            {
                if (i != mLowScore && i != mHighScore) average_score += mJudgesScore[i];
            }
            average_score /= CountingJudgeCount;
            Mess_SetTextJustify(CENTREJUSTIFY);
            sprintf(text_buf, "HEAT %d SCORE - ", mCurrentHeat + 1);
            Mess_DrawText(200, 195, text_buf, 0);
            sprintf(text_buf, "%d.%d", average_score / 10, average_score % 10);
            Mess_SetScale(ZOOM_OVERSIZE_SCALE);
            Mess_DrawText(335, 195, text_buf, 0);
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
        ResetScreens();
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

/** The competition being played. */
CCompetition TheCompetition;

/**
 * Report whether a competition is being played: a multiplayer contest, or a
 * competition level of the career.
 */
bool Competition_InCompetition(void)
{
    if (Competition_InMultiplayerContest) return true;
    if (Levels[FrontEnd2_SelectedLevel].isCompetition && GGame == GAME_CAREER) return true;
    return false;
}

/** Report whether the player has a medal from each of the three competitions. */
bool Competition_WonGame(void)
{
    Uint32 medal_count = 0;
    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition && (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[i] & ANY_MEDAL_MASK)) medal_count++;
    }
    return medal_count == NUMCOMPETITIONS;
}

/** Report whether the player has a gold medal from each of the three competitions. */
bool Competition_WonGameAllGold(void)
{
    Uint32 medal_count = 0;
    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition && (GCareer.CharacterProgress[GSkater[0]->mSkaterType].GoalMask[i] & GOLD_MEDAL_MASK)) medal_count++;
    }
    return medal_count == NUMCOMPETITIONS;
}

/** Report whether all three heats have been played. */
bool Competition_IsOver(void)
{
    return TheCompetition.IsOver();
}

/** Start the competition from its first heat, if there is one. */
void Competition_Init(void)
{
    if (Competition_InCompetition()) TheCompetition.Reset();
}

/** Score the player's heat as the judges' screen opens and run its timer. */
void Competition_JudgeLogic(void)
{
    TheCompetition.JudgeLogic();
}

/** Draw the five judges' scores, then the heat's score. */
void Competition_JudgeDisplay(void)
{
    TheCompetition.JudgeDisplay();
}

/** Score the opponents as the standings open and run their timer. */
void Competition_LadderLogic(void)
{
    TheCompetition.LadderLogic();
}

/**
 * Draw the standings: every entrant's scores of the three heats and the total of
 * the best two. The scores of this heat appear one by one, and the order changes
 * with them. After the last heat the score that does not count is dimmed.
 */
void Competition_LadderDisplay(void)
{
    TheCompetition.LadderDisplay();
}

/**
 * Run the win-or-lose screen and choose the one that follows.
 *
 * @param Status  Receives the next paused-game state.
 * @param Activated  Nonzero once the player confirms the screen.
 */
void Competition_WinLoseLogic(EPausedStatus &Status, Sint32 &Activated)
{
    TheCompetition.WinLoseLogic(Status, Activated);
}

/** Rank the entrants and draw the result with the player's medal. */
void Competition_WinLoseDisplay(void)
{
    TheCompetition.WinLoseDisplay();
}

/** Report whether all the judges' scores are shown. */
bool Competition_JudgeFullyDisplayed(void)
{
    return TheCompetition.JudgeFullyDisplayed();
}

/** Report whether all the standings are shown. */
bool Competition_LadderFullyDisplayed(void)
{
    return TheCompetition.LadderFullyDisplayed();
}

/** Skip to the end of the judges' screen by running its timer past every score. */
void Competition_FullyDisplayJudge(void)
{
    TheCompetition.FullyDisplayJudge();
}

/** Skip to the end of the standings by running their timer past every entrant. */
void Competition_FullyDisplayLadder(void)
{
    TheCompetition.FullyDisplayLadder();
}

/** Begin the next heat and report whether there is one. */
bool Competition_NewHeat(void)
{
    return TheCompetition.NewHeat();
}

/** Go on to the next player of the heat and report whether there is one. The name is a best guess. */
bool Competition_NextPlayer(void)
{
    return TheCompetition.NextPlayer();
}

/**
 * Draw the texts of a heat's introduction: the level, city and heat scroll by
 * below. With several players a growing line above tells who is next.
 */
void Competition_MarqueeDisplay(void)
{
    TheCompetition.MarqueeDisplay();
}

/** Compose the text about the level and the heat; before the first heat reset the competition. */
void Competition_ResetMarquee(void)
{
    TheCompetition.ResetMarquee();
}

/**
 * Run the screen after all medals and choose the one that follows.
 *
 * @param Status  Receives the next paused-game state.
 * @param Activated  Nonzero once the player confirms the screen.
 */
void Competition_EndGameLogic(EPausedStatus &Status, Sint32 &Activated)
{
    TheCompetition.EndGameLogic(Status, Activated);
}

/** Draw the message for medals from all three competitions, and the medals. */
void Competition_EndGameDisplay(void)
{
    TheCompetition.EndGameDisplay();
}

/** Numbers of players that can share a contest. */
char *ContestPlayerNames[NUM_COMPETITORS] = {"1", "2", "3", "4", "5", "6", "7", "8"};

/** Number of choices of how hard a contest is. */
enum { ContestDifficultyCount = 3 };

/** How hard a contest can be. */
char *ContestDifficultyNames[ContestDifficultyCount] = {"AMATEUR", "PRO", "INSANE"};

/**
 * Let the players say how many of them share a contest. Nothing calls this. Only its
 * screen and its texts are left of it in the game; how it uses them is a best guess
 * after the next function.
 *
 * @return Number of players, or MENU_BACK.
 */
Sint32 Competition_ContestPlayersMenu(void)
{
    ContestPlayersScreen *pScreen = new ContestPlayersScreen;
    Sint32 ids[NUM_COMPETITORS];
    Sint32 choice;

    Pad_ClearTriggers(&Pad[0]);
    FontManager::LoadFont("mainf.fnt");
    for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
        ids[i] = i + 1;
    TextMenuWrapper *pMenu = new TextMenuWrapper(ContestPlayerNames, ids, NUM_COMPETITORS, "mainf.fnt", true);

    while (true)
    {
        pMenu->HandleInput();
        if (pMenu->TestComplete())
        {
            choice = pMenu->GetHighlightedId();
            break;
        }
        pScreen->update();

        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();
        pMenu->Menu->draw();
        DrawSync(0);
        Pause(1);
        while (Vblanks < GStartTime + 2)
            ;
        Db_DisplayDraw();
        PollHost();
    }

    delete pScreen;
    delete pMenu;
    FontManager::UnloadFont("mainf.fnt");
    return choice;
}

/**
 * Let the players of a contest choose how hard it is. The choice has no effect: only
 * whether they went back is looked at. The name is a best guess.
 *
 * @return Number of the choice, or MENU_BACK.
 */
Sint32 Competition_ContestMenu(void)
{
    ContestDifficultyScreen *pScreen = new ContestDifficultyScreen;
    // Nothing fills this in or reads it. That it held the names of the choices is a best guess.
    char *names[ContestDifficultyCount];
    Sint32 ids[ContestDifficultyCount];
    Sint32 choice;

    Pad_ClearTriggers(&Pad[0]);
    FontManager::LoadFont("mainf.fnt");
    for (Sint32 i = 0; i < ContestDifficultyCount; i++)
        ids[i] = i;
    TextMenuWrapper *pMenu = new TextMenuWrapper(ContestDifficultyNames, ids, ContestDifficultyCount, "mainf.fnt", true);

    while (true)
    {
        pMenu->HandleInput();
        if (pMenu->TestComplete())
        {
            choice = pMenu->GetHighlightedId();
            break;
        }
        pScreen->update();

        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();
        pMenu->Menu->draw();
        DrawSync(0);
        Pause(1);
        while (Vblanks < GStartTime + 2)
            ;
        Db_DisplayDraw();
        PollHost();
    }

    delete pScreen;
    delete pMenu;
    FontManager::UnloadFont("mainf.fnt");
    return choice;
}

/** Load the model of the skater whose turn it is in a contest. The name is a best guess. */
void Competition_LoadSkater(void)
{
    TheCompetition.LoadSkater();
}

/**
 * Load the model of the first skater in a contest. The name is a best guess.
 *
 * @param animRegion  Region with the animations of the skaters.
 */
void Competition_LoadFirstSkater(Sint32 animRegion)
{
    ContestAnimRegion = animRegion;
    Competition_LoadSkater();
}

/** Take the skater who has just had his turn out of memory and load the one whose turn it is. The name is a best guess. */
void Competition_LoadNewSkater(void)
{
    TheCompetition.LoadNewSkater();
}
