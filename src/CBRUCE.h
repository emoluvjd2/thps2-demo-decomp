#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "CSUPER.h"
#include "PAD.h"
#include "TRIG.h"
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

/**
 * Stages of a bail in the first game, kept in CBruce::mBailState. The names
 * describe their use there. The demo's bails run from scripts instead.
 */
enum EBailState {
    BAIL_SLIDE = 1,
    BAIL_SLIDING = 2,
    BAIL_SLIDE_STOP = 3,
    BAIL_GET_UP = 4,
    BAIL_TUMBLE = 5,
    BAIL_SLOW = 6,
    BAIL_ROLL = 7,
    BAIL_WALL = 8,
    BAIL_HEAD = 9
};

struct CCamera;
struct CCar;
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
    s16 *mpTrick;
    s16 mTrickPoints;
    char *mpTrickName;
    s32 mDoingAScript;
    s16 *mpOffTrick;
    s16 *mpJumpTrick;
    s32 mDebugScript;
    s16 mBailNumber;
    s16 mRailBailNumber;
    s16 mTrickGravity;
    s16 *mpReturn;
    s32 mActionButton;
    s32 mActionButtonEventTime;
    enum { ButtonEventCount = 32, TrickQueueSize = 10 };
    SButtonEvent mEventQueue[ButtonEventCount];
    s32 mEventQueuePos;
    u8 mCurrentButtonState[32];
    STrickQueue mTrickQueue[TrickQueueSize];
    s32 mTricksQueued;
    s32 mTrickQueueTail;
    s16 *mpRailTrickQueued;
    s32 mRailTrickTime;
    s32 mRail_Parallel;
    s32 mRail_Backwards;
    s32 mRail_RightOfRail;
    s32 mRail_FrontSide;
    s32 mRail_SkaterFlipped;
    s32 mRail_LedgeType;
    s32 mRail_Direction;
    s32 mRail_BadLedge;
    s32 mRailSparks;
    s32 mHeavyFriction;
    Dust mDust;
    Blood mBlood;
    s16 mFrozen;
    s32 mDoingATrick;
    s32 mCanStartNextTrick;
    s32 mTrickAwarded;
    s32 mDoingWhatTrick;
    s32 mFlipAfter;
    s32 mRotateAfter;
    s32 mNoSpin;
    s32 mNoSpinScore;
    s32 mFlipNum;
    s32 mFlipAngle;
    s32 mFlipSpeed;
    s32 mRotateSpeed[3];
    s32 mRotateCount[3];
    s32 mRotateTotal[3];
    s32 mNoTweak;
    s32 mNoTrick;
    s32 mSkaterType;
    s32 mIndex;
    /** The run timer starts half a second above the displayed duration. */
    enum {
        PlayTicksPerSecond = 60,
        PlayTicksPerMinute = 60 * PlayTicksPerSecond,
        PlayTimeOffset = PlayTicksPerSecond / 2,
        ReplayDurationTicks = 60 * PlayTicksPerMinute + PlayTimeOffset
    };
    s32 mPlayTime;
    SControl *mPad;
    s32 mTags;
    s32 mSteals;
    Item *mLastSItem;
    u32 *mLastPSX;
    s32 mJustUp;
    s32 mAutoTurn;
    s32 mTooFast;
    s32 mLandedTime;
    s32 mTotalAirSnap;
    s32 mInAirStickToStart;
    s32 mWasAir;
    CVector mAirGravity;
    s32 mIsOnTaggedPoly;
    s32 mStickToInvisible;
    CVector mLastVel;
    s32 mMaxKickSpeed;
    s32 mSpeedBoost;
    s32 mCess;
    s32 mManual;
    s32 mManIsCrouched;
    s32 mManIsJumping;
    s32 mJumpPending;
    s32 mAirTime;
    s32 mJumpStrength;
    s32 mLastJumpStrength;
    s32 mApplyJumpForce;
    s32 mJumpsOffWallRide;
    s32 mBrakeMode;
    CVector mOldPos2;
    CVector mSafePos;
    CVector mLastGroundPos;
    s32 mLastTurnDirection;
    s32 mLastXFrames;
    s32 mRailSlack;
    s32 mJumpInhibit;
    s32 mRailInhibit;
    MATRIX mOldRotationMatrix;
    MATRIX mRotationMatrix;
    s32 mDoingSharpTurn;
    s32 mTurning;
    s32 mTapTurn;
    s32 mPitchAngle;
    s32 mNumGrinds;
    s32 mRailType;
    s32 mOnRail;
    s32 mStickToRail;
    s32 mLastRailStart;
    s32 mCurrentRailStart;
    s32 mCurrentRailSegment;
    s32 mDistToCurrentRail;
    CVector mRailPos;
    CVector mRailDir;
    s32 mDontStickTimer;
    s32 mSameRailTimer;
    s32 mDontStickRail;
    CVector mGrindStartPos;
    s32 mRailFlip;
    CVector mGrindPos;
    s32 mGrindReleasedLR;
    s32 mGrindLean;
    s32 mGrindLeanDir;
    s32 mGrindLeanAcc;
    s32 mGrindTime;
    s32 mGrindTweak;
    CVector mManualPos;
    s32 mManualReleasedLR;
    s32 mManualLean;
    s32 mManualLeanDir;
    s32 mManualLeanAcc;
    s32 mManualTime;
    s32 mManualCheese;
    s32 mGrindTrick;
    s32 mKickLockout;
    s32 mJumpSpeed;
    s32 mJumpFrame;
    s32 mWallrideTime;
    s32 mHandPlantTweaked;
    s32 mBailState;
    ELimitBailVel mLimitBailVel;
    s32 mInBail;
    s32 mHeadHit;
    s32 mMagicPoints;
    s32 mMagicTime;
    s32 mGapChecksum[10];
    s32 mGapType[10];
    s32 mGaps;
    SGapTrick *mpGrindGapTrick;
    s32 mBails;
    s32 mPerpendicularBails;
    s32 mTrickBails;
    s32 mRailBails;
    s32 mJumps;
    s32 mWeakJumps;
    s32 mAirs;
    s32 mTricks;
    s32 mRails;
    s32 mAirPolys;
    s32 mAirPolyBreaks;
    s32 mBigAirs;
    u8 mJumpTimer;
    s32 mFirstLeftRightPressed;
    s32 mTrickTookOff;
    s32 mTallyAngles;
    s32 mNum180Spins;
    s32 mComboCounter;
    s32 mPerfectLanding;
    s32 mSloppyLanding;
    s32 mLastShadowCheckHeight;
    s32 mGroundVol;
    s32 mGroundPitch;
    u32 mSFXWallride;
    u32 mSFXGrind;
    u32 mSFXGround;
    u32 mSFXAir;
    u32 mSFXPitch;
    u32 mSFXVol;
    s32 mTruckSqueak;
    s32 mFootSound;
    s32 mFootSFX;
    s32 mTerrain;
    s32 mTerrainSFX;
    EPhysicsState mPhysicsState;
    EPhysicsState mOldPhysicsState;
    MATRIX mTempRotationMatrix;
    CVector mTempPos;
    CVector mFront;
    CVector mRight;
    CVector mUp;
    CVector mLastFallLine;
    s32 mFallLineAdjustment;
    SVECTOR mLastPolyNormal;
    s32 mSameNormal;
    VECTOR mOldNormal;
    s32 mLeanAngle;
    s32 mAnimLeanAngle;
    CVector mLastPos;
    CVector mNextPos;
    CSVector mLastAngles;
    CSVector mNextAngles;
    u8 mGlowR;
    u8 mGlowG;
    u8 mGlowB;
    u8 mTargetGlowR;
    u8 mTargetGlowG;
    u8 mTargetGlowB;
    u8 mGlowSpeed;
    u8 mGlowDownSpeed;
    s32 mBrightness;
    bool mAllowDeathCam;
    s32 mIgnoreBruceInputTimer;
    s32 mIgnoreBruceInputFreezeTimer;
    u8 mAnalogue;
    /** Left/right analogue stick deflection copied from the pad; negated when the screen is flipped. */
    s8 mAX;
    /** Forwards/backwards analogue stick deflection copied from the pad. */
    s8 mAY;
    u8 mAnalogueAimInput;
    s8 mAnalogueAimForwardsBackwards;
    s8 mAnalogueAimLeftRight;
    u8 mDPadAimInput;
    s16 mAnalogueMotionAngle;
    s16 mAnalogueAimAngle;
    s32 mSessionTapes;
    u16 mInAirTimer;
    s32 mHistoryPos;
    SHistory mHistory[100];

    /** Construct a skater and attach it to the live mech list. */
    CBruce();
    /** Stop skater sounds, release shadows and leave the mech list. */
    virtual ~CBruce();
    /** Refresh the orientation basis vectors from the skater matrix. */
    void FRUVectorsFromRotMatrix();
    /** Count one more performance of a trick; return its new count. */
    s32 History_Add(char *name, s32 spinAndStance);
    /** Empty this skater's trick history. */
    void History_Reset();
    /** Return a trick's index in the skater's history, or -1. */
    s32 History_Find(char *name, s32 spinAndStance);
    /** Initialize the inherited item and load this skater's hook packet. */
    void InitItem(char *name);
    /** Fill one displayed-stat slot for this skater. */
    void GetStats(s32 skaterSlot);
    /** Apply dynamic lighting from one collision face. */
    void CalculateDynamicLighting(u32 *face, Item *item);
    /** Flip the skater's orientation to follow current velocity. */
    s32 FlipToVelocity();
    /** Emit one blood burst from a skater body hook. */
    void BloodSplat(s32 bodyPart, s32 maxBloodBits);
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
    void GetHookPosition(CVector &position, u8 hook);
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
    virtual s32 Hit(s32 Damage, const CVector &knock, s32 whathit);
    /** Run this skater's per-frame gameplay update. */
    virtual void AI();
    /** Initialize panel state for this player. */
    void Trick_PlayerInit(u16 playerNumber);
    /** Start a new airborne trick sequence. */
    void Trick_TakeOff();
    /** Clears accumulated trick state after a bail. */
    void Trick_Bail();
    /** Adds one named trick to the active scoring sequence. */
    void Trick_Trick(char *name, s32 points, s32 lock);
    /** Clears the buffered tap-turn state. */
    void ResetTrickBuffers();
    /** End an active manual and score its landing. */
    void EndManual();
    /** Count completed half-turns for the active trick. */
    s32 Get180s();
    /** Finalize the current trick sequence after landing. */
    void Trick_Land();
    /** Save and temporarily adjust this skater's render transform. */
    void TempTransform();
    /** Restore this skater's saved render transform. */
    void TempRestore();
    /** Drive one controller vibration actuator for this skater. */
    void Vibrate(s32 time, s32 motor, s32 value);
    /** Apply deferred orientation flips before starting a new animation. */
    void MaybeFlipAnimationTransition();
    /** Start one animation from its first frame. */
    void Debug_RunAnim(s32 x, s32 line);
    /** Start one animation from a selected frame. */
    void Debug_RunAnim1(s32 x, s32 y, s32 line);
    /** Play one animation over a selected frame range. */
    void Debug_RunAnim2(s32 x, s32 y, s32 z, s32 line);
    /** Play one animation over a frame range with a secondary target frame. */
    void Debug_RunAnim3(s32 x, s32 y, s32 z, s32 zz, s32 line);
    /** Reset trick and physics state and start a bail script. */
    void Bail(s32 bailNumber, ELimitBailVel limitVelocity);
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
    void HandleBailOnLanding(s32 line);
    /** Resolve a nearly sideways landing against the surface plane. */
    void HandleBailPerpendicular(SVECTOR normal);
    /** Record a transition in the button-event ring. */
    void ButtonRecord(u8 button, u8 pressed);
    /** Find the previous pressed event in a time window. */
    s32 GetPreviousPressedEvent(s32 event, s32 skip, s32 time, s32 top);
    /** Resolve the current digital and analog direction. */
    s32 GetDirection();
    /** Clear the latest matching transition from the button-event ring. */
    void ButtonRemoveLast(u8 button, u8 pressed);
    /** Record the current state of every gameplay button. */
    void UpdateButtons();
    /** Add a trick request to the pending trick queue. */
    void QueueTrick(s16 *trick, s32 button, s32 eventTime);
    /** Process the oldest pending trick request. */
    void UpdateQueue();
    /** Start the trick script addressed by one trick-table entry. */
    void TriggerTrick(s16 *pTrick);
    /** Start the grind trick selected by its table index. */
    void TriggerTrick(s32 Trick);
    /** Report whether the queued action button remains held. */
    s32 ActionButtonHeld();
    /** Resolve one relative or absolute script animation frame. */
    s16 GetScriptFrame(s32 frame);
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
    void StateTransition(EPhysicsState state, s32 line);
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
    void MaybeManual(s32 time, s32 fromGround);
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
    void Trick_HoldTrick(s32 points);
    /** Rebuild the skater rotation matrix from its orientation basis. */
    void RotMatrixFromFRUVectors();
    /** Copy the current heading matrix into the skater angle vector. */
    void SetAnglesFromHeading();
    /** Correct the skater's sideways lean toward world-up. */
    void UprightSideways();
    /** Steer the skater toward the current terrain fall line. */
    void AlignToFallLine(s32 amount);
    /** Probe and resolve a collision along one side of the skater. */
    s32 CheckSide(s32 side, s32 sideCol, s32 bounceOff);
    /** Emit speed-dependent terrain sparks and vibration. */
    void DoTerrainEffects();
    /** Update manual balance and bail state. */
    void DoManualPhysics();
    /** Move the skater origin through collision-safe axis fallbacks. */
    void MoveOriginTo(s32 x, s32 y, s32 z);
    /** Rotate the heading and optionally the current velocity. */
    void RotateHeadingAndVelocity(s32 turnAngle, s32 rotateVelocity, s32 slipAngle);
    /** Reflect heading and velocity away from one collision plane. */
    void ReflectHeadingVelocityInPlane(SVECTOR normal, s32 angle);
    /** Smooth the riding normal and rebuild the orientation basis. */
    void OrientToNormal();
};

#endif // THPS2_CBRUCE_H
