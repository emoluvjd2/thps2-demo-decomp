// COMPETITION.cpp -- Competition heats: judging, the results ladder, win/lose
// and end-game screens, and the marquee.

#include "TYPES.h"
#include "globals.h"
#include "CMENU.h"
#include "FONTTOOLS.h"
#include "DBAPI.h"
#include "STATS.h"
#include "GLEVEL.h"
#include "FRONTFLOWSTATE.h"
#include "STARTSCREEN.h"
#include "FRONTSTATUS.h"
#include "FRONTEND2STATE.h"
#include "LOCALTXT.h"
#include "GAMEFMV.h"
#include "MOVIETRACKS.h"
#include "CAREER.h"
#include "CPOWERUP.h"
#include "CPANELDATA.h"
#include "CBRUCE.h"
#include "MAIN.h"
#include "YESNOMENU.h"
#include "MESS.h"
#include "FRONT.h"
#include "CROWD.h"
#include "CAMERAAPI.h"
#include "PAD.h"
#include "UTILS.h"
#include "SFX.h"
#include "FLASH.h"
#include "PLAYERS.h"
#include "TRIG.h"
#include <STDIO.H>
#include <STRINGS.H>
#include "SKATERVAB.h"
#include "COMPETITION.h"
#include "CCOMPETITION.h"
#include "MEDALS.h"
#include "PSXREGION.h"
#include "FRONTPRE.h"
#include "FRONTSCREENS.h"
#include "IMAGE.h"
#include "MENU.h"
#include "PROMPTSCREENELEMENT.h"
#include "SCREENTOOLS.h"

/**
 * Menu that asks for the number of players in a contest. Nothing opens it: the
 * player selection asks instead. The names of this class and the next, and what
 * they ask, are a best guess; their members are those of the menu with the
 * two-player games.
 */
struct ContestPlayersScreen : ScreenElementList
{
    ContestPlayersScreen();
    /** Release everything the screen has made. */
    ~ContestPlayersScreen()
    {
        delete mBackground;
        delete mMenu;
        delete mProps;
        delete mTitleProps;
        delete mpLeftArrow;
        delete mpRightArrow;
        for (Sint32 i = 0; i < MaxMenuItems; i++)
            delete mItem[i];
    }
    /** Draw the parts of the screen, then the background. */
    void draw(Sint32 x, Sint32 y)
    {
        ScreenElementList::draw(x, y);
        mBackground->draw(0, 0, 1);
    }
    /** Draw the menu, let the first player move in it, and update the rest. */
    void update()
    {
        mMenu->draw();
        mMenu->processPress(Menu_GetPress(0));
        mMenu->update();
        ScreenElementList::update();
    }

    /** Most lines of the menu. */
    enum { MaxMenuItems = 10 };

    Sprite2 *mBackground;
    Font mFont2;
    VerticalMenu2 *mMenu;
    TextMenuProperties *mProps;
    TextMenuProperties *mTitleProps;
    VMenuItem *mItem[MaxMenuItems];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    FrontPreLoader mFrontPreLoader;
    bool mFinishUp;
    Font mFont1;
};

/** Menu that asks how hard a contest is. Nothing opens it either. */
struct ContestDifficultyScreen : ScreenElementList
{
    ContestDifficultyScreen();
    /** Release everything the screen has made. */
    ~ContestDifficultyScreen()
    {
        delete mBackground;
        delete mMenu;
        delete mProps;
        delete mTitleProps;
        delete mpLeftArrow;
        delete mpRightArrow;
        for (Sint32 i = 0; i < MaxMenuItems; i++)
            delete mItem[i];
    }
    /** Draw the parts of the screen, then the background. */
    void draw(Sint32 x, Sint32 y)
    {
        ScreenElementList::draw(x, y);
        mBackground->draw(0, 0, 1);
    }
    /** Draw the menu, let the first player move in it, and update the rest. */
    void update()
    {
        mMenu->draw();
        mMenu->processPress(Menu_GetPress(0));
        mMenu->update();
        ScreenElementList::update();
    }

    /** Most lines of the menu. */
    enum { MaxMenuItems = 10 };

    Sprite2 *mBackground;
    Font mFont2;
    VerticalMenu2 *mMenu;
    TextMenuProperties *mProps;
    TextMenuProperties *mTitleProps;
    VMenuItem *mItem[MaxMenuItems];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    FrontPreLoader mFrontPreLoader;
    bool mFinishUp;
    Font mFont1;
};

/**
 * Scores and random amounts of a multiplayer contest of one difficulty. The
 * game reads only the three medal scores; the names of the other numbers are a
 * best guess from their sizes.
 */
struct SCompetitionDifficulty
{
    Uint32 GoldScore;
    Uint32 SilverScore;
    Uint32 BronzeScore;
    Uint16 HOLYCOW_PLACE;
    Uint16 FIRST_PLACE;
    Uint16 SECOND_PLACE;
    Uint16 THIRD_PLACE;
    Uint16 LAST_PLACE;
    Uint16 BailPenalty;
    Uint16 BailPenaltyRange;
    Uint16 JudgeBias;
    Uint16 JudgeVariation;
    Uint16 PlaceVariation;
};

