// Per-skater gameplay panel: score totals, trick queue, and HUD text state.
#ifndef CPANELDATA_INC_H
#define CPANELDATA_INC_H

#include "TYPES.h"
#include "MESS.h"
#include "CTRICK.h"
#include "FONTTOOLS.h"
#include "TEXTEFFECTS.h"

struct CBruce;
struct Sprite2;

/** Score, trick queue, fonts, and text effects presented for one skater. */
struct CPanelData
{
    /** Shared panel sprite used to mark a switch stance. */
    static Sprite2 *mpSwitchSprite;

    /** Construct the panel state owned by one skater. */
    CPanelData(CBruce *pBruce);

    /** Rebuild the message of up to five lines for the current trick chain. */
    void TrickMessageRefresh();
    /** Return the half turns to show for a trick: those of its run if it begins one, else 0. */
    Sint32 TQ_SpinDisplay(Sint32 i);
    /** Add up the half turns of the run of tricks that one trick belongs to. */
    Sint32 TQ_SpinMultiplier(Sint32 i);
    /** Add up the points of the combo, less for repeated tricks. */
    Sint32 TotalTrickScore();
    /** Multiply the points of the combo by its number of tricks; those after the 14th count half. */
    Sint32 TotalScore();
    /** Draw and advance the active trick-message effect. */
    void DisplayTrick(CBruce *pBruce, Uint16 xpos, Uint16 ypos);
    /** Start the active trick-message effect. */
    void TrickMessage();
    /** Add a trick to the combo and show the new message. */
    void Trick(char *pName, Sint32 Points, Sint32 Lock, Sint32 Dep, Sint32 GapNum);
    /** Count a bail and drop the tricks of the combo. */
    void Bail();
    /** Add the landed combo to the points that wait to be counted. */
    void Land();
    /** Show which player took an item from the other one. */
    void Steal();
    /** Start the out-of-bounds message effect. */
    void OutOfBounds();
    /** Choose the place of the panel: 0 for the first skater, 1 for the second. */
    void SetPlayerNum(Uint16 PlayerNum) { mPlayerNum = PlayerNum; }

    /** The skater whose panel this is. */
    CBruce *mpBruce;
    /** The lines of a trick message, the characters in one, the longest combo and the letters of the word SKATE. */
    enum { TrickLines = 5, LastTrickLineShown = 3, MAX_TRICK_NAME = 100, TrickQueueSize = 20, LetterCount = 5 };
    Uint32 mTotalScore;
    Uint16 mPlayerNum;
    Uint16 mNumTricksLanded;
    Uint16 mNumBails;
    Uint16 mNumTricksInCombo;
    /** The combo that scored most, and its message. */
    Uint32 mBestComboScore;
    char mBestComboName[TrickLines][MAX_TRICK_NAME];
    /** Points of the landed combos that still wait to be counted, and those of the last one. */
    Uint32 mLandedTotal;
    Uint32 mLandedScore;
    /** Set to 0 and never read. */
    Uint32 mLandedMultiplier;
    /** Whether a bail drops the trick message. */
    Sint32 mFallingEnabled;
    /** Never used. */
    Sint32 mWantToFall;
    Sint32 mLastHoldingScore;
    Sint32 mLastMult;
    /** Whether the trick message shows a bail. */
    Sint32 mBailFlag;
    /** Which of the four out-of-bounds texts is shown, 1 to 4, or 0 for none. */
    Sint32 mOutOfBounds;
    Font mTimerFont;
    Font mTrickFont;
    Font mScoreFont;
    FallingTextEffect mFallingTextEffect;
    TrickTextEffect mTrickTextEffect;
    TextEffect *mpTextEffect;
    FallingTextEffect mOutOfBoundsText;
    /** The tricks of the combo, and how many there are. */
    CTrick mTQ[TrickQueueSize];
    Sint32 mTQStack;
    /** The lines of the trick message. Only the first four are drawn. */
    char mTrickName[TrickLines][MAX_TRICK_NAME];
    Sint32 old_180spins;
    Uint32 prev_xblanks;
    /** Never used. */
    Message *mTrickMessage;
    /** Letters of the word SKATE the skater has collected. */
    bool SKATE[LetterCount];
    Sint32 Goals;
    /** Never used, except for the last one. */
    Sint32 mHoldingTankMultiplier;
    Sint32 mHoldingTankMultiplierTimer;
    Sint32 mHoldingTankScore;
    Sint32 mHoldingTankFlashTimer;
};

#endif // CPANELDATA_INC_H
