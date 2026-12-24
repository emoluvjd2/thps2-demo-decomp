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
    Sint16 *mpTrick;
    Sint16 mTrickPoints;
    char *mpTrickName;
    Sint32 mDoingAScript;
    Sint16 *mpOffTrick;
    Sint16 *mpJumpTrick;
    Sint32 mDebugScript;
    Sint16 mBailNumber;
    Sint16 mRailBailNumber;
    Sint16 mTrickGravity;
    Sint16 *mpReturn;
    Sint32 mActionButton;
    Sint32 mActionButtonEventTime;
    enum { ButtonEventCount = 32, TrickQueueSize = 10 };
    SButtonEvent mEventQueue[ButtonEventCount];
    Sint32 mEventQueuePos;
    Uint8 mCurrentButtonState[32];
    STrickQueue mTrickQueue[TrickQueueSize];
    Sint32 mTricksQueued;
    Sint32 mTrickQueueTail;
    Sint16 *mpRailTrickQueued;
    Sint32 mRailTrickTime;
    Sint32 mRail_Parallel;
    Sint32 mRail_Backwards;
    Sint32 mRail_RightOfRail;
    Sint32 mRail_FrontSide;
    Sint32 mRail_SkaterFlipped;
    Sint32 mRail_LedgeType;
    Sint32 mRail_Direction;
    Sint32 mRail_BadLedge;
    Sint32 mRailSparks;
    Sint32 mHeavyFriction;
    Dust mDust;
    Blood mBlood;
    Sint16 mFrozen;
    Sint32 mDoingATrick;
    Sint32 mCanStartNextTrick;
    Sint32 mTrickAwarded;
    Sint32 mDoingWhatTrick;
    Sint32 mFlipAfter;
    Sint32 mRotateAfter;
    Sint32 mNoSpin;
    Sint32 mNoSpinScore;
    Sint32 mFlipNum;
    Sint32 mFlipAngle;
    Sint32 mFlipSpeed;
    Sint32 mRotateSpeed[3];
    Sint32 mRotateCount[3];
    Sint32 mRotateTotal[3];
    Sint32 mNoTweak;
    Sint32 mNoTrick;
    Sint32 mSkaterType;
    Sint32 mIndex;
    /** The run timer starts half a second above the displayed duration. */
    enum {
        PlayTicksPerSecond = 60,
        PlayTicksPerMinute = 60 * PlayTicksPerSecond,
        PlayTimeOffset = PlayTicksPerSecond / 2,
        ReplayDurationTicks = 60 * PlayTicksPerMinute + PlayTimeOffset
    };
    Sint32 mPlayTime;
    SControl *mPad;
    Sint32 mTags;
    Sint32 mSteals;
    Item *mLastSItem;
    Uint32 *mLastPSX;
    Sint32 mJustUp;
    Sint32 mAutoTurn;
    Sint32 mTooFast;
    Sint32 mLandedTime;
    Sint32 mTotalAirSnap;
    Sint32 mInAirStickToStart;
    Sint32 mWasAir;
    CVector mAirGravity;
    Sint32 mIsOnTaggedPoly;
    Sint32 mStickToInvisible;
    CVector mLastVel;
    Sint32 mMaxKickSpeed;
    Sint32 mSpeedBoost;
    Sint32 mCess;
    Sint32 mManual;
    Sint32 mManIsCrouched;
    Sint32 mManIsJumping;
    Sint32 mJumpPending;
    Sint32 mAirTime;
    Sint32 mJumpStrength;
    Sint32 mLastJumpStrength;
    Sint32 mApplyJumpForce;
    Sint32 mJumpsOffWallRide;
    Sint32 mBrakeMode;
    CVector mOldPos2;
    CVector mSafePos;
    CVector mLastGroundPos;
    Sint32 mLastTurnDirection;
    Sint32 mLastXFrames;
    Sint32 mRailSlack;
    Sint32 mJumpInhibit;
    Sint32 mRailInhibit;
    MATRIX mOldRotationMatrix;
    MATRIX mRotationMatrix;
    Sint32 mDoingSharpTurn;
    Sint32 mTurning;
    Sint32 mTapTurn;
    Sint32 mPitchAngle;
    Sint32 mNumGrinds;
    Sint32 mRailType;
    Sint32 mOnRail;
    Sint32 mStickToRail;
    Sint32 mLastRailStart;
    Sint32 mCurrentRailStart;
    Sint32 mCurrentRailSegment;
    Sint32 mDistToCurrentRail;
    CVector mRailPos;
    CVector mRailDir;
    Sint32 mDontStickTimer;
    Sint32 mSameRailTimer;
    Sint32 mDontStickRail;
    CVector mGrindStartPos;
    Sint32 mRailFlip;
    CVector mGrindPos;
    Sint32 mGrindReleasedLR;
    Sint32 mGrindLean;
    Sint32 mGrindLeanDir;
    Sint32 mGrindLeanAcc;
    Sint32 mGrindTime;
    Sint32 mGrindTweak;
    CVector mManualPos;
    Sint32 mManualReleasedLR;
    Sint32 mManualLean;
    Sint32 mManualLeanDir;
    Sint32 mManualLeanAcc;
    Sint32 mManualTime;
    Sint32 mManualCheese;
    Sint32 mGrindTrick;
    Sint32 mKickLockout;
    Sint32 mJumpSpeed;
    Sint32 mJumpFrame;
    Sint32 mWallrideTime;
    Sint32 mHandPlantTweaked;
    Sint32 mBailState;
    ELimitBailVel mLimitBailVel;
    Sint32 mInBail;
    Sint32 mHeadHit;
    Sint32 mMagicPoints;
    Sint32 mMagicTime;
    Sint32 mGapChecksum[10];
    Sint32 mGapType[10];
    Sint32 mGaps;
    SGapTrick *mpGrindGapTrick;
    Sint32 mBails;
    Sint32 mPerpendicularBails;
    Sint32 mTrickBails;
    Sint32 mRailBails;
    Sint32 mJumps;
    Sint32 mWeakJumps;
    Sint32 mAirs;
    Sint32 mTricks;
    Sint32 mRails;
    Sint32 mAirPolys;
    Sint32 mAirPolyBreaks;
    Sint32 mBigAirs;
    Uint8 mJumpTimer;
    Sint32 mFirstLeftRightPressed;
    Sint32 mTrickTookOff;
    Sint32 mTallyAngles;
    Sint32 mNum180Spins;
    Sint32 mComboCounter;
    Sint32 mPerfectLanding;
    Sint32 mSloppyLanding;
    Sint32 mLastShadowCheckHeight;
    Sint32 mGroundVol;
    Sint32 mGroundPitch;
    Uint32 mSFXWallride;
    Uint32 mSFXGrind;
    Uint32 mSFXGround;
    Uint32 mSFXAir;
    Uint32 mSFXPitch;
    Uint32 mSFXVol;
    Sint32 mTruckSqueak;
    Sint32 mFootSound;
    Sint32 mFootSFX;
    Sint32 mTerrain;
    Sint32 mTerrainSFX;
    EPhysicsState mPhysicsState;
    EPhysicsState mOldPhysicsState;
    MATRIX mTempRotationMatrix;
    CVector mTempPos;
    CVector mFront;
    CVector mRight;
    CVector mUp;
    CVector mLastFallLine;
    Sint32 mFallLineAdjustment;
    SVECTOR mLastPolyNormal;
    Sint32 mSameNormal;
    VECTOR mOldNormal;
    Sint32 mLeanAngle;
    Sint32 mAnimLeanAngle;
    CVector mLastPos;
    CVector mNextPos;
    CSVector mLastAngles;
    CSVector mNextAngles;
    Uint8 mGlowR;
    Uint8 mGlowG;
    Uint8 mGlowB;
    Uint8 mTargetGlowR;
    Uint8 mTargetGlowG;
    Uint8 mTargetGlowB;
    Uint8 mGlowSpeed;
    Uint8 mGlowDownSpeed;
    Sint32 mBrightness;
    bool mAllowDeathCam;
    Sint32 mIgnoreBruceInputTimer;
    Sint32 mIgnoreBruceInputFreezeTimer;
    Uint8 mAnalogue;
    /** Left/right analogue stick deflection copied from the pad; negated when the screen is flipped. */
    Sint8 mAX;
    /** Forwards/backwards analogue stick deflection copied from the pad. */
    Sint8 mAY;
    Uint8 mAnalogueAimInput;
    Sint8 mAnalogueAimForwardsBackwards;
    Sint8 mAnalogueAimLeftRight;
    Uint8 mDPadAimInput;
    Sint16 mAnalogueMotionAngle;
    Sint16 mAnalogueAimAngle;
    Sint32 mSessionTapes;
    Uint16 mInAirTimer;
    Sint32 mHistoryPos;
    SHistory mHistory[100];

    /** Construct a skater and attach it to the live mech list. */
    CBruce();
    /** Stop skater sounds, release shadows and leave the mech list. */
    virtual ~CBruce();
    /** Refresh the orientation basis vectors from the skater matrix. */
    void FRUVectorsFromRotMatrix();
    /** Count one more performance of a trick; return its new count. */
    Sint32 History_Add(char *name, Sint32 spinAndStance);
    /** Empty this skater's trick history. */
    void History_Reset();
    /** Return a trick's index in the skater's history, or -1. */
    Sint32 History_Find(char *name, Sint32 spinAndStance);
    /** Initialize the inherited item and load this skater's hook packet. */
    void InitItem(char *name);
    /** Fill one displayed-stat slot for this skater. */
    void GetStats(Sint32 skaterSlot);
    /** Apply dynamic lighting from one collision face. */
    void CalculateDynamicLighting(Uint32 *face, Item *item);
    /** Flip the skater's orientation to follow current velocity. */
    Sint32 FlipToVelocity();
    /** Emit one blood burst from a skater body hook. */
    void BloodSplat(Sint32 bodyPart, Sint32 maxBloodBits);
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
    virtual Sint32 Hit(Sint32 Damage, const CVector &knock, Sint32 whathit);
    /** Run this skater's per-frame gameplay update. */
    virtual void AI();
    /** Initialize panel state for this player. */
    void Trick_PlayerInit(Uint16 playerNumber);
    /** Start a new airborne trick sequence. */
    void Trick_TakeOff();
    /** Clears accumulated trick state after a bail. */
    void Trick_Bail();
    /** Adds one named trick to the active scoring sequence. */
    void Trick_Trick(char *name, Sint32 points, Sint32 lock);
    /** Clears the buffered tap-turn state. */
    void ResetTrickBuffers();
    /** End an active manual and score its landing. */
    void EndManual();
    /** Count completed half-turns for the active trick. */
    Sint32 Get180s();
    /** Finalize the current trick sequence after landing. */
    void Trick_Land();
    /** Save and temporarily adjust this skater's render transform. */
    void TempTransform();
    /** Restore this skater's saved render transform. */
    void TempRestore();
    /** Drive one controller vibration actuator for this skater. */
    void Vibrate(Sint32 time, Sint32 motor, Sint32 value);
    /** Apply deferred orientation flips before starting a new animation. */
    void MaybeFlipAnimationTransition();
    /** Start one animation from its first frame. */
    void Debug_RunAnim(Sint32 x, Sint32 line);
    /** Start one animation from a selected frame. */
    void Debug_RunAnim1(Sint32 x, Sint32 y, Sint32 line);
    /** Play one animation over a selected frame range. */
    void Debug_RunAnim2(Sint32 x, Sint32 y, Sint32 z, Sint32 line);
    /** Play one animation over a frame range with a secondary target frame. */
    void Debug_RunAnim3(Sint32 x, Sint32 y, Sint32 z, Sint32 zz, Sint32 line);
    /** Reset trick and physics state and start a bail script. */
    void Bail(Sint32 bailNumber, ELimitBailVel limitVelocity);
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
    void HandleBailOnLanding(Sint32 line);
    /** Resolve a nearly sideways landing against the surface plane. */
    void HandleBailPerpendicular(SVECTOR normal);
    /** Record a transition in the button-event ring. */
    void ButtonRecord(Uint8 button, Uint8 pressed);
    /** Find the previous pressed event in a time window. */
    Sint32 GetPreviousPressedEvent(Sint32 event, Sint32 skip, Sint32 time, Sint32 top);
    /** Resolve the current digital and analog direction. */
    Sint32 GetDirection();
    /** Clear the latest matching transition from the button-event ring. */
    void ButtonRemoveLast(Uint8 button, Uint8 pressed);
    /** Record the current state of every gameplay button. */
    void UpdateButtons();
    /** Add a trick request to the pending trick queue. */
    void QueueTrick(Sint16 *trick, Sint32 button, Sint32 eventTime);
    /** Process the oldest pending trick request. */
    void UpdateQueue();
    /** Start the trick script addressed by one trick-table entry. */
    void TriggerTrick(Sint16 *pTrick);
    /** Start the grind trick selected by its table index. */
    void TriggerTrick(Sint32 Trick);
    /** Report whether the queued action button remains held. */
    Sint32 ActionButtonHeld();
    /** Resolve one relative or absolute script animation frame. */
    Sint16 GetScriptFrame(Sint32 frame);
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
    void StateTransition(EPhysicsState state, Sint32 line);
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
    void MaybeManual(Sint32 time, Sint32 fromGround);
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
    void Trick_HoldTrick(Sint32 points);
    /** Rebuild the skater rotation matrix from its orientation basis. */
    void RotMatrixFromFRUVectors();
    /** Copy the current heading matrix into the skater angle vector. */
    void SetAnglesFromHeading();
    /** Correct the skater's sideways lean toward world-up. */
    void UprightSideways();
    /** Steer the skater toward the current terrain fall line. */
    void AlignToFallLine(Sint32 amount);
    /** Probe and resolve a collision along one side of the skater. */
    Sint32 CheckSide(Sint32 side, Sint32 sideCol, Sint32 bounceOff);
    /** Emit speed-dependent terrain sparks and vibration. */
    void DoTerrainEffects();
    /** Update manual balance and bail state. */
    void DoManualPhysics();
    /** Move the skater origin through collision-safe axis fallbacks. */
    void MoveOriginTo(Sint32 x, Sint32 y, Sint32 z);
    /** Rotate the heading and optionally the current velocity. */
    void RotateHeadingAndVelocity(Sint32 turnAngle, Sint32 rotateVelocity, Sint32 slipAngle);
    /** Reflect heading and velocity away from one collision plane. */
    void ReflectHeadingVelocityInPlane(SVECTOR normal, Sint32 angle);
    /** Smooth the riding normal and rebuild the orientation basis. */
    void OrientToNormal();
};

#endif // THPS2_CBRUCE_H
