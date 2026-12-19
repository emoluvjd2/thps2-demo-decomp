#include <STDDEF.H>
#include <LIBGTE.H>
#include "CSUPER.h"
#include "CPANELDATA.h"
#include "MECH.h"
#include "SBUTTONEVENT.h"
#include "STRICKQUEUE.h"
#include "BIT.h"
#include "BLOOD.h"
#include "DUST.h"
#include "BAIL.h"
#include "EPHYSICSSTATE.h"

#ifndef THPS2_CBRUCE_H
#define THPS2_CBRUCE_H

struct CCamera;
struct CCar;
struct SControl;
struct SGapTrick;
struct SLineInfo;
struct Item;

/**
 * The player-controlled skater: panel, input, trick, rail, physics and
 * history state on top of the animated CSuper body. The skater methods are
 * implemented in MECH.cpp and PHYSICS.cpp.
 */
struct CBruce : CSuper {
    CPanelData mPanelData;
    CCamera *mpCamera;
    BoardStats *mpBoardStats;
    CCar *mIgnoreCar;
    CBruce *mpOtherPlayer;
    short *mpTrick;
    short mTrickPoints;
    char *mpTrickName;
    int mDoingAScript;
    short *mpOffTrick;
    short *mpJumpTrick;
    int mDebugScript;
    short mBailNumber;
    short mRailBailNumber;
    short mTrickGravity;
    short *mpReturn;
    int mActionButton;
    int mActionButtonEventTime;
    enum { ButtonEventCount = 32, TrickQueueSize = 10 };
    SButtonEvent mEventQueue[ButtonEventCount];
    int mEventQueuePos;
    unsigned char mCurrentButtonState[32];
    STrickQueue mTrickQueue[TrickQueueSize];
    int mTricksQueued;
    int mTrickQueueTail;
    short *mpRailTrickQueued;
    int mRailTrickTime;
    int mRail_Parallel;
    int mRail_Backwards;
    int mRail_RightOfRail;
    int mRail_FrontSide;
    int mRail_SkaterFlipped;
    int mRail_LedgeType;
    int mRail_Direction;
    int mRail_BadLedge;
    int mRailSparks;
    int mHeavyFriction;
    Dust mDust;
    Blood mBlood;
    short mFrozen;
    int mDoingATrick;
    int mCanStartNextTrick;
    int mTrickAwarded;
    int mDoingWhatTrick;
    int mFlipAfter;
    int mRotateAfter;
    int mNoSpin;
    int mNoSpinScore;
    int mFlipNum;
    int mFlipAngle;
    int mFlipSpeed;
    int mRotateSpeed[3];
    int mRotateCount[3];
    int mRotateTotal[3];
    int mNoTweak;
    int mNoTrick;
    int mSkaterType;
    int mIndex;
    /** The run timer starts half a second above the displayed duration. */
    enum {
        PlayTicksPerSecond = 60,
        PlayTicksPerMinute = 60 * PlayTicksPerSecond,
        PlayTimeOffset = PlayTicksPerSecond / 2,
        ReplayDurationTicks = 60 * PlayTicksPerMinute + PlayTimeOffset
    };
    int mPlayTime;
    SControl *mPad;
    int mTags;
    int mSteals;
    Item *mLastSItem;
    unsigned int *mLastPSX;
    int mJustUp;
    int mAutoTurn;
    int mTooFast;
    int mLandedTime;
    int mTotalAirSnap;
    int mInAirStickToStart;
    int mWasAir;
    CVector mAirGravity;
    int mIsOnTaggedPoly;
    int mStickToInvisible;
    CVector mLastVel;
    int mMaxKickSpeed;
    int mSpeedBoost;
    int mCess;
    int mManual;
    int mManIsCrouched;
    int mManIsJumping;
    int mJumpPending;
    int mAirTime;
    int mJumpStrength;
    int mLastJumpStrength;
    int mApplyJumpForce;
    int mJumpsOffWallRide;
    int mBrakeMode;
    CVector mOldPos2;
    CVector mSafePos;
    CVector mLastGroundPos;
    int mLastTurnDirection;
    int mLastXFrames;
    int mRailSlack;
    int mJumpInhibit;
    int mRailInhibit;
    MATRIX mOldRotationMatrix;
    MATRIX mRotationMatrix;
    int mDoingSharpTurn;
    int mTurning;
    int mTapTurn;
    int mPitchAngle;
    int mNumGrinds;
    int mRailType;
    int mOnRail;
    int mStickToRail;
    int mLastRailStart;
    int mCurrentRailStart;
    int mCurrentRailSegment;
    int mDistToCurrentRail;
    CVector mRailPos;
    CVector mRailDir;
    int mDontStickTimer;
    int mSameRailTimer;
    int mDontStickRail;
    CVector mGrindStartPos;
    int mRailFlip;
    CVector mGrindPos;
    int mGrindReleasedLR;
    int mGrindLean;
    int mGrindLeanDir;
    int mGrindLeanAcc;
    int mGrindTime;
    int mGrindTweak;
    CVector mManualPos;
    int mManualReleasedLR;
    int mManualLean;
    int mManualLeanDir;
    int mManualLeanAcc;
    int mManualTime;
    int mManualCheese;
    int mGrindTrick;
    int mKickLockout;
    int mJumpSpeed;
    int mJumpFrame;
    int mWallrideTime;
    int mHandPlantTweaked;
    int mBailState;
    ELimitBailVel mLimitBailVel;
    int mInBail;
    int mHeadHit;
    int mMagicPoints;
    int mMagicTime;
    int mGapChecksum[10];
    int mGapType[10];
    int mGaps;
    SGapTrick *mpGrindGapTrick;
    int mBails;
    int mPerpendicularBails;
    int mTrickBails;
    int mRailBails;
    int mJumps;
    int mWeakJumps;
    int mAirs;
    int mTricks;
    int mRails;
    int mAirPolys;
    int mAirPolyBreaks;
    int mBigAirs;
    unsigned char mJumpTimer;
    int mFirstLeftRightPressed;
    int mTrickTookOff;
    int mTallyAngles;
    int mNum180Spins;
    int mComboCounter;
    int mPerfectLanding;
    int mSloppyLanding;
    int mLastShadowCheckHeight;
    int mGroundVol;
    int mGroundPitch;
    unsigned int mSFXWallride;
    unsigned int mSFXGrind;
    unsigned int mSFXGround;
    unsigned int mSFXAir;
    unsigned int mSFXPitch;
    unsigned int mSFXVol;
    int mTruckSqueak;
    int mFootSound;
    int mFootSFX;
    int mTerrain;
    int mTerrainSFX;
    EPhysicsState mPhysicsState;
    EPhysicsState mOldPhysicsState;
    MATRIX mTempRotationMatrix;
    CVector mTempPos;
    CVector mFront;
    CVector mRight;
    CVector mUp;
    CVector mLastFallLine;
    int mFallLineAdjustment;
    SVECTOR mLastPolyNormal;
    int mSameNormal;
    VECTOR mOldNormal;
    int mLeanAngle;
    int mAnimLeanAngle;
    CVector mLastPos;
    CVector mNextPos;
    CSVector mLastAngles;
    CSVector mNextAngles;
    unsigned char mGlowR;
    unsigned char mGlowG;
    unsigned char mGlowB;
    unsigned char mTargetGlowR;
    unsigned char mTargetGlowG;
    unsigned char mTargetGlowB;
    unsigned char mGlowSpeed;
    unsigned char mGlowDownSpeed;
    int mBrightness;
    bool mAllowDeathCam;
    int mIgnoreBruceInputTimer;
    int mIgnoreBruceInputFreezeTimer;
    unsigned char mAnalogue;
    /** Left/right analogue stick deflection copied from the pad; negated when the screen is flipped. */
    signed char mAX;
    /** Forwards/backwards analogue stick deflection copied from the pad. */
    signed char mAY;
    unsigned char mAnalogueAimInput;
    signed char mAnalogueAimForwardsBackwards;
    signed char mAnalogueAimLeftRight;
    unsigned char mDPadAimInput;
    short mAnalogueMotionAngle;
    short mAnalogueAimAngle;
    int mSessionTapes;
    unsigned short mInAirTimer;
    int mHistoryPos;
    SHistory mHistory[100];

