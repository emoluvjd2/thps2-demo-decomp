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
struct CPanelData {
    /** Shared panel sprite used to mark a switch stance. */
    static Sprite2 *mpSwitchSprite;

    /** Construct the panel state owned by one skater. */
    CPanelData(CBruce *player);

    /** Rebuild the three-line message for the current trick chain. */
    void TrickMessageRefresh();
    /** Return the spin multiplier displayed at the start of one trick run. */
    s32 TQ_SpinDisplay(s32 index);
    /** Accumulate the spin multiplier for the run containing one trick. */
    s32 TQ_SpinMultiplier(s32 index);
    /** Calculate the depreciated score for the active trick queue. */
    s32 TotalTrickScore();
    /** Calculate the current trick-chain score and combo multiplier. */
    s32 TotalScore();
    /** Draw and advance the active trick-message effect. */
    void DisplayTrick(CBruce *player, u16 x, u16 y);
    /** Start the active trick-message effect. */
    void TrickMessage();
    /** Queue a trick and update its spin, stance, and lock state. */
    void Trick(char *name, s32 points, s32 lock, s32 depreciate);
    /** Apply the current bail penalty and clear the trick queue. */
    void Bail();
    /** Apply the current landed combo to the panel totals. */
    void Land();
    /** Start the out-of-bounds message effect. */
    void OutOfBounds();

    CBruce *mpBruce;
    u32 mTotalScore;
    u16 mPlayerNum;
    u16 mNumTricksLanded;
    u16 mNumBails;
    u16 mNumTricksInCombo;
    u32 mBestComboScore;
    char mBestComboName[100];
    char mBestComboName2[100];
    char mBestComboName3[100];
    u32 mLandedTotal;
    u32 mLandedScore;
    u32 mLandedMultiplier;
    s32 mFallingEnabled;
    s32 mWantToFall;
    s32 mLastHoldingScore;
    s32 mLastMult;
    s32 mBailFlag;
    s32 mOutOfBounds;
    Font mTimerFont;
    Font mTrickFont;
    Font mScoreFont;
    FallingTextEffect mFallingTextEffect;
    TrickTextEffect mTrickTextEffect;
    TextEffect *mpTextEffect;
    FallingTextEffect mOutOfBoundsText;
    CTrick mTQ[20];
    s32 mTQStack;
    char mTrickName[100];
    char mTrickName2[100];
    char mTrickName3[100];
    s32 old_180spins;
    u32 prev_xblanks;
    Message *mTrickMessage;
    bool SKATE[5];
    s32 Goals;
    s32 mHoldingTankMultiplier;
    s32 mHoldingTankMultiplierTimer;
    s32 mHoldingTankScore;
    s32 mHoldingTankFlashTimer;
};

#endif // CPANELDATA_INC_H