// Globals

/** The difficulties of a multiplayer contest: by its texts amateur, pro and insane, a best guess. */
static const SCompetitionDifficulty ContestDifficulty[3] = {
    {50000, 30000, 20000, 975, 920, 870, 820, 520, 10, 15, 30, 8, 18},
    {50000, 30000, 20000, 920, 870, 820, 770, 470, 10, 15, 30, 8, 18},
    {50000, 30000, 20000, 870, 820, 770, 720, 420, 10, 15, 30, 8, 18},
};

/** Stands in CompetitionEntrants for a skater without a player. */
enum { ComputerEntrant = -1 };

/**
 * Who enters a competition of one to eight players, in turn: a player's number,
 * or -1 for a skater without a player.
 */
static const Sint32 CompetitionEntrants[SkaterManager::MAX_MULTIPLAYER][NUM_COMPETITORS] = {
    {0, -1, -1, -1, -1, -1, -1, -1},
    {0, -1, -1, -1, 1, -1, -1, -1},
    {0, -1, -1, 1, -1, -1, 2, -1},
    {0, -1, 1, -1, 2, -1, 3, -1},
    {0, -1, 1, 2, -1, 3, 4, -1},
    {0, -1, 1, 2, -1, 3, 4, 5},
    {0, 1, 2, -1, 3, 4, 5, 6},
    {0, 1, 2, 3, 4, 5, 6, 7},
};

/** Set when the heat goes on to another player; nothing reads it. */
Sint32 Competition_NeedToLoadNewSkater = 0;

/** Finishing places that bring a medal, and their medals. */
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

/** Least that a judge takes off for a bail, and what a random part on top stays below, in tenths of a point. */
enum { BAIL_PENALTY = 10, BAIL_PENALTY_VARIANCE = 15 };

/** The heat of a skater without a player loses less than this at random. */
enum { HEAT_VARIANCE = 18 };

/** Frames that a medal is on the screen before it can be taken away. */
enum { MedalFrames = 40 };

/** What mWinLoseTimer grows by in a frame, and where the message after the last medal follows. */
enum { WinLoseTimerStep = 4, LastMedalMessageTime = 180 };

/** Judges whose scores count: all but the highest and the lowest score. */
enum { CountingJudgeCount = NUM_JUDGES - 2 };

/** Frames until the next judge's score, and until the next line of the ladder, appears. */
enum { JUDGE_SCORE_TIME = 15, LADDER_SCORE_TIME = 20 };

/** What a score that does not count gets darker by in a frame, and at most. */
enum { DimnessStep = 4, MaxDimness = 100 };

/** The scale of the text that sends the next player off grows between these. */
enum { MinMarqueeScale = 50, MaxMarqueeScale = 350 };

/**
 * The marquee moves this many pixels in a frame and comes in again after so many. The text
 * that sends the player off changes from "get ready" to "go" on the way.
 */
enum { MarqueeStep = 5, MarqueeLength = 768, MarqueeGoTime = 600 };

/**
 * Heat scores of a career, in tenths of a point: for twice the points of the gold
 * medal, for the points of each medal, and the lowest one of the other skaters.
 */
enum { CareerHolyCowScore = 975, CareerFirstScore = 920, CareerSecondScore = 870, CareerThirdScore = 820, CareerLastScore = 520 };

/** The same five scores for the competition being played. */
Uint16 HOLYCOW_PLACE = CareerHolyCowScore;
Uint16 FIRST_PLACE = CareerFirstScore;
Uint16 SECOND_PLACE = CareerSecondScore;
Uint16 THIRD_PLACE = CareerThirdScore;
Uint16 LAST_PLACE = CareerLastScore;

/** Load the fonts of the two menus. Nothing calls this, and its name is a best guess. */
inline void Competition_LoadMenuFonts(void)
{
    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");
}

/** Whether several players share a contest, and its difficulty. Nothing sets them, so there is no such contest. */
bool Competition_InMultiplayerContest;
Sint32 Competition_MultiplayerDifficulty;

/** One bit for the level of each competition; nothing reads them. */
Sint32 CONTEST_MEDAL_MASK[NUMCOMPETITIONS];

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
    SCharacterProgress *pProgress = Career_GetCharacterProgress(GSkater[0]->mSkaterType);
    Uint32 medal_count = 0;
    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition && (pProgress->GoalMask[i] & ANY_MEDAL_MASK)) medal_count++;
    }
    return medal_count == NUMCOMPETITIONS;
}

/** Report whether the player has a gold medal from each of the three competitions. */
bool Competition_WonGameAllGold(void)
{
    SCharacterProgress *pProgress = Career_GetCharacterProgress(GSkater[0]->mSkaterType);
    Uint32 medal_count = 0;
    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition && (pProgress->GoalMask[i] & GOLD_MEDAL_MASK)) medal_count++;
    }
    return medal_count == NUMCOMPETITIONS;
}

/** Start the competition from its first heat, if there is one. */
void Competition_Init(void)
{
    if (Competition_InCompetition()) TheCompetition.Reset();
}

/**
 * Start from the first heat: enter the player and the first seven other skaters, in
 * random costumes, clear the scores and give the judges their favorites.
 */
