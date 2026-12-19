// Per-skater gameplay panel: score totals, trick queue, and HUD text state.
#ifndef CPANELDATA_INC_H
#define CPANELDATA_INC_H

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
    int TQ_SpinDisplay(int index);
    /** Accumulate the spin multiplier for the run containing one trick. */
    int TQ_SpinMultiplier(int index);
    /** Calculate the depreciated score for the active trick queue. */
    int TotalTrickScore();
    /** Calculate the current trick-chain score and combo multiplier. */
    int TotalScore();
    /** Draw and advance the active trick-message effect. */
    void DisplayTrick(CBruce *player, unsigned short x, unsigned short y);
    /** Start the active trick-message effect. */
    void TrickMessage();
    /** Queue a trick and update its spin, stance, and lock state. */
    void Trick(char *name, int points, int lock, int depreciate);
    /** Apply the current bail penalty and clear the trick queue. */
    void Bail();
    /** Apply the current landed combo to the panel totals. */
    void Land();
    /** Start the out-of-bounds message effect. */
    void OutOfBounds();

    CBruce *mpBruce;
    unsigned int mTotalScore;
    unsigned short mPlayerNum;
    unsigned short mNumTricksLanded;
    unsigned short mNumBails;
    unsigned short mNumTricksInCombo;
    unsigned int mBestComboScore;
    char mBestComboName[100];
    char mBestComboName2[100];
    char mBestComboName3[100];
    unsigned int mLandedTotal;
    unsigned int mLandedScore;
    unsigned int mLandedMultiplier;
    int mFallingEnabled;
    int mWantToFall;
    int mLastHoldingScore;
    int mLastMult;
    int mBailFlag;
    int mOutOfBounds;
    Font mTimerFont;
    Font mTrickFont;
    Font mScoreFont;
    FallingTextEffect mFallingTextEffect;
    TrickTextEffect mTrickTextEffect;
    TextEffect *mpTextEffect;
    FallingTextEffect mOutOfBoundsText;
    CTrick mTQ[20];
    int mTQStack;
    char mTrickName[100];
    char mTrickName2[100];
    char mTrickName3[100];
    int old_180spins;
    unsigned int prev_xblanks;
    Message *mTrickMessage;
    bool SKATE[5];
    int Goals;
    int mHoldingTankMultiplier;
    int mHoldingTankMultiplierTimer;
    int mHoldingTankScore;
    int mHoldingTankFlashTimer;
};

#endif // CPANELDATA_INC_H
