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
#include "MECHLIST.h"

/** Scheduling class of a trick-tip descriptor. */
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

/** Persistent counters and display state for the trick-tip system. */
struct CTrickTipMonitor : CClass {
    Sint32 mShowAsNeededQueue[6];
    Sint32 mShowAsNeededIndex;
    Sint32 mShowAfterBailQueue[6];
    Sint32 mShowAfterBailIndex;
    Sint32 mShowAtStartQueue[6];
    Sint32 mShowAtStartIndex;
    Uint32 mTimer;
    Uint32 mLastTipTime;
    Uint32 mJumpTimer;
    CBruce *pSkater;
    char mTipLine1Buf[40];
    char *mTipLine1;
    char *mTipLine2;
    char *mTipLine3;
    char *mTipLine4;
    Uint32 mTipTimer;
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
    Sint32 mHoldingForwardCounter;
    bool mOkayToShow;
};

enum TrickTipsConstant {
    TrickTipsDescriptorCount = 26,
    TrickTipsPanelX = 20,
    TrickTipsPanelY = 100,
    TrickTipsSlideFrames = 10,
    TrickTipsSlideDistance = 40,
    TrickTipsTextScale = 220,
    TrickTipsFireScale = 256,
    TrickTipsDisplayFrames = 200,
    TrickTipsHoldingForwardFrames = 150,
    TrickTipsReminderDelay = 600
};

/** Labels prepended to trick-tip and reminder messages. */
char *TEXT_TIP = "TIP: ";
char *TEXT_REMEMBER = "REMEMBER: ";

/**
 * Trick-tip descriptors and their message lines.
 */
