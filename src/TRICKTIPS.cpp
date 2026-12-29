// TRICKTIPS.cpp -- Trick tips: the hint messages shown during career play,
// chosen from what the skater has been doing.

#include "TYPES.h"
#include "TRICKTIPS.h"
#include "globals.h"
#include "DEMOTIMER.h"
#include "GLEVEL.h"
#include "VIDEOINFO.h"
#include "MAIN.h"
#include "STATS.h"

#include "SVIDEOINFO.h"

#include "CBRUCE.h"
#include "CAREER.h"
#include "MESS.h"
#include "PAD.h"

/** Occasion on which a tip is shown. */
enum ETipOccurance {
    START_TIP = 0,
    BAIL_TIP = 1,
    ANYTIME_TIP = 2,
};

/** One trick tip: when it may be shown, and its message lines. */
struct CTrickTipText {
    ETipOccurance mOccurance;
    Uint8 mLineCount;
    char *mLine1;
    char *mLine2;
    char *mLine3;
};

/** What the skater has been doing since the level began, and the tip on screen. */
struct CTrickTipMonitor : CClass {
    /** Queues of tips for each occasion.  Nothing uses them. */
    Sint32 mShowAsNeededQueue[6];
    Sint32 mShowAsNeededIndex;
    Sint32 mShowAfterBailQueue[6];
    Sint32 mShowAfterBailIndex;
    Sint32 mShowAtStartQueue[6];
    Sint32 mShowAtStartIndex;
    /** Frames of the level so far, at the last tip, and since the last jump. */
    Uint32 mTimer;
    Uint32 mLastTipTime;
    Uint32 mJumpTimer;
    CBruce *pSkater;
    /** Not used. */
    char mTipLine1Buf[40];
    /** The heading, and the three lines of the tip. */
    char *mTipLine1;
    char *mTipLine2;
    char *mTipLine3;
    char *mTipLine4;
    /** Frames the tip stays on screen. */
    Uint32 mTipTimer;
    /**
     * The skater's own counters as they were last seen.  Those of the trick
     * bails, airs and rails are cleared but never compared.
     */
    Sint32 mOldBails;
    Sint32 mOldPerpendicularBails;
    Sint32 mOldTrickBails;
    Sint32 mOldRailBails;
    Sint32 mOldJumps;
    Sint32 mOldWeakJumps;
    Sint32 mOldAirs;
    Sint32 mOldTricks;
    Sint32 mOldRails;
    Sint32 mOldAirPolys;
    Sint32 mOldAirPolyBreaks;
    Sint32 mOldBigAirs;
    Sint32 mOldGrinds;
    /**
     * How often each thing happened, for some since the last tip about it.  Those
     * of the trick bails, airs, tricks and rails are never counted.
     */
    Sint32 mBailCounter;
    Sint32 mPerpendicularBailCounter;
    Sint32 mTrickBailCounter;
    Sint32 mRailBailCounter;
    Sint32 mJumpCounter;
    Sint32 mWeakJumpCounter;
    Sint32 mAirCounter;
    Sint32 mTrickCounter;
    Sint32 mRailCounter;
    Sint32 mAirPolyCounter;
    Sint32 mAirPolyBreakCounter;
    Sint32 mBigAirCounter;
    Sint32 mGrindCounter;
    /** Frames for which Up has been held. */
    Sint32 mHoldingForwardCounter;
    /** Set at the start and never read. */
    bool mOkayToShow;

    void Init();
    void Update();
    void Display(Uint16 xpos);
    Sint32 TipBank(Sint32 tip);
    Sint32 GetNextTip(ETipOccurance occurance);
    Sint32 GetStartTip();
    void ShowTip(Sint32 tip);
    void ForgetTip(Sint32 tip);
};

/** The trick tips that the skater can bring about, by their places in TRICKTIP. */
enum ETrickTip {
    TIP_DONTHOLDFORWARD = 1,
    TIP_LAND_STRAIGHT = 2,
    TIP_FINISH_TRICKS = 3,
    TIP_XTOJUMPHIGHER = 5,
    TIP_BIGAIR = 6,
    TIP_GRIND = 8,
    TIP_DPADTOBALANCE = 9,

    NUM_TIPS = 26
};

