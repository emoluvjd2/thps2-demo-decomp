// TRICKTIPS.cpp -- Trick tips: the hint messages shown during career play,
// chosen from what the skater has been doing.
// Object: TRICKTIPS.CPP, text 0x80073274-0x80074008

#include "TRICKTIPS.h"
#include "MAIN.h"
#include "STATS.h"

#include "SVIDEOINFO.h"

#include "CBRUCE.h"
#include "CAREER.h"
#include "MESS.h"
#include "PAD.h"
#include "MECHLIST.h"

enum TrickTipsConstant {
    TrickTipsPlaybackVideoMode = 2,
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
 *
 * Address:   0x80073274
 * TrickTips_Display(void)
 */
void TrickTips_Display(void) {
    unsigned short xpos = TrickTipsPanelX;

    if (TrickTipMonitor.mTipLine1 != 0) {
        if ((unsigned short)(TrickTipsDisplayFrames -
                             TrickTipMonitor.mTipTimer) <
            TrickTipsSlideFrames) {
            xpos -= (TrickTipsSlideFrames -
                     (unsigned short)(TrickTipsDisplayFrames -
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
 *
 * Address:   0x8007347C
 * TrickTips_Init(void)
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
static inline int TrickTips_GetBank(int tip)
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
 * Updates the trick-tip monitor from the current skater's gameplay counters,
 * chooses enabled tips that have not been suppressed for this level, and
 * fills in the display text drawn by TrickTips_Display.  Nothing happens in a
 * competition, during replay playback, or unless GGame is 1 and DemoTimer is
 * nonzero.
 *
 * Address:   0x80073514
 * TrickTips_Update(void)
 */
void TrickTips_Update(void)
{
    CTrickTipMonitor &monitor = TrickTipMonitor;

    if (!Levels[GLevel].isCompetition &&
        GVInfo1.VideoMode != TrickTipsPlaybackVideoMode &&
        GVInfo2.VideoMode != TrickTipsPlaybackVideoMode &&
        DemoTimer &&
        GGame == 1)
    {
        monitor.pSkater = (CBruce *)MechList;

        if (monitor.mTimer == 0)
        {
            int i;
            int tip;

            for (i = 0; i < TrickTipsDescriptorCount; i++)
            {
                if (TRICKTIP[i].mOccurance == 0)
                {
                    if (((GCareer.Options.TrickTipUsed[TrickTips_GetBank(i)] >>
                          (i - TrickTips_GetBank(i) * 32)) & 1) == 0)
                    {
                        tip = i;
                        goto tip_search_complete;
                    }
                }
            }

            tip = -1;

        tip_search_complete:
            if (tip >= 0 &&
                (monitor.mTimer == 0 ||
                 monitor.mLastTipTime + TrickTipsReminderDelay <=
                 monitor.mTimer))
            {
                int tip_mask;
                int tip_used;
                int tip_bank;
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
                    int bit = 1 << (tip - tip_bank * 32);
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
            if ((monitor.mTimer == 0 ||
                 monitor.mLastTipTime + TrickTipsReminderDelay <=
                 monitor.mTimer) &&
                (monitor.mLastTipTime = monitor.mTimer,
                 GCareer.Options.TrickTipsEnabled) &&
                ((Levels[GLevel].TrickTipMask[0] >> 1) & 1) == 0)
            {
                int tip_mask = GCareer.Options.TrickTipMask[0] & (1 << 1);
                int tip_used = GCareer.Options.TrickTipUsed[0] & (1 << 1);

                GCareer.Options.TrickTipUsed[0] |= 1 << 1;
                if (tip_mask == 0)
                {
                    if (tip_used)
                    {
                        GCareer.Options.TrickTipMask[0] |= 1 << 1;
                        monitor.mTipLine1 = TEXT_REMEMBER;
                    }
                    else
                    {
                        monitor.mTipLine1 = TEXT_TIP;
                    }

                    monitor.mTipTimer = TrickTipsDisplayFrames;
                    monitor.mTipLine2 = TRICKTIP[1].mLine1;
                    monitor.mTipLine3 = TRICKTIP[1].mLine2;
                    monitor.mTipLine4 = TRICKTIP[1].mLine3;
                }
            }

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

                if (monitor.mBigAirCounter < 3 &&
                    (monitor.mTimer == 0 ||
                     monitor.mLastTipTime + TrickTipsReminderDelay <=
                     monitor.mTimer) &&
                    (monitor.mLastTipTime = monitor.mTimer,
                     GCareer.Options.TrickTipsEnabled) &&
                    ((Levels[GLevel].TrickTipMask[0] >> 6) & 1) == 0)
                {
                    int tip_mask =
                        GCareer.Options.TrickTipMask[0] & (1 << 6);
                    int tip_used =
                        GCareer.Options.TrickTipUsed[0] & (1 << 6);

                    GCareer.Options.TrickTipUsed[0] |= 1 << 6;
                    if (tip_mask == 0)
                    {
                        if (tip_used)
                        {
                            GCareer.Options.TrickTipMask[0] |= 1 << 6;
                            monitor.mTipLine1 = TEXT_REMEMBER;
                        }
                        else
                        {
                            monitor.mTipLine1 = TEXT_TIP;
                        }

                        monitor.mTipTimer = TrickTipsDisplayFrames;
                        monitor.mTipLine2 = TRICKTIP[6].mLine1;
                        monitor.mTipLine3 = TRICKTIP[6].mLine2;
                        monitor.mTipLine4 = TRICKTIP[6].mLine3;
                    }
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
                if ((monitor.mTimer == 0 ||
                     monitor.mLastTipTime + TrickTipsReminderDelay <=
                     monitor.mTimer) &&
                    (monitor.mLastTipTime = monitor.mTimer,
                     GCareer.Options.TrickTipsEnabled) &&
                    ((Levels[GLevel].TrickTipMask[0] >> 5) & 1) == 0)
                {
                    int tip_mask =
                        GCareer.Options.TrickTipMask[0] & (1 << 5);
                    int tip_used =
                        GCareer.Options.TrickTipUsed[0] & (1 << 5);

                    GCareer.Options.TrickTipUsed[0] |= 1 << 5;
                    if (tip_mask == 0)
                    {
                        if (tip_used)
                        {
                            GCareer.Options.TrickTipMask[0] |= 1 << 5;
                            monitor.mTipLine1 = TEXT_REMEMBER;
                        }
                        else
                        {
                            monitor.mTipLine1 = TEXT_TIP;
                        }

                        monitor.mTipTimer = TrickTipsDisplayFrames;
                        monitor.mTipLine2 = TRICKTIP[5].mLine1;
                        monitor.mTipLine3 = TRICKTIP[5].mLine2;
                        monitor.mTipLine4 = TRICKTIP[5].mLine3;
                    }
                }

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
                if ((monitor.mTimer == 0 ||
                     monitor.mLastTipTime + TrickTipsReminderDelay <=
                     monitor.mTimer) &&
                    (monitor.mLastTipTime = monitor.mTimer,
                     GCareer.Options.TrickTipsEnabled) &&
                    ((Levels[GLevel].TrickTipMask[0] >> 3) & 1) == 0)
                {
                    int tip_mask =
                        GCareer.Options.TrickTipMask[0] & (1 << 3);
                    int tip_used =
                        GCareer.Options.TrickTipUsed[0] & (1 << 3);

                    GCareer.Options.TrickTipUsed[0] |= 1 << 3;
                    if (tip_mask == 0)
                    {
                        if (tip_used)
                        {
                            GCareer.Options.TrickTipMask[0] |= 1 << 3;
                            monitor.mTipLine1 = TEXT_REMEMBER;
                        }
                        else
                        {
                            monitor.mTipLine1 = TEXT_TIP;
                        }

                        monitor.mTipTimer = TrickTipsDisplayFrames;
                        monitor.mTipLine2 = TRICKTIP[3].mLine1;
                        monitor.mTipLine3 = TRICKTIP[3].mLine2;
                        monitor.mTipLine4 = TRICKTIP[3].mLine3;
                    }
                }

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
                if ((monitor.mTimer == 0 ||
                     monitor.mLastTipTime + TrickTipsReminderDelay <=
                     monitor.mTimer) &&
                    (monitor.mLastTipTime = monitor.mTimer,
                     GCareer.Options.TrickTipsEnabled) &&
                    ((Levels[GLevel].TrickTipMask[0] >> 2) & 1) == 0)
                {
                    int tip_mask =
                        GCareer.Options.TrickTipMask[0] & (1 << 2);
                    int tip_used =
                        GCareer.Options.TrickTipUsed[0] & (1 << 2);

                    GCareer.Options.TrickTipUsed[0] |= 1 << 2;
                    if (tip_mask == 0)
                    {
                        if (tip_used)
                        {
                            GCareer.Options.TrickTipMask[0] |= 1 << 2;
                            monitor.mTipLine1 = TEXT_REMEMBER;
                        }
                        else
                        {
                            monitor.mTipLine1 = TEXT_TIP;
                        }

                        monitor.mTipTimer = TrickTipsDisplayFrames;
                        monitor.mTipLine2 = TRICKTIP[2].mLine1;
                        monitor.mTipLine3 = TRICKTIP[2].mLine2;
                        monitor.mTipLine4 = TRICKTIP[2].mLine3;
                    }
                }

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
                if ((monitor.mTimer == 0 ||
                     monitor.mLastTipTime + TrickTipsReminderDelay <=
                     monitor.mTimer) &&
                    (monitor.mLastTipTime = monitor.mTimer,
                     GCareer.Options.TrickTipsEnabled) &&
                    ((Levels[GLevel].TrickTipMask[0] >> 9) & 1) == 0)
                {
                    int tip_mask =
                        GCareer.Options.TrickTipMask[0] & (1 << 9);
                    int tip_used =
                        GCareer.Options.TrickTipUsed[0] & (1 << 9);

                    GCareer.Options.TrickTipUsed[0] |= 1 << 9;
                    if (tip_mask == 0)
                    {
                        if (tip_used)
                        {
                            GCareer.Options.TrickTipMask[0] |= 1 << 9;
                            monitor.mTipLine1 = TEXT_REMEMBER;
                        }
                        else
                        {
                            monitor.mTipLine1 = TEXT_TIP;
                        }

                        monitor.mTipTimer = TrickTipsDisplayFrames;
                        monitor.mTipLine2 = TRICKTIP[9].mLine1;
                        monitor.mTipLine3 = TRICKTIP[9].mLine2;
                        monitor.mTipLine4 = TRICKTIP[9].mLine3;
                    }
                }

                monitor.mRailBailCounter = 0;
            }
        }
    }
}
