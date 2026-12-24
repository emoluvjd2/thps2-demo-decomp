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
    Sint32 TQ_SpinDisplay(Sint32 index);
    /** Accumulate the spin multiplier for the run containing one trick. */
    Sint32 TQ_SpinMultiplier(Sint32 index);
    /** Calculate the depreciated score for the active trick queue. */
    Sint32 TotalTrickScore();
    /** Calculate the current trick-chain score and combo multiplier. */
    Sint32 TotalScore();
    /** Draw and advance the active trick-message effect. */
    void DisplayTrick(CBruce *player, Uint16 x, Uint16 y);
    /** Start the active trick-message effect. */
    void TrickMessage();
    /** Queue a trick and update its spin, stance, and lock state. */
    void Trick(char *name, Sint32 points, Sint32 lock, Sint32 depreciate);
    /** Apply the current bail penalty and clear the trick queue. */
    void Bail();
    /** Apply the current landed combo to the panel totals. */
    void Land();
    /** Start the out-of-bounds message effect. */
    void OutOfBounds();

    CBruce *mpBruce;
    Uint32 mTotalScore;
    Uint16 mPlayerNum;
    Uint16 mNumTricksLanded;
    Uint16 mNumBails;
    Uint16 mNumTricksInCombo;
    Uint32 mBestComboScore;
    char mBestComboName[100];
    char mBestComboName2[100];
    char mBestComboName3[100];
    Uint32 mLandedTotal;
    Uint32 mLandedScore;
    Uint32 mLandedMultiplier;
    Sint32 mFallingEnabled;
    Sint32 mWantToFall;
    Sint32 mLastHoldingScore;
    Sint32 mLastMult;
    Sint32 mBailFlag;
    Sint32 mOutOfBounds;
    Font mTimerFont;
    Font mTrickFont;
    Font mScoreFont;
    FallingTextEffect mFallingTextEffect;
    TrickTextEffect mTrickTextEffect;
    TextEffect *mpTextEffect;
    FallingTextEffect mOutOfBoundsText;
    CTrick mTQ[20];
    Sint32 mTQStack;
    char mTrickName[100];
    char mTrickName2[100];
    char mTrickName3[100];
    Sint32 old_180spins;
    Uint32 prev_xblanks;
    Message *mTrickMessage;
    bool SKATE[5];
    Sint32 Goals;
    Sint32 mHoldingTankMultiplier;
    Sint32 mHoldingTankMultiplierTimer;
    Sint32 mHoldingTankScore;
    Sint32 mHoldingTankFlashTimer;
};

#endif // CPANELDATA_INC_H