/** Place, movement and times of the tips.  Times are in frames. */
enum TrickTipsConstant {
    TRICKTIPS_XPOS = 20,
    TRICKTIPS_YPOS = 100,
    TRICKTIPS_SLIDE_FRAMES = 10,
    TRICKTIPS_SLIDE_DISTANCE = 40,
    TRICK_TIP_SCALE = 220,
    TRICKTIPS_FIRE_SCALE = 256,
    TRICK_TIP_TIME = 200,
    HOLD_FORWARD_TIME = 150,
    MIN_TIME_BETWEEN_TIPS = 600
};

/** Tips that have a bit in one word of tip flags. */
enum { TRICKTIPS_PER_BANK = 32 };

/** Index that stands for no tip. */
enum { NoTrickTip = -1 };

/** Mistakes and weak jumps after which a tip is due, and big airs of a skater who needs none about them. */
enum { TRICKTIPS_MISTAKES = 3, TRICKTIPS_WEAK_JUMPS = 5, TRICKTIPS_BIG_AIRS = 3 };

/** Headings of a tip that is shown for the first and for the second time. */
char *TEXT_TIP = "TIP: ";
char *TEXT_REMEMBER = "REMEMBER: ";

/** Every trick tip, with an empty one at the end. */
static const CTrickTipText TRICKTIP[NUM_TIPS + 1] = {
    { START_TIP, 2, "HOLD JUMP TO",
      "CROUCH AND", "GO FASTER" },
    { ANYTIME_TIP, 2, "DONT HOLD FORWARD",
      "UNLESS YOU WANT", "TO LEAVE RAMPS" },
    { BAIL_TIP, 2, "LAND STRAIGHT TO",
      "AVOID BAILING", 0 },
    { BAIL_TIP, 2, "FINISH YOUR TRICKS",
      "BEFORE LANDING", 0 },
    { ANYTIME_TIP, 2, "RELEASE X TO JUMP (OLLIE)", 0, 0 },
    { ANYTIME_TIP, 2, "HOLD JUMP LONGER",
      "TO OLLIE HIGHER", 0 },
    { ANYTIME_TIP, 2, "RELEASE JUMP AT",
      "THE TOP OF RAMPS", "FOR BIG AIR" },
    { ANYTIME_TIP, 2, "HOLD FORWARD TO",
      "GET OVER POOL LIP", 0 },
    { START_TIP, 2, "PRESS GRIND",
      "BUTTON NEAR", "RAILS AND LIPS" },
    { BAIL_TIP, 2, "USE LEFT AND",
      "RIGHT TO BALANCE", "WHILE GRINDING" },
    { ANYTIME_TIP, 2, "PRESS JUMP WHILE",
      "GRINDING TO OLLIE OUT", 0 },
    { START_TIP, 2, "LANDING TRICKS",
      "INCREASES YOUR", "TOP SPEED" },
    { START_TIP, 2, "VARY YOUR",
      "TRICKS FOR", "HIGHER SCORES" },
    { START_TIP, 2, "LOOK FOR GAPS",
      "TO JUMP FOR", "EXTRA POINTS" },
    { START_TIP, 2, "GRIND EVERY",
      "LIP AND EDGE", 0 },
    { START_TIP, 2, "SCORE POINTS",
      "TO FILL YOUR", "SPECIAL BAR" },
    { START_TIP, 2, "SPIN VERT TRICKS",
      "540 OR 720 FOR", "HUGE MULTIPIERS" },
    { START_TIP, 2, "ATTEMPT SPECIAL",
      "TRICKS WHEN", "POWERED UP" },
    { START_TIP, 2, "EARN TAPES",
      "BY COMPLETING", "LEVEL GOALS" },
    { START_TIP, 2, "TAPES UNLOCK",
      "NEW LEVELS", "AND DECKS" },
    { START_TIP, 1, "TAP UP",
      "THEN JUMP", "TO NOLLIE" },
    { START_TIP, 2, "DOUBLE TAP UP",
      "THEN JUMP", "TO FASTPLANT" },
    { START_TIP, 2, "USE FASTPLANTS",
      "TO LAUNCH TO", "HIGH LEDGES" },
    { START_TIP, 1, "USE R1 AND L1",
      "TO SPIN FASTER", 0 },
    { START_TIP, 2, "OLLIE INTO WALL",
      "AND HIT GRIND", "TO WALLRIDE" },
    { START_TIP, 2, "HOLD UP AND",
      "GRIND TO DO A", "HANDPLANT" },
    { START_TIP, 2, 0, 0, 0 },
};

/** The one trick-tip monitor. */
static CTrickTipMonitor TrickTipMonitor;