void CCompetition::Reset()
{
    Sint32 used[SkaterStatsCount];

    printf("resetting contest \n");
    mJudgeTimer = 0;
    mLadderTimer = 0;
    mWinLoseTimer = 0;
    mWinLoseCheer = false;
    mFading = false;
    Utils_InitialRand(Vblanks);

    mNumHumans = 1;
    // All players have chosen, so GActivePlayer is their number now.
    if (Competition_InMultiplayerContest)
        mNumHumans = GActivePlayer;
    else
    {
        GActivePlayer = 1;
        MultiPlayerList[0] = Get_Selected_Skater(OnlyPlayer);
        printf("*****************reset selected skater***************\n");
    }

    for (Sint32 i = 0; i < SkaterStatsCount; i++)
        used[i] = 0;
    for (Sint32 i = 0; i < mNumHumans; i++)
        used[MultiPlayerList[i]] = 1;

    for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
    {
        Sint32 player = CompetitionEntrants[GActivePlayer - 1][i];
        if (player == ComputerEntrant)
        {
            mCompetitors[i].IsHuman = false;
            mCompetitors[i].mCharacter = CCompetitor::NoSkater;
            for (Sint32 skater = 0; skater < SkaterStatsCount; skater++)
            {
                if (!used[skater])
                {
                    mCompetitors[i].mCharacter = skater;
                    mCompetitors[i].mCostume = Rnd(num_costumes(skater));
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
            mCompetitors[i].mCostume = MultiPlayerCostume[player];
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
    FrontEnd2_SkaterManager.SetSkaterID(0, mCompetitors[0].mCharacter);
    FrontEnd2_SkaterManager.SetCostumeID(0, mCompetitors[mCurrentCompetitor].mCostume, 1);
    NewRound();

    HOLYCOW_PLACE = CareerHolyCowScore;
    FIRST_PLACE = CareerFirstScore;
    SECOND_PLACE = CareerSecondScore;
    THIRD_PLACE = CareerThirdScore;
    LAST_PLACE = CareerLastScore;

    for (Uint8 i = 0; i < NUM_JUDGES; i++)
    {
        mJudges[i].mProPlayer = Rnd(NUM_COMPETITORS);
        mJudges[i].mConPlayer = Rnd(NUM_COMPETITORS);
        mJudges[i].mProBias = Rnd(JUDGE_MAX_BIAS);
        mJudges[i].mConBias = Rnd(JUDGE_MAX_BIAS);
    }
    printf("contest was reset\n");
}

/** Give each skater without a player a different finishing place at random. */
void CCompetition::NewRound()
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
 * Let the five judges score the heat just skated, for one entrant.
 *
 * The points of the run are compared with the medal scores of the level. Each
 * judge then takes off something for the bails and a little at random, and adds
 * or takes a little for a favored or disfavored entrant. The heat's score is the
 * average without the highest and the lowest judge.
 */
void CCompetition::CalcJudgeScores(Uint8 competitor)
{
    CBruce *pSkater = GSkater[0];
    Uint32 temp;
    Uint32 score;
    Uint32 gold;
    Uint32 silver;
    Uint32 bronze;

    score = pSkater->mPanelData.mTotalScore;
    if (Competition_InMultiplayerContest)
    {
        gold = ContestDifficulty[Competition_MultiplayerDifficulty].GoldScore;
        silver = ContestDifficulty[Competition_MultiplayerDifficulty].SilverScore;
        bronze = ContestDifficulty[Competition_MultiplayerDifficulty].BronzeScore;
    }
    else
    {
        gold = Levels[GLevel].GoldScore;
        silver = Levels[GLevel].SilverScore;
        bronze = Levels[GLevel].BronzeScore;
    }

    for (Sint32 i = 0; i < NUM_JUDGES; i++)
    {
        if (score > gold * 2)
        {
            temp = ((score - gold * 2) << FRACBITS) / (gold * 3);
            temp = ((PERFECT_SCORE - HOLYCOW_PLACE) * temp) >> FRACBITS;
            temp += HOLYCOW_PLACE;
        }
        else if (score > gold)
        {
            temp = ((score - gold) << FRACBITS) / gold;
            temp = ((HOLYCOW_PLACE - FIRST_PLACE) * temp) >> FRACBITS;
            temp += FIRST_PLACE;
        }
        else if (score > silver)
        {
            temp = ((score - silver) << FRACBITS) / (gold - silver);
            temp = ((FIRST_PLACE - SECOND_PLACE) * temp) >> FRACBITS;
            temp += SECOND_PLACE;
        }
        else if (score > bronze)
        {
            temp = ((score - bronze) << FRACBITS) / (silver - bronze);
            temp = ((SECOND_PLACE - THIRD_PLACE) * temp) >> FRACBITS;
            temp += THIRD_PLACE;
        }
        else
        {
            temp = (score << FRACBITS) / bronze;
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

/**
 * Score the heat for an entrant without a player: the score of the place the
 * skater was given, or a random one below the third place's, less a random amount
 * and with the judges' likes and dislikes.
 */
void CCompetition::CalcLadderScores(Uint8 competitor_num)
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

/**
 * Give the player a medal and show it. In the career this also adds up the prize
 * money: that of the medal and of each lesser one, unless the player already had
 * one as good.
 */
void CCompetition::CreateMedal(EMedalType m)
{
    if (mMedal1 == 0)
    {
        mCashGiven = false;
        if (GGame == GAME_CAREER)
        {
            SCharacterProgress *pProgress = Career_GetCharacterProgress(GSkater[0]->mSkaterType);
            mPrizeMoney = 0;
            switch (m)
            {
            case MEDAL_GOLD:
                if (pProgress->GoalMask[GLevel] & GOLD_MEDAL_MASK) break;
                mPrizeMoney = Levels[GLevel].GoldMoney;
                // A gold medal also pays what the silver one does.
            case MEDAL_SILVER:
                if (pProgress->GoalMask[GLevel] & GOLD_MEDAL_MASK) break;
                if (pProgress->GoalMask[GLevel] & SILVER_MEDAL_MASK) break;
                mPrizeMoney += Levels[GLevel].SilverMoney;
                // A silver medal also pays what the bronze one does.
            case MEDAL_BRONZE:
                if (pProgress->GoalMask[GLevel] & GOLD_MEDAL_MASK) break;
                if (pProgress->GoalMask[GLevel] & SILVER_MEDAL_MASK) break;
                if (pProgress->GoalMask[GLevel] & BRONZE_MEDAL_MASK) break;
                mPrizeMoney += Levels[GLevel].BronzeMoney;
                break;
            }
            GSkater[0]->mSessionMedals = 1;
            Career_GiveMedal(GLevel, m);
        }
        mMedal1 = Medal_Create(m, 0, -5, 140, ONE / 2, 10);
    }
}

/** Remove the medals from the screen and note that this level's message was shown. */
void CCompetition::KillMedal()
{
    delete mMedal1;
    delete mMedal2;
    delete mMedal3;
    mMedal1 = 0;
    mMedal2 = 0;
    mMedal3 = 0;
    GCareer.Options.MedalMessagesUsed[GSkater[0]->mSkaterType] |= 1 << GLevel;
}

/** Report whether the medal, if there is one, has been on the screen long enough. */
bool CCompetition::MedalShown()
{
    if (mMedal1 != 0 && mMedal1->mTimer < MedalFrames) return false;
    return true;
}

/**
 * Go on to the next player of the heat. The end of the list is tested too late,
 * so that one entrant beyond it is looked at: a mistake of the original.
 *
 * @return Whether there was one; otherwise the first player comes next.
 */
bool CCompetition::NextPlayer()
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

/**
 * Run the screen after the last medal. With three gold medals the screen fades
 * to the skater's movie, and the question whether to save comes after it; otherwise
 * the question comes at once. Either way the ending screen will leave the level
 * without waiting. After the fade it is always the skater's movie, so the other two
 * cases never run.
 *
 * @param Status     Receives the next state.
 * @param Activated  Nonzero once the player confirms the screen.
 */
void CCompetition::EndGameLogic(EPausedStatus &Status, Sint32 &Activated)
{
    enum { FINAL_VIDEO_SKATER = 1, FINAL_VIDEO_NONE = 2 };
    static Sint32 final_video = FINAL_VIDEO_NONE;

    if (mFading)
    {
        Flash_Update();
        if (Flash_FadeFinished())
        {
            mFading = false;
            KillMedal();
            // Stop the picture, silence the pads and clear the texts for the movie.
            GameFMV_StopFMV();
            Pad_ClearAll();
            Pad_ClearTriggers(&Pad[0]);
            Pad_ClearTriggers(&Pad[1]);
            Pad_ActuatorOff(0, SmallMotor);
            Pad_ActuatorOff(0, LargeMotor);
            Mess_DeleteAll();
            switch (final_video)
            {
            case FINAL_VIDEO_SKATER:
                GVideoNumberToPlayAtEndOfMainLoop = Stats[GSkater[0]->mSkaterType].STR;
                Status = STATUS_DUMMY;
                StatusToBeInAfterPlayingVideo = STATUS_MEDALSAVE;
                break;
            case FINAL_VIDEO_NONE:
                printf("EndGameLogic:  NO VIDEO");
                Status = STATUS_MEDALSAVE;
                break;
            default: Status = STATUS_MEDALSAVE; break;
            }
        }
    }
    else if (Activated && MedalShown())
    {
        GRollCredits = true;
        pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
        if (Competition_WonGameAllGold())
        {
            printf("Got all gold\n");
            final_video = FINAL_VIDEO_SKATER;
            mFading = true;
            Flash_Fade(SlowFadeFrames, 0);
        }
        else
        {
            printf("NOT all gold\n");
            final_video = FINAL_VIDEO_NONE;
            Status = STATUS_MEDALSAVE;
            KillMedal();
        }
    }
}

/** Draw the message for medals from all three competitions, and the medals. */
void CCompetition::EndGameDisplay()
{
    Mess_DeleteAll();
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
    Mess_SetTextJustify(CENTREJUSTIFY);
    if (Competition_WonGameAllGold())
    {
        Mess_DrawText(256, 40, GameText.pThreeGolds1, 0);
        Mess_DrawText(256, 60, GameText.pThreeGolds2, 0);
        Mess_DrawText(256, 80, GameText.pThreeGolds3, 0);
        Mess_DrawText(256, 180, GameText.pThreeGolds4, 0);
        Mess_DrawText(256, 200, GameText.pThreeGolds5, 0);
        if (mMedal1 == 0)
        {
            mMedal1 = Medal_Create(MEDAL_GOLD, -30, 5, 140, 3 * ONE / 8, 3);
        }
        if (mMedal2 == 0) mMedal2 = Medal_Create(MEDAL_GOLD, 0, 5, 140, 3 * ONE / 8, 3);
        if (mMedal3 == 0) mMedal3 = Medal_Create(MEDAL_GOLD, 30, 5, 140, 3 * ONE / 8, 3);
    }
    else
    {
        Mess_DrawText(256, 40, GameText.pThreeMedals1, 0);
        Mess_DrawText(256, 60, GameText.pThreeMedals2, 0);
        Mess_DrawText(256, 80, GameText.pThreeMedals3, 0);
        Mess_DrawText(256, 180, GameText.pThreeMedals4, 0);

        SCharacterProgress *pProgress = Career_GetCharacterProgress(GSkater[0]->mSkaterType);
        EMedalType m[NUMCOMPETITIONS];
        Sint32 count = 0;
        for (Sint32 i = 0; i < NUMLEVELS; i++)
        {
            if (pProgress->GoalMask[i] & GOLD_MEDAL_MASK)
                m[count++] = MEDAL_GOLD;
            else if (pProgress->GoalMask[i] & SILVER_MEDAL_MASK)
                m[count++] = MEDAL_SILVER;
            else if (pProgress->GoalMask[i] & BRONZE_MEDAL_MASK)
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
 * Run the win-or-lose screen. After a medal the medals are saved, or once all
 * three competitions have one the screen fades to a movie and the end of the
 * game. Without a medal the end-of-level menu follows.
 *
 * @param Status     Receives the next state.
 * @param Activated  Nonzero once the player confirms the screen.
 */
void CCompetition::WinLoseLogic(EPausedStatus &Status, Sint32 &Activated)
{
    if (mFading)
    {
        Flash_Update();
        if (Flash_FadeFinished())
        {
            mFading = false;
            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
            KillMedal();
            // Stop the picture, silence the pads and clear the texts for the movie.
            GameFMV_StopFMV();
            Pad_ClearAll();
            Pad_ClearTriggers(&Pad[0]);
            Pad_ClearTriggers(&Pad[1]);
            Pad_ActuatorOff(0, SmallMotor);
            Pad_ActuatorOff(0, LargeMotor);
            Mess_DeleteAll();
            GVideoNumberToPlayAtEndOfMainLoop = -MOVIE_BAILS;
            StatusToBeInAfterPlayingVideo = STATUS_ENDGAME;
            Status = STATUS_DUMMY;
        }
    }
    else
    {
        Crowd_Stop();
        if (Activated)
        {
            if (mMedal1 != 0)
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
                        if (Career_JustClearedGame())
                        {
                            Status = STATUS_CHEATUNLOCKED;
                        }
                        else if (Career_StartHighestOpenLevel != Career_HighestOpenLevel(GAME_CAREER))
                        {
                            SFX_PlayX(SND_COLLECT70, NormalSoundVolume, 0);
                            Status = STATUS_NEWLEVEL;
                        }
                        else
                        {
                            Status = STATUS_MEDALSAVE;
                            pYesNoMenu->SetLine(pYesNoMenu->FindEntry(GameText.pYes));
                        }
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
    mWinLoseTimer += WinLoseTimerStep;
}

/**
 * Finish the heats that were not skated and draw the player's result: a medal
 * with its prize money, or the names of the three winners and the player's place.
 */
void CCompetition::WinLoseDisplay()
{
    char buf[40];
    Sint32 our_placing;

    Mess_DeleteAll();
    while (mCurrentHeat < NUM_HEATS)
    {
        for (Uint8 entrant = 0; entrant < NUM_COMPETITORS; entrant++)
            CalcLadderScores(entrant);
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

    CalcPlacing();
    for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
        mCompetitors[mOrdering[i]].mPlacing = i;

    if (Competition_InMultiplayerContest)
        our_placing = mCompetitors[mCurrentCompetitor].mPlacing;
    else
        our_placing = mCompetitors[0].mPlacing;

    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
    if (CurrentMedalsFileRegion == NoPSXRegion) return;

    switch (our_placing)
    {
    case GoldPlace:
        Mess_DrawText(256, 40, GameText.pYouWinTheGold, 0);
        CreateMedal(MEDAL_GOLD);
        if (!mWinLoseCheer)
        {
            SFX_PlayX(SND_LEVELCHEER, NormalSoundVolume, 0);
            SFX_PlayX(SND_CROWDCHEER, NormalSoundVolume, 0);
            mWinLoseCheer = true;
        }
        break;
    case SilverPlace:
        Mess_DrawText(256, 40, GameText.pYouWinTheSilver, 0);
        CreateMedal(MEDAL_SILVER);
        if (!mWinLoseCheer)
        {
            SFX_PlayX(SND_LEVELCHEER, NormalSoundVolume, 0);
            SFX_PlayX(SND_CROWDCHEER, NormalSoundVolume, 0);
            mWinLoseCheer = true;
        }
        break;
    case BronzePlace:
        Mess_DrawText(256, 40, GameText.pYouWinTheBronze, 0);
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
        Mess_DrawText(256, 40, GameText.pYouLose, 0);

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
        sprintf(buf, "%s: %s", Stats[mCompetitors[first].mCharacter].Name, GameText.pFirstPlace);
        Mess_DrawText(256, 60, buf, 0);
        sprintf(buf, "%s: %s", Stats[mCompetitors[second].mCharacter].Name, GameText.pSecondPlace);
        Mess_DrawText(256, 70, buf, 0);
        sprintf(buf, "%s: %s", Stats[mCompetitors[third].mCharacter].Name, GameText.pThirdPlace);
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

        SCharacterProgress *pProgress = Career_GetCharacterProgress(GSkater[0]->mSkaterType);
        medal_mask = 0;
        if (pProgress->GoalMask[GLevel] & ANY_MEDAL_MASK) medal_mask = 1 << GLevel;

        Sint32 competition = 0;
        for (Sint32 i = 0; i < NUMLEVELS; i++)
        {
            if (Levels[i].isCompetition) CONTEST_MEDAL_MASK[competition++] = 1 << i;
        }

        bool lastCompetition = GLevel == LEVEL_BULLRING;
        if (mPrizeMoney != 0 && !WinLoseState) ShowCash(mPrizeMoney);
        Mess_SetScale(ZOOM_FULLSIZE_SCALE);
        Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
        if (lastCompetition)
        {
            if (!WinLoseState)
            {
                if (mWinLoseTimer > LastMedalMessageTime)
                {
                    WinLoseState = 1;
                }
                else
                {
                    mMedal1->mTimer = 0;
                }
            }
            else
            {
                mMedal1->mMaxWobbleAmplitude = mMedal1->mWobbleAmplitude = 2;
                mMedal1->mPos.vy = mMedal1->mOrgPos.vy - 5 * ONE;
                Mess_DrawText(256, 155, GameText.pNotBad, 0);
                Mess_DrawText(256, 175, GameText.pTakeABreak, 0);
                Mess_DrawText(256, 195, GameText.pEnjoyTheShow, 0);
            }
        }
    }

    if (MedalShown() && !mFading) Front_PrintCentredPrompt(GameText.pContinue);
}

/** Put the entrants in order of their total scores, best first. */
void CCompetition::CalcPlacing()
{
    for (Sint32 i = 0; i < NUM_COMPETITORS - 1; i++)
    {
        for (Sint32 j = i; j < NUM_COMPETITORS; j++)
        {
            Uint8 first = mOrdering[i];
            Uint8 second = mOrdering[j];
            if (mCompetitors[first].mTotalScore < mCompetitors[second].mTotalScore)
            {
                mOrdering[i] = second;
                mOrdering[j] = first;
            }
        }
    }
}

/**
 * Draw the standings: every entrant's scores of the three heats and the total of
 * the best two. The scores of this heat appear one by one, and the order changes
 * with them. After the last heat the score that does not count is dimmed.
 */
void CCompetition::LadderDisplay()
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
    sprintf(text_buf, GameText.pCompetitionStandings);
    Mess_DrawText(256, 50, text_buf, 0);

    Mess_SetTextJustify(LEFTJUSTIFY);
    Mess_SetScale(120);
    sprintf(text_buf, "        %s", GameText.pHeat);
    Mess_DrawText(220, 60, text_buf, 0);
    sprintf(text_buf, "    1        2      3        %s", GameText.pTotal);
    Mess_DrawText(220, 70, text_buf, 0);

    Mess_SetScale(200);
    for (i = 0; i < NUM_COMPETITORS; i++)
    {
        sprintf(text_buf, "%s", Stats[mCompetitors[mOrdering[i]].mCharacter].Name);
        if (mOrdering[i] == mCurrentCompetitor)
            Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
        else
            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
        Mess_DrawText(30, i * 14 + 80, text_buf, 0);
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
            CalcPlacing();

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
            {
                Mess_SetRGB(GrayLevel - dimness, GrayLevel - dimness, GrayLevel - dimness, 0);
            }
            else if (mOrdering[b] == mCurrentCompetitor)
                Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
            else
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);

            if (a < mCurrentHeat)
            {
                sprintf(text_buf, "%d.%d", mCompetitors[mOrdering[b]].mScore[a] / 10, mCompetitors[mOrdering[b]].mScore[a] % 10);
                Mess_DrawText(a * 50 + 230, b * 14 + 80, text_buf, 0);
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
                Mess_DrawText(a * 50 + 230, b * 14 + 80, text_buf, 0);

                if (mOrdering[b] == mCurrentCompetitor)
                    Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
                else
                    Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
                if (b * LADDER_SCORE_TIME < mLadderTimer || mCurrentHeat != 0)
                {
                    sprintf(text_buf, "%d.%d", mCompetitors[mOrdering[b]].mTotalScore / 10, mCompetitors[mOrdering[b]].mTotalScore % 10);
                }
                else
                {
                    sprintf(text_buf, "-");
                }
                Mess_DrawText(410, b * 14 + 80, text_buf, 0);
            }

            if (mCurrentHeat < a)
            {
                sprintf(text_buf, "-");
                Mess_DrawText(a * 50 + 250, b * 14 + 80, text_buf, 0);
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
                sprintf(next, GameText.pPlayerUpNext, player);
                Mess_SetTextJustify(CENTREJUSTIFY);
                Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
                Mess_DrawText(256, 198, next, 0);
            }
        }
        Front_PrintCentredPrompt(GameText.pContinue);
    }
}

/** Score the first entrant's heat as the judges' screen opens and run its timer. */
void CCompetition::JudgeLogic()
{
    if (mJudgeTimer == 0)
    {
        mJudgeFullyDisplayed = false;
        Utils_InitialRand(Vblanks + GSkater[0]->mPos.vx);
        CalcJudgeScores(0);
    }
    mJudgeTimer++;
}

/**
 * Draw the judges' scores as they come in, dim the lowest and the highest, and
 * then show the heat's score.
 */
void CCompetition::JudgeDisplay()
{
    char text_buf[48];

    Mess_DeleteAll();
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    Mess_SetTextJustify(CENTREJUSTIFY);
    Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
    sprintf(text_buf, GameText.pPlayerHeatOver, mCompetitors[mCurrentCompetitor].mPlayer + 1, mCurrentHeat + 1);
    Mess_DrawText(256, 40, text_buf, 0);
    Mess_DrawText(256, 70, GameText.pJudgesScores, 0);
    Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
    Mess_SetTextJustify(LEFTJUSTIFY);

    Sint32 dimness = 0;
    if (mJudgeTimer > NUM_JUDGES * JUDGE_SCORE_TIME) dimness = (mJudgeTimer - NUM_JUDGES * JUDGE_SCORE_TIME) * DimnessStep;
    if (dimness > MaxDimness) dimness = MaxDimness;

    for (Sint32 i = 0; i < NUM_JUDGES; i++)
    {
        if (mJudgeTimer == i * JUDGE_SCORE_TIME + 1) SFX_PlayX(SND_LEADER5, NormalSoundVolume, 0);
        if (i * JUDGE_SCORE_TIME < mJudgeTimer)
            sprintf(text_buf, "%s %d     %d.%d", GameText.pJudge, i + 1, mJudgesScore[i] / 10, mJudgesScore[i] % 10);
        else
            sprintf(text_buf, "%s %d", GameText.pJudge, i + 1);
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
        sprintf(text_buf, "%s %d %s - ", GameText.pHeat, mCurrentHeat + 1, GameText.pScore);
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

/**
 * Draw the texts of a heat's introduction: the level, city and heat scroll by
 * below. With several players, which never happens, a growing line above tells who
 * is next.
 */
void CCompetition::MarqueeDisplay()
{
    char text[24];

    if (mMarqueeTimer == 0 && mCurrentHeat == 0 && !mIntroSounded && !Competition_InMultiplayerContest)
    {
        if (GLevel == LEVEL_MARSEILLE) SFX_PlayX(SND_COMPETITION_INTRO, NormalSoundVolume, 0);
        mIntroSounded = true;
    }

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
                sprintf(text, GameText.pPlayerGo, mCompetitors[mCurrentCompetitor].mPlayer + 1);
            }
            else
            {
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
                sprintf(text, GameText.pPlayerGetReady, mCompetitors[mCurrentCompetitor].mPlayer + 1);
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

/** How long a digit of the prize money swells and shrinks again, by mWinLoseTimer, and how fast. */
enum { CashDigitSwellTime = 10, CashDigitSwell = 48 };

/**
 * Write one digit of the prize money: a random one until its time comes, then
 * the right one, which swells for a moment.
 */
#define MAKE_CASH_DIGIT(text, digit, start)                                                                     \
    if (mWinLoseTimer >= start)                                                                                 \
    {                                                                                                           \
        sprintf(text, "%c", digit);                                                                             \
        if (mWinLoseTimer > start + CashDigitSwellTime)                                                         \
            Mess_SetScale(ZOOM_FULLSIZE_SCALE);                                                                 \
        else if (mWinLoseTimer > start + CashDigitSwellTime / 2)                                                \
            Mess_SetScale((start + CashDigitSwellTime - mWinLoseTimer) * CashDigitSwell + ZOOM_FULLSIZE_SCALE); \
        else                                                                                                    \
            Mess_SetScale((mWinLoseTimer - start) * CashDigitSwell + ZOOM_FULLSIZE_SCALE);                      \
        Mess_SetRGB(red, GrayLevel, GrayLevel, 0);                                                              \
    }                                                                                                           \
    else                                                                                                        \
    {                                                                                                           \
        sprintf(text, "%1d", Rnd(10));                                                                          \
    }

/**
 * Show the prize money, whose digits roll and stop one after the other from the
 * right, and add it to the skater's cash the first time.
 */
void CCompetition::ShowCash(Sint32 cash)
{
    char digits[8];
    /** The characters of "$123,456", a string of one character each. */
    char text[8][2];
    Uint8 red = mWinLoseTimer % (256 - GrayLevel) + GrayLevel;

    sprintf(digits, "%6.6d", cash);
    sprintf(text[0], "$");
    Mess_SetScale(160);
    Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
    Mess_DrawText(256, 160, GameText.pPrizeMoney, 0);
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    Mess_DrawText(176, 180, text[0], 0);

    if (mWinLoseTimer > 0 && mWinLoseTimer < 130 && mWinLoseTimer % 20 == 0) SFX_PlayX(SND_LEADER5, NormalSoundVolume, 0);

    MAKE_CASH_DIGIT(text[1], digits[0], 120);
    if (cash > 99999) Mess_DrawText(196, 180, text[1], 0);
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    MAKE_CASH_DIGIT(text[2], digits[1], 100);
    if (cash >= 10000) Mess_DrawText(216, 180, text[2], 0);
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    MAKE_CASH_DIGIT(text[3], digits[2], 80);
    if (cash >= 1000) Mess_DrawText(236, 180, text[3], 0);
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    MAKE_CASH_DIGIT(text[5], digits[3], 60);
    if (cash >= 100) Mess_DrawText(276, 180, text[5], 0);
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    MAKE_CASH_DIGIT(text[6], digits[4], 40);
    if (cash >= 10) Mess_DrawText(296, 180, text[6], 0);
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    MAKE_CASH_DIGIT(text[7], digits[5], 20);
    Mess_DrawText(316, 180, text[7], 0);

    sprintf(text[4], "%c", ',');
    Mess_SetScale(ZOOM_FULLSIZE_SCALE);
    if (cash >= 1000) Mess_DrawText(256, 180, text[4], 0);

    if (!mCashGiven)
    {
        SCharacterProgress *pProgress = Career_GetCharacterProgress(GSkater[0]->mSkaterType);
        pProgress->CareerEarnings += cash;
        pProgress->Cash += cash;
        mCashGiven = true;
    }
}

/** Numbers of players that can share a contest. */
static char *const ContestPlayerNames[NUM_COMPETITORS] = {"1", "2", "3", "4", "5", "6", "7", "8"};

/**
 * Load the pictures and set up the menu, with a line for each number of players, and the
 * button prompts. How is a best guess.
 */
ContestPlayersScreen::ContestPlayersScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mBackground->removeFromMemory();
    mFinishUp = false;

    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mItem[i] = 0;

    mMenu = new VerticalMenu2(0, 0, SCREENWIDTH, SCREENHEIGHT, JUST_CENTER, JUST_CENTER, 3);

    mProps = new TextMenuProperties;
    mProps->TheFont = *FontManager::GetFont("mainf.fnt");
    mProps->TheFont.JustX = JUST_CENTER;
    mProps->TheFont.JustY = JUST_BASELINE;
    mTitleProps = new TextMenuProperties;
    *mTitleProps = *mProps;

    mItem[0] = new TitleMenuItem(MenuTitleId, GameText.pNumberOfPlayers, *mTitleProps, true);
    for (Sint32 i = 0; i < NUM_COMPETITORS; i++)
        mItem[i + 1] = new TextMenuItem(i + 1, ContestPlayerNames[i], *mProps);
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mItem[i]) mMenu->addItem(mItem[i]);
    }

    mpLeftArrow = new Sprite2("s2arrow2.bmp", 1, 0, 0);
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow1.bmp", 1, 0, 0);
    mpRightArrow->removeFromMemory();

    mMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mMenu->activate();

    addItem(new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptSelect, &mFont2, 115, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 228, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 333, PromptY, StartAtHome, HiddenPromptY));
}

/** Load the pictures and set up the menu and the button prompts. How is a best guess. */
ContestDifficultyScreen::ContestDifficultyScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mBackground->removeFromMemory();
    mFinishUp = false;

    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mItem[i] = 0;

    mMenu = new VerticalMenu2(0, 0, SCREENWIDTH, SCREENHEIGHT, JUST_CENTER, JUST_CENTER, 3);

    mProps = new TextMenuProperties;
    mProps->TheFont = *FontManager::GetFont("mainf.fnt");
    mProps->TheFont.JustX = JUST_CENTER;
    mProps->TheFont.JustY = JUST_BASELINE;
    mTitleProps = new TextMenuProperties;
    *mTitleProps = *mProps;

    mItem[0] = new TitleMenuItem(MenuTitleId, GameText.pDifficulty, *mTitleProps, true);
    mItem[1] = new TextMenuItem(0, GameText.pAmateur, *mProps);
    mItem[2] = new TextMenuItem(1, GameText.pPro, *mProps);
    mItem[3] = new TextMenuItem(2, GameText.pInsane, *mProps);
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mItem[i]) mMenu->addItem(mItem[i]);
    }

    mpLeftArrow = new Sprite2("s2arrow2.bmp", 1, 0, 0);
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow1.bmp", 1, 0, 0);
    mpRightArrow->removeFromMemory();
    mMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mMenu->activate();

    addItem(new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptSelect, &mFont2, 115, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 228, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 333, PromptY, StartAtHome, HiddenPromptY));
}

/** Never used; its name is a best guess. */
static Sint32 UnusedCashState = 0;