    /** Construct a skater and attach it to the live mech list. */
    CBruce();
    /** Stop skater sounds, release shadows and leave the mech list. */
    virtual ~CBruce();
    /** Refresh the orientation basis vectors from the skater matrix. */
    void FRUVectorsFromRotMatrix();
    /** Count one more performance of a trick; return its new count. */
    int History_Add(char *name, int spinAndStance);
    /** Empty this skater's trick history. */
    void History_Reset();
    /** Return a trick's index in the skater's history, or -1. */
    int History_Find(char *name, int spinAndStance);
    /** Initialize the inherited item and load this skater's hook packet. */
    void InitItem(char *name);
    /** Fill one displayed-stat slot for this skater. */
    void GetStats(int skaterSlot);
    /** Apply dynamic lighting from one collision face. */
    void CalculateDynamicLighting(unsigned int *face, Item *item);
    /** Flip the skater's orientation to follow current velocity. */
    int FlipToVelocity();
    /** Emit one blood burst from a skater body hook. */
    void BloodSplat(int bodyPart, int maxBloodBits);
    /** Hide this skater's board and wheel subobjects. */
    void BoardOff();
    /** Show this skater's board and wheel subobjects. */
    void BoardOn();
    /** Advance all per-frame skater physics state. */
    void DoPhysics();
    /** Cast a downward ray and refresh this skater's shadow. */
    void DoShadowCheck();
    /** Respond to touching another body; does nothing. */
    void CollideWithObject(CBody *body);
    /** Cache the current analogue-stick input. */
    void ReadAnalogueInput();
    /** Read one model-hook position in world space. */
    void GetHookPosition(CVector &position, Uint8 hook);
    /** Update water contact and emit periodic surface ripples. */
    void HandleWater();
    /** Advance the glow color toward its current target. */
    void GlowUpdate();
    /** Set up lighting for this skater; does nothing. */
    virtual void DoLightingSetup();
    /** Mark this skater as dead. */
    virtual void Die();
    /** Delete the skater's extra resources; does nothing. */
    virtual void DeleteStuff();
    /** Accept a hit without reacting to it; always returns 1. */
    virtual int Hit(int Damage, const CVector &knock, int whathit);
    /** Run this skater's per-frame gameplay update. */
    virtual void AI();
    /** Initialize panel state for this player. */
    void Trick_PlayerInit(unsigned short playerNumber);
    /** Start a new airborne trick sequence. */
    void Trick_TakeOff();
    /** Clears accumulated trick state after a bail. */
    void Trick_Bail();
    /** Adds one named trick to the active scoring sequence. */
    void Trick_Trick(char *name, int points, int lock);
    /** Clears the buffered tap-turn state. */
    void ResetTrickBuffers();
    /** End an active manual and score its landing. */
    void EndManual();
    /** Count completed half-turns for the active trick. */
    int Get180s();
    /** Finalize the current trick sequence after landing. */
    void Trick_Land();
    /** Save and temporarily adjust this skater's render transform. */
    void TempTransform();
    /** Restore this skater's saved render transform. */
    void TempRestore();
    /** Drive one controller vibration actuator for this skater. */
    void Vibrate(int time, int motor, int value);
    /** Apply deferred orientation flips before starting a new animation. */
    void MaybeFlipAnimationTransition();
    /** Start one animation from its first frame. */
    void Debug_RunAnim(int x, int line);
    /** Start one animation from a selected frame. */
    void Debug_RunAnim1(int x, int y, int line);
    /** Play one animation over a selected frame range. */
    void Debug_RunAnim2(int x, int y, int z, int line);
    /** Play one animation over a frame range with a secondary target frame. */
    void Debug_RunAnim3(int x, int y, int z, int zz, int line);
    /** Reset trick and physics state and start a bail script. */
    void Bail(int bailNumber, ELimitBailVel limitVelocity);
    /** Darken the last trick object according to the active combo score. */
    void FrigDarkenObject();
    /** Empty rail-trick hook. */
    void TrickObRail();
    /** Begin a hand-plant on the pending rail contact. */
    void StartHandPlant();
    /** Begin grinding on the pending rail contact. */
    void StartGrind();
    /** Resolve pending rail adhesion, hand-plants, grinds, and bail state. */
    void HandleStickToRail();
    /** Bail when a landing cannot complete the current trick safely. */
    void HandleBailOnLanding(int line);
    /** Resolve a nearly sideways landing against the surface plane. */
    void HandleBailPerpendicular(SVECTOR normal);
    /** Record a transition in the button-event ring. */
    void ButtonRecord(unsigned char button, unsigned char pressed);
    /** Find the previous pressed event in a time window. */
    int GetPreviousPressedEvent(int event, int skip, int time, int top);
    /** Resolve the current digital and analog direction. */
    int GetDirection();
    /** Clear the latest matching transition from the button-event ring. */
    void ButtonRemoveLast(unsigned char button, unsigned char pressed);
    /** Record the current state of every gameplay button. */
    void UpdateButtons();
    /** Add a trick request to the pending trick queue. */
    void QueueTrick(short *trick, int button, int eventTime);
    /** Process the oldest pending trick request. */
    void UpdateQueue();
    /** Start the trick script addressed by one trick-table entry. */
    void TriggerTrick(short *pTrick);
    /** Start the grind trick selected by its table index. */
    void TriggerTrick(int Trick);
    /** Report whether the queued action button remains held. */
    int ActionButtonHeld();
    /** Resolve one relative or absolute script animation frame. */
    short GetScriptFrame(int frame);
    /** Advance the active animation script until it requests a wait. */
    void UpdateScript();
    /** Update button history, trick queues, and the active trick script. */
    void HandleTricksNew();
    /** Queue the tricks whose button sequences the recent input completes. */
    void MaybeTriggerTrick();
    /** Apply bail-state velocity constraints and heavy friction. */
    void HandleBailStates();
    /** Resolve collisions against the other active skater. */
    void HandlePlayerCollisions();
    /** Enter a new physics state, recording the requesting source line. */
    void StateTransition(EPhysicsState state, int line);
    /** Resolve collisions against the surfaces beside the skater. */
    void CheckSideCollisions();
    /** Clamp and damp the final per-frame velocity. */
    void LimitFinalSpeed();
    /** Probe the frame's movement segment for trigger zones. */
    void CheckForTriggers();
    /** Dispatch movement for the current physics state. */
    void HandlePhysicsStates();
    /** Apply braking input and braking-state transitions. */
    void HandleBraking();
    /** Update the skater while a hand-plant animation is active. */
    void DoHandPlantPhysics();
    /** Apply grounded movement, collision, and friction behavior. */
    void DoOnGroundPhysics();
    /** Advance the skater along the active grind rail. */
    void DoOnRailPhysics();
    /** Bail when leaning too far into a surface normal. */
    void HandleLeaningBail(SVECTOR normal);
    /** Resolve an airborne collision against an air polygon. */
    void HitAirPoly(SLineInfo &lineInfo);
    /** Start a manual when the recent input sequence permits it. */
    void MaybeManual(int time, int fromGround);
    /** Advance airborne movement and collision behavior. */
    void DoInAirPhysics();
    /** Apply the launch velocity and force for a foot plant. */
    void DoFootPlantPhysics();
    /** Advance movement along the current wall-ride face. */
    void DoWallRidePhysics();
    /** Apply kick input and the kick-animation impulse. */
    void HandleKick();
    /** Leave the current ground contact and enter airborne physics. */
    void SkateOffGround();
    /** Process jump charging, release, and airborne launch behavior. */
    void HandleJump();
    /** Select and interpolate the current lean-animation frame. */
    void CalcAnimLeanFrame();
    /** Update steering, spins, lean, and grind pitch for this frame. */
    void HandleSpin();
    /** End the current run when its play timer expires. */
    void HandleTimer();
    /** Update the active flip angle and remaining half-turn count. */
    void HandleFlips();
    /** Maintain the skater's looping movement sounds. */
    void HandleContinuousSounds();
    /** Play the one-shot truck squeak at the end of a lean animation. */
    void HandleTruckSqueakSound();
    /** Play the one-shot sound for leaving the current rail material. */
    void HandleGrindOffSound();
    /** Rebuild the rail-aligned right and up basis vectors. */
    void AlignHeadingOnRail();
    /** Emit the active rail's grind-spark burst. */
    void CreateRailSparks();
    /** Add held-trick score after sufficient grind movement. */
    void TweakRailScore();
    /** Leave the active rail and enter airborne physics. */
    void LeaveRail();
    /** Continue scoring a held trick. */
    void Trick_HoldTrick(int points);
    /** Rebuild the skater rotation matrix from its orientation basis. */
    void RotMatrixFromFRUVectors();
    /** Copy the current heading matrix into the skater angle vector. */
    void SetAnglesFromHeading();
    /** Correct the skater's sideways lean toward world-up. */
    void UprightSideways();
    /** Steer the skater toward the current terrain fall line. */
    void AlignToFallLine(int amount);
    /** Probe and resolve a collision along one side of the skater. */
    int CheckSide(int side, int sideCol, int bounceOff);
    /** Emit speed-dependent terrain sparks and vibration. */
    void DoTerrainEffects();
    /** Update manual balance and bail state. */
    void DoManualPhysics();
    /** Move the skater origin through collision-safe axis fallbacks. */
    void MoveOriginTo(int x, int y, int z);
    /** Rotate the heading and optionally the current velocity. */
    void RotateHeadingAndVelocity(int turnAngle, int rotateVelocity, int slipAngle);
    /** Reflect heading and velocity away from one collision plane. */
    void ReflectHeadingVelocityInPlane(SVECTOR normal, int angle);
    /** Smooth the riding normal and rebuild the orientation basis. */
    void OrientToNormal();
};

#endif // THPS2_CBRUCE_H