/** The bit of a tip in its word of tip flags. */
#define TipBit(tip, tip_bank) (1 << ((tip) - (tip_bank) * TRICKTIPS_PER_BANK))

/**
 * Draw the tip on screen, which slides in from the left and out again, and
 * take it away when its time is over.
 *
 * @param xpos  Place of its left edge while it stands still.
 */
inline void CTrickTipMonitor::Display(Uint16 xpos)
{
    if (mTipLine1 != 0) {
        Uint16 frames = TRICK_TIP_TIME - mTipTimer;
        if (frames < TRICKTIPS_SLIDE_FRAMES) {
            xpos -= (TRICKTIPS_SLIDE_FRAMES - frames) * TRICKTIPS_SLIDE_DISTANCE;
        }

        if (mTipTimer < TRICKTIPS_SLIDE_FRAMES) {
            xpos -= (TRICKTIPS_SLIDE_FRAMES - mTipTimer) * TRICKTIPS_SLIDE_DISTANCE;
        }

        Mess_SetTextJustify(LEFTJUSTIFY);
        Mess_SetRGB(128, 128, 0, 0);
        Mess_SetScale(TRICK_TIP_SCALE);
        Mess_DrawPanelText(xpos, TRICKTIPS_YPOS, mTipLine1, 0, 0, TRICKTIPS_FIRE_SCALE);

        if (mTipLine2 != 0) {
            Mess_DrawPanelText(
                xpos, Mess_GetScale() / 11 + TRICKTIPS_YPOS, mTipLine2,
                0, 0, TRICKTIPS_FIRE_SCALE);
        }

        if (mTipLine3 != 0) {
            Mess_DrawPanelText(
                xpos, Mess_GetScale() / 11 * 2 + TRICKTIPS_YPOS, mTipLine3,
                0, 0, TRICKTIPS_FIRE_SCALE);
        }

        if (mTipLine4 != 0) {
            Mess_DrawPanelText(
                xpos, Mess_GetScale() / 11 * 3 + TRICKTIPS_YPOS, mTipLine4,
                0, 0, TRICKTIPS_FIRE_SCALE);
        }

        mTipTimer--;
        if (mTipTimer == 0) {
            mTipLine4 = 0;
            mTipLine3 = 0;
            mTipLine2 = 0;
            mTipLine1 = 0;
        }
    }
}

/**
 * Start over at the beginning of a level: no tip on screen and nothing counted.
 * Only the counts of big jumps are left as they are, a mistake of the original.
 */
inline void CTrickTipMonitor::Init()
{
    mTimer = 0;
    mLastTipTime = 0;
    mJumpTimer = 0;
    mBailCounter = 0;
    mPerpendicularBailCounter = 0;
    mTrickBailCounter = 0;
    mRailBailCounter = 0;
    mJumpCounter = 0;
    mWeakJumpCounter = 0;
    mAirCounter = 0;
    mTrickCounter = 0;
    mRailCounter = 0;
    mAirPolyCounter = 0;
    mAirPolyBreakCounter = 0;
    mGrindCounter = 0;
    mTipTimer = 0;
    mTipLine1 = 0;
    mTipLine2 = 0;
    mTipLine3 = 0;
    mTipLine4 = 0;
    mOldBails = 0;
    mOldPerpendicularBails = 0;
    mOldTrickBails = 0;
    mOldRailBails = 0;
    mOldJumps = 0;
    mOldWeakJumps = 0;
    mOldAirs = 0;
    mOldTricks = 0;
    mOldRails = 0;
    mOldAirPolys = 0;
    mOldAirPolyBreaks = 0;
    mOldGrinds = 0;
    mHoldingForwardCounter = 0;
    mOkayToShow = true;
}

/**
 * Return which of the two words of tip flags in the career has the bit of a tip.
 * Nothing is returned for a number that needs a third word.
 */
inline Sint32 CTrickTipMonitor::TipBank(Sint32 tip)
{
    if (tip < TRICKTIPS_PER_BANK)
        return 0;
    else if (tip < TRICKTIPS_PER_BANK * 2)
        return 1;
}

/**
 * Find the first tip for an occasion that has not been shown yet.
 *
 * @param occurance  The occasion.
 * @return Its index in TRICKTIP, or NoTrickTip when all of them have been shown.
 */