static const CTrickTipText TRICKTIP[27] = {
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

/** Process-lifetime trick-tip monitor. */
static CTrickTipMonitor TrickTipMonitor;

// Functions

/**
 * Draws the active trick-tip text panel and clears it when its timer expires.
 */
void TrickTips_Display(void) {
    Uint16 xpos = TrickTipsPanelX;

    if (TrickTipMonitor.mTipLine1 != 0) {
        if ((Uint16)(TrickTipsDisplayFrames -
                             TrickTipMonitor.mTipTimer) <
            TrickTipsSlideFrames) {
            xpos -= (TrickTipsSlideFrames -
                     (Uint16)(TrickTipsDisplayFrames -
                                      TrickTipMonitor.mTipTimer)) *
                TrickTipsSlideDistance;
        }

        if (TrickTipMonitor.mTipTimer < TrickTipsSlideFrames) {
            xpos -= (TrickTipsSlideFrames - TrickTipMonitor.mTipTimer) *
                TrickTipsSlideDistance;
        }

        Mess_SetTextJustify(1);
        Mess_SetRGB(128, 128, 0, 0);
        Mess_SetScale(TrickTipsTextScale);
        Mess_DrawPanelText(
            xpos, TrickTipsPanelY, TrickTipMonitor.mTipLine1,
            0, 0, TrickTipsFireScale);

        if (TrickTipMonitor.mTipLine2 != 0) {
            Mess_DrawPanelText(
                xpos, (Mess_GetScale() / 11) + TrickTipsPanelY,
                TrickTipMonitor.mTipLine2,
                0, 0, TrickTipsFireScale);
        }

        if (TrickTipMonitor.mTipLine3 != 0) {
            Mess_DrawPanelText(
                xpos, ((Mess_GetScale() / 11) * 2) +
                      TrickTipsPanelY,
                TrickTipMonitor.mTipLine3,
                0, 0, TrickTipsFireScale);
        }

        if (TrickTipMonitor.mTipLine4 != 0) {
            Mess_DrawPanelText(
                xpos, ((Mess_GetScale() / 11) * 3) +
                      TrickTipsPanelY,
                TrickTipMonitor.mTipLine4,
                0, 0, TrickTipsFireScale);
        }

        TrickTipMonitor.mTipTimer--;
        if (TrickTipMonitor.mTipTimer == 0) {
            TrickTipMonitor.mTipLine4 = 0;
            TrickTipMonitor.mTipLine3 = 0;
            TrickTipMonitor.mTipLine2 = 0;
            TrickTipMonitor.mTipLine1 = 0;
        }
    }
}

/**
 * Reset the monitor timers, counters, and active text.
 */
void TrickTips_Init(void) {
    CTrickTipMonitor &monitor = TrickTipMonitor;
    monitor.mTimer = 0;
    monitor.mLastTipTime = 0;
    monitor.mJumpTimer = 0;
    monitor.mBailCounter = 0;
    monitor.mPerpendicularBailCounter = 0;
    monitor.mTrickBailCounter = 0;
    monitor.mRailBailCounter = 0;
    monitor.mJumpCounter = 0;
    monitor.mWeakJumpCounter = 0;
    monitor.mAirCounter = 0;
    monitor.mTrickCounter = 0;
    monitor.mRailCounter = 0;
    monitor.mAirPolyCounter = 0;
    monitor.mAirPolyBreakCounter = 0;
    monitor.mGrindCounter = 0;
    monitor.mTipTimer = 0;
    monitor.mTipLine1 = 0;
    monitor.mTipLine2 = 0;
    monitor.mTipLine3 = 0;
    monitor.mTipLine4 = 0;
    monitor.mOldBails = 0;
    monitor.mOldPerpendicularBails = 0;
    monitor.mOldTrickBails = 0;
    monitor.mOldRailBails = 0;
    monitor.mOldJumps = 0;
    monitor.mOldWeakJumps = 0;
    monitor.mOldAirs = 0;
    monitor.mOldTricks = 0;
    monitor.mOldRails = 0;
    monitor.mOldAirPolys = 0;
    monitor.mOldAirPolyBreaks = 0;
    monitor.mOldGrinds = 0;
    monitor.mHoldingForwardCounter = 0;
    monitor.mOkayToShow = true;
}

/** Returns the career bitfield bank containing a trick-tip index. */
static inline Sint32 TrickTips_GetBank(Sint32 tip)
{
    if (tip < 32)
    {
        return 0;
    }
    else if (tip < 64)
    {
        return 1;
    }
}

/**
 * Find the first trick tip that is still to be shown.
 *
 * @return Its index in TRICKTIP, or -1 when every tip has been used.
 */
static inline Sint32 TrickTips_FirstUnusedTip(void)
{
    for (Sint32 i = 0; i < TrickTipsDescriptorCount; i++)
    {
        if (TRICKTIP[i].mOccurance == 0 &&
            ((GCareer.Options.TrickTipUsed[TrickTips_GetBank(i)] >>
              (i - TrickTips_GetBank(i) * 32)) & 1) == 0)
        {
            return i;
        }
    }
    return -1;
}

/**
 * Put a trick tip on screen.  Nothing is shown within the reminder delay of
 * the last tip, with tips switched off, or when the level leaves the tip out.
 * A tip is shown as a tip the first time and as a reminder the second time;
 * after that it is not shown again.
 */
static inline void TrickTips_ShowTip(CTrickTipMonitor &monitor, Sint32 tip)
{
    if (monitor.mTimer == 0 ||
        monitor.mLastTipTime + TrickTipsReminderDelay <= monitor.mTimer)
    {
        monitor.mLastTipTime = monitor.mTimer;

        Sint32 bank = TrickTips_GetBank(tip);
        Sint32 bit = 1 << (tip - bank * 32);
        if (GCareer.Options.TrickTipsEnabled &&
            ((Levels[GLevel].TrickTipMask[bank] >> (tip - bank * 32)) & 1) == 0)
        {
            Sint32 tip_mask = GCareer.Options.TrickTipMask[bank] & bit;
            Sint32 tip_used = GCareer.Options.TrickTipUsed[bank] & bit;

            GCareer.Options.TrickTipUsed[bank] |= bit;
            if (tip_mask == 0)
            {
                if (tip_used)
                {
                    GCareer.Options.TrickTipMask[bank] |= bit;
                    monitor.mTipLine1 = TEXT_REMEMBER;
                }
                else
                {
                    monitor.mTipLine1 = TEXT_TIP;
                }

                monitor.mTipTimer = TrickTipsDisplayFrames;
                monitor.mTipLine2 = TRICKTIP[tip].mLine1;
                monitor.mTipLine3 = TRICKTIP[tip].mLine2;
                monitor.mTipLine4 = TRICKTIP[tip].mLine3;
            }
        }
    }
}

/**
 * Updates the trick-tip monitor from the current skater's gameplay counters,
 * chooses enabled tips that have not been suppressed for this level, and
 * fills in the display text drawn by TrickTips_Display.  Nothing happens in a
 * competition, during replay playback, or unless GGame is 1 and DemoTimer is
 * nonzero.
 */
void TrickTips_Update(void)
{
    CTrickTipMonitor &monitor = TrickTipMonitor;

    if (!Levels[GLevel].isCompetition &&
        GVInfo1.VideoMode != VIDEO_PLAYBACK &&
        GVInfo2.VideoMode != VIDEO_PLAYBACK &&
        DemoTimer &&
        GGame == 1)
    {
        monitor.pSkater = (CBruce *)MechList;

        if (monitor.mTimer == 0)
        {
            Sint32 tip;

            tip = TrickTips_FirstUnusedTip();

            if (tip >= 0 &&
                (monitor.mTimer == 0 ||
                 monitor.mLastTipTime + TrickTipsReminderDelay <=
                 monitor.mTimer))
            {
                Sint32 tip_mask;
                Sint32 tip_used;
                Sint32 tip_bank;
                monitor.mLastTipTime = monitor.mTimer;

                if (tip < 32)
                {
                    tip_bank = 0;
                }
                else if (tip < 64)
                {
                    tip_bank = 1;
                }

                if (GCareer.Options.TrickTipsEnabled &&
                    ((Levels[GLevel].TrickTipMask[tip_bank] >>
                      (tip - tip_bank * 32)) & 1) == 0)
                {
                    tip_mask = GCareer.Options.TrickTipMask[tip_bank];
                    tip_used = GCareer.Options.TrickTipUsed[tip_bank];
                    Sint32 bit = 1 << (tip - tip_bank * 32);
                    GCareer.Options.TrickTipUsed[tip_bank] = tip_used | bit;
                    tip_mask &= bit;
                    tip_used &= bit;
                    if (tip_mask == 0)
                    {
                        if (tip_used)
                        {
                            monitor.mTipLine1 = TEXT_REMEMBER;
                            GCareer.Options.TrickTipMask[tip_bank] |= bit;
                        }
                        else
                        {
                            monitor.mTipLine1 = TEXT_TIP;
                        }

                        monitor.mTipLine2 = TRICKTIP[tip].mLine1;
                        monitor.mTipLine3 = TRICKTIP[tip].mLine2;
                        monitor.mTipLine4 = TRICKTIP[tip].mLine3;
                        monitor.mTipTimer = TrickTipsDisplayFrames;
                    }
                }
            }
        }

        monitor.mTimer++;
        monitor.mJumpTimer++;

        if (monitor.mOldTricks <
            monitor.pSkater->mTricks)
        {
            monitor.mOldTricks =
                monitor.pSkater->mTricks;
        }

        if (monitor.mOldGrinds <
            monitor.pSkater->mNumGrinds)
        {
            monitor.mOldGrinds =
                monitor.pSkater->mNumGrinds;
            monitor.mGrindCounter++;
            GCareer.Options.TrickTipUsed[0] |= 0x100;
            GCareer.Options.TrickTipMask[0] |= 0x100;
        }

        if (monitor.mOldJumps <
            monitor.pSkater->mJumps)
        {
            monitor.mOldJumps =
                monitor.pSkater->mJumps;
            monitor.mJumpTimer = 0;
            monitor.mJumpCounter++;
        }

        if (monitor.mJumpTimer > TrickTipsReminderDelay)
        {
            monitor.mJumpTimer = 0;
        }

        if (Pad[0].Up.Pressed || Pad[1].Up.Pressed)
        {
            monitor.mHoldingForwardCounter++;
        }
        else
        {
            monitor.mHoldingForwardCounter = 0;
        }

        if (monitor.mHoldingForwardCounter > TrickTipsHoldingForwardFrames)
        {
            TrickTips_ShowTip(monitor, 1);

            monitor.mHoldingForwardCounter = 0;
        }

        if (monitor.mOldAirPolyBreaks <
            monitor.pSkater->mAirPolyBreaks)
        {
            monitor.mOldAirPolyBreaks =
                monitor.pSkater->mAirPolyBreaks;
            monitor.mAirPolyBreakCounter++;

            if (monitor.mAirPolyBreakCounter >= 3)
            {
                monitor.mAirPolyBreakCounter = 0;

                if (monitor.mBigAirCounter < 3)
                {
                    TrickTips_ShowTip(monitor, 6);
                }
            }
        }

        if (monitor.mOldAirPolys <
            monitor.pSkater->mAirPolys)
        {
            monitor.mOldAirPolys =
                monitor.pSkater->mAirPolys;
            monitor.mAirPolyCounter++;
        }

        if (monitor.mOldBigAirs <
            monitor.pSkater->mBigAirs)
        {
            monitor.mOldBigAirs =
                monitor.pSkater->mBigAirs;
            monitor.mBigAirCounter++;
        }

        if (monitor.mOldWeakJumps <
            monitor.pSkater->mWeakJumps)
        {
            monitor.mOldWeakJumps =
                monitor.pSkater->mWeakJumps;
            monitor.mWeakJumpCounter++;

            if (monitor.mWeakJumpCounter >= 5)
            {
                TrickTips_ShowTip(monitor, 5);

                monitor.mWeakJumpCounter = 0;
            }
        }

        if (monitor.mOldBails <
            monitor.pSkater->mBails)
        {
            monitor.mOldBails =
                monitor.pSkater->mBails;
            monitor.mBailCounter++;

            if (monitor.mBailCounter >= 3)
            {
                TrickTips_ShowTip(monitor, 3);

                monitor.mBailCounter = 0;
            }
        }

        if (monitor.mOldPerpendicularBails <
            monitor.pSkater->mPerpendicularBails)
        {
            monitor.mOldPerpendicularBails =
                monitor.pSkater->mPerpendicularBails;
            monitor.mPerpendicularBailCounter++;

            if (monitor.mPerpendicularBailCounter >= 3)
            {
                TrickTips_ShowTip(monitor, 2);

                monitor.mPerpendicularBailCounter = 0;
            }
        }

        if (monitor.mOldRailBails <
            monitor.pSkater->mRailBails)
        {
            monitor.mOldRailBails =
                monitor.pSkater->mRailBails;
            monitor.mRailBailCounter++;

            if (monitor.mRailBailCounter >= 3)
            {
                TrickTips_ShowTip(monitor, 9);

                monitor.mRailBailCounter = 0;
            }
        }
    }
}