inline Sint32 CTrickTipMonitor::GetNextTip(ETipOccurance occurance)
{
    for (Sint32 i = 0; i < NUM_TIPS; i++)
    {
        if (TRICKTIP[i].mOccurance == occurance)
        {
            if (((GCareer.Options.TrickTipUsed[TipBank(i)] >> (i - TipBank(i) * TRICKTIPS_PER_BANK)) & 1) == 0)
                return i;
        }
    }
    return NoTrickTip;
}

/** Find the first tip for the start of a level that has not been shown yet. */
inline Sint32 CTrickTipMonitor::GetStartTip()
{
    return GetNextTip(START_TIP);
}

/**
 * Put a trick tip on screen.  Nothing is shown within MIN_TIME_BETWEEN_TIPS of
 * the last tip or the start of the level, with tips switched off, or when the
 * level leaves the tip out.
 * A tip is shown as a tip the first time and as a reminder the second time;
 * after that it is not shown again.
 *
 * @param tip  Its index in TRICKTIP.
 */
inline void CTrickTipMonitor::ShowTip(Sint32 tip)
{
    if (mTimer != 0 && mTimer < mLastTipTime + MIN_TIME_BETWEEN_TIPS)
        return;

    mLastTipTime = mTimer;

    Sint32 tip_bank = TipBank(tip);
    if (!GCareer.Options.TrickTipsEnabled)
        return;
    if ((Levels[GLevel].TrickTipMask[tip_bank] >> (tip - tip_bank * TRICKTIPS_PER_BANK)) & 1)
        return;

    Sint32 tip_mask = GCareer.Options.TrickTipMask[tip_bank] & TipBit(tip, tip_bank);
    Sint32 tip_used = GCareer.Options.TrickTipUsed[tip_bank] & TipBit(tip, tip_bank);
    GCareer.Options.TrickTipUsed[tip_bank] |= TipBit(tip, tip_bank);
    if (tip_mask)
        return;

    if (tip_used)
    {
        mTipLine1 = TEXT_REMEMBER;
        GCareer.Options.TrickTipMask[tip_bank] |= TipBit(tip, tip_bank);
    }
    else
    {
        mTipLine1 = TEXT_TIP;
    }

    mTipLine2 = TRICKTIP[tip].mLine1;
    mTipLine3 = TRICKTIP[tip].mLine2;
    mTipLine4 = TRICKTIP[tip].mLine3;
    mTipTimer = TRICK_TIP_TIME;
}

/**
 * Never show a trick tip again: the skater has just done what it says.
 *
 * @param tip  Its index in TRICKTIP, which must be below TRICKTIPS_PER_BANK.
 */
inline void CTrickTipMonitor::ForgetTip(Sint32 tip)
{
    GCareer.Options.TrickTipUsed[0] |= 1 << tip;
    GCareer.Options.TrickTipMask[0] |= 1 << tip;
}

/**
 * Watch what the skater does and put a tip on screen when one is due: one for
 * the start of a level in the first frame, and later one about what keeps going
 * wrong.  Nothing happens in a competition, while a replay plays, outside a
 * career game, or once the time of the demo is up.
 */
inline void CTrickTipMonitor::Update()
{
    if (Levels[GLevel].isCompetition ||
        GVInfo1.VideoMode == VIDEO_PLAYBACK ||
        GVInfo2.VideoMode == VIDEO_PLAYBACK ||
        DemoTimer == 0 ||
        GGame != GAME_CAREER)
    {
        return;
    }

    pSkater = SKATER_FIRST;

    if (mTimer == 0)
    {
        // The steps of ShowTip, for the first tip. The test of the time always passes.
        Sint32 tip = GetStartTip();
        if (tip >= 0 &&
            (mTimer == 0 || mLastTipTime + MIN_TIME_BETWEEN_TIPS <= mTimer))
        {
            mLastTipTime = mTimer;

            Sint32 tip_bank;
            Sint32 tip_used;
            Sint32 tip_mask;
            tip_bank = TipBank(tip);
            if (GCareer.Options.TrickTipsEnabled &&
                ((Levels[GLevel].TrickTipMask[tip_bank] >> (tip - tip_bank * TRICKTIPS_PER_BANK)) & 1) == 0)
            {
                tip_mask = GCareer.Options.TrickTipMask[tip_bank];
                tip_used = GCareer.Options.TrickTipUsed[tip_bank];
                GCareer.Options.TrickTipUsed[tip_bank] |= TipBit(tip, tip_bank);
                tip_mask &= TipBit(tip, tip_bank);
                tip_used &= TipBit(tip, tip_bank);
                if (tip_mask == 0)
                {
                    if (tip_used)
                    {
                        mTipLine1 = TEXT_REMEMBER;
                        GCareer.Options.TrickTipMask[tip_bank] |= TipBit(tip, tip_bank);
                    }
                    else
                    {
                        mTipLine1 = TEXT_TIP;
                    }

                    mTipLine2 = TRICKTIP[tip].mLine1;
                    mTipLine3 = TRICKTIP[tip].mLine2;
                    mTipLine4 = TRICKTIP[tip].mLine3;
                    mTipTimer = TRICK_TIP_TIME;
                }
            }
        }
    }

    mTimer++;
    mJumpTimer++;

    if (mOldTricks < pSkater->mTricks)
    {
        mOldTricks = pSkater->mTricks;
    }

    if (mOldGrinds < pSkater->mNumGrinds)
    {
        mOldGrinds = pSkater->mNumGrinds;
        mGrindCounter++;
        ForgetTip(TIP_GRIND);
    }

    if (mOldJumps < pSkater->mJumps)
    {
        mOldJumps = pSkater->mJumps;
        mJumpTimer = 0;
        mJumpCounter++;
    }

    if (mJumpTimer > MIN_TIME_BETWEEN_TIPS)
    {
        mJumpTimer = 0;
    }

    if (Pad[0].Up.Pressed || Pad[1].Up.Pressed)
    {
        mHoldingForwardCounter++;
    }
    else
    {
        mHoldingForwardCounter = 0;
    }

    if (mHoldingForwardCounter > HOLD_FORWARD_TIME)
    {
        ShowTip(TIP_DONTHOLDFORWARD);
        mHoldingForwardCounter = 0;
    }

    if (mOldAirPolyBreaks < pSkater->mAirPolyBreaks)
    {
        mOldAirPolyBreaks = pSkater->mAirPolyBreaks;
        mAirPolyBreakCounter++;

        if (mAirPolyBreakCounter >= TRICKTIPS_MISTAKES)
        {
            mAirPolyBreakCounter = 0;

            if (mBigAirCounter < TRICKTIPS_BIG_AIRS)
            {
                ShowTip(TIP_BIGAIR);
            }
        }
    }

    if (mOldAirPolys < pSkater->mAirPolys)
    {
        mOldAirPolys = pSkater->mAirPolys;
        mAirPolyCounter++;
    }

    if (mOldBigAirs < pSkater->mBigAirs)
    {
        mOldBigAirs = pSkater->mBigAirs;
        mBigAirCounter++;
    }

    if (mOldWeakJumps < pSkater->mWeakJumps)
    {
        mOldWeakJumps = pSkater->mWeakJumps;
        mWeakJumpCounter++;

        if (mWeakJumpCounter >= TRICKTIPS_WEAK_JUMPS)
        {
            ShowTip(TIP_XTOJUMPHIGHER);
            mWeakJumpCounter = 0;
        }
    }

    if (mOldBails < pSkater->mBails)
    {
        mOldBails = pSkater->mBails;
        mBailCounter++;

        if (mBailCounter >= TRICKTIPS_MISTAKES)
        {
            ShowTip(TIP_FINISH_TRICKS);
            mBailCounter = 0;
        }
    }

    if (mOldPerpendicularBails < pSkater->mPerpendicularBails)
    {
        mOldPerpendicularBails = pSkater->mPerpendicularBails;
        mPerpendicularBailCounter++;

        if (mPerpendicularBailCounter >= TRICKTIPS_MISTAKES)
        {
            ShowTip(TIP_LAND_STRAIGHT);
            mPerpendicularBailCounter = 0;
        }
    }

    if (mOldRailBails < pSkater->mRailBails)
    {
        mOldRailBails = pSkater->mRailBails;
        mRailBailCounter++;

        if (mRailBailCounter >= TRICKTIPS_MISTAKES)
        {
            ShowTip(TIP_DPADTOBALANCE);
            mRailBailCounter = 0;
        }
    }
}

/** Draw the tip that is on screen. */
void TrickTips_Display(void)
{
    TrickTipMonitor.Display(TRICKTIPS_XPOS);
}

/** Forget what was counted and shown, at the start of a level. */
void TrickTips_Init(void)
{
    TrickTipMonitor.Init();
}

/** Watch the skater for one frame and put a tip on screen when one is due. */
void TrickTips_Update(void)
{
    TrickTipMonitor.Update();
}
