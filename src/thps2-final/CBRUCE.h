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
#include "DUST.h"
#include "SLIGHT.h"
#include "STATS.h"
#include "BAIL.h"
#include "EPHYSICSSTATE.h"
#include "MECHLIST.h"

#ifndef THPS2_CBRUCE_H
#define THPS2_CBRUCE_H

struct CCamera;
struct CCar;
struct SLineInfo;
struct Item;

/**
 * The player-controlled skater: panel, input, trick, rail, physics and
 * history state on top of the animated CSuper body. The skater methods are
 * implemented in MECH.cpp and PHYSICS.cpp.
 */
struct CBruce : CSuper
{
    CPanelData mPanelData;
    CCamera *mpCamera;
    /** Ratings of the player's board, 1 to 5 each. */
    Uint8 mBoardOllie;
    Uint8 mBoardSpeed;
    Uint8 mBoardBalance;
    /** Trucks chosen for the board, an ETrucks. The looser, the sharper he turns on the ground. */
    Uint8 mBoardTurning;
    CCar *mIgnoreCar;
    CBruce *mpOtherPlayer;
    Sint16 mTrickPoints;
    char *mpTrickName;
    Sint32 mDoingAScript;
    Uint8 *mpTrick;
    Uint8 *mpOffTrick;
    Uint8 *mpJumpTrick;
    Uint8 *mpReturn;
    Uint8 *mpRailTrickQueued;
    Uint8 *mpManualTrickQueued;
    Sint32 mLipTrickQueued;
    Sint32 mManualFromGround;
    Sint32 mDebugScript;
    Sint16 mBailNumber;
    Sint16 mRailBailNumber;
    Sint16 mTrickGravity;
    /** Not used by any code. */
    Sint16 mComboNum;
    /** What the board adds to each of the skater's stats, in tenths of a point. */
    Sint16 mBoardBonus[NUMSTATS];
    Sint32 mActionButton;
    Sint32 mActionButtonEventTime;
    enum { MAX_EVENT = 32, MAX_TRICKS_QUEUED = 10 };
    SButtonEvent mEventQueue[MAX_EVENT];
    Sint32 mEventQueuePos;
    Uint8 mCurrentButtonState[32];
    STrickQueue mTrickQueue[MAX_TRICKS_QUEUED];
    Sint32 mTricksQueued;
    Sint32 mTrickQueueTail;
    Sint32 mRailTrickTime;
    Sint32 mManualTrickTime;
    Sint32 mRail_Parallel;
    Sint32 mRail_Backwards;
    Sint32 mRail_RightOfRail;
    Sint32 mRail_FrontSide;
    Sint32 mRail_SkaterFlipped;
    Sint32 mRail_LedgeType;
    Sint32 mRail_Direction;
    Sint32 mRail_BadLedge;
    Sint32 mFlipBackwardsFlag;
    Sint32 mRailSparks;
    Sint32 mHeavyFriction;
    Dust mDust;
    /** Blood asked for by BloodSplat and not yet emitted. */
    Sint32 mDoBloodThisFrame;
    Sint32 mBloodyBodyPart;
    Sint32 mMaxBloodBits;
    Sint32 mWallHitTimer;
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
    /** Never used. */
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
    /** Model parts of the board and its two pairs of wheels. */
    Sint32 mBoardPart[3];
    Sint32 mTags;
    Sint32 mSteals;
    /** Never used. */
    Item *mLastSItem;
    enum { MAX_TRICK_ITEM = 40 };
    /** Items to tag when the current combo is landed. */
    Item *mTrickItem[MAX_TRICK_ITEM];
    Sint32 mTrickItems;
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
    Sint32 mManualFriction;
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
    /** Material of the rail he is on, an ERailType. */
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
    /** XFrames when he was last on a rail. */
    Sint32 mLastRailTime;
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
    /** Never used. */
    Sint32 mGrindTrick;
    Sint32 mKickLockout;
    Sint32 mJumpSpeed;
    Sint32 mJumpFrame;
    /**
     * How far he has fallen since the top of his jump, zero when he did not leave
     * from the ground, and the greatest drop, in whole units, that he survives.
     */
    Sint32 mFallenDist;
    Sint32 mMaxDrop;
    /** Height of the ground below the skater's feet, relative to them; down is positive. */
    Sint32 mHeightAboveGround;
    /** Vertical blank and height at which he was last nearly upright, and his height when last on the ground. */
    Sint32 mLastFlatTime;
    Sint32 mLastFlatY;
    Sint32 mLastGroundY;
    Sint32 mWallrideTime;
    /**
     * Frames the current trick has been held, and the limit after which he bails; his
     * lip balance changes the limit, and zero means that there is none.
     */
    Sint32 mHandPlantTweaked;
    Sint32 mMaxHandPlant;
    /** Never used: scripts play the bails. */
    Sint32 mBailState;
    ELimitBailVel mLimitBailVel;
    Sint32 mInBail;
    Sint32 mHeadHit;
    Sint32 mMagicPoints;
    Sint32 mMagicTime;
    /**
     * Landed points that fill the special meter, and the time that it lasts then. The
     * time goes down by 2 in each frame.
     */
    enum { MAGIC_POINTS = 3000, MAGIC_TIME = 750 };
    enum { MAXGAP = 20 };
    Sint32 mGapChecksum[MAXGAP];
    Sint32 mGapType[MAXGAP];
    /** Gaps to award while he grinds or rides a manual, and their trigger nodes. */
    SGapTrick *mpGrindGapTrick;
    SGapTrick *mpManualGapTrick;
    Sint32 mGrindGapNode;
    Sint32 mManualGapNode;
    /** Gap of the trick goal waiting for the skater to land, and of the gap goal. */
    SGapTrick *mpTrickGap;
    SGapTrick *mpGoalGap;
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
    /** Set by a tap turn or a wall, so that the landing is neither perfect nor sloppy. */
    Sint32 mPerfectInhibit;
    Sint32 mPerfectLanding;
    Sint32 mSloppyLanding;
    /** Change of height from which a skater on the ground looks for his shadow's place again. */
    enum { ShadowCheckStep = 65 };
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
    /** Kind of ground under him, for example WoodTerrain, and the one whose rolling sound plays. */
    Sint32 mTerrain;
    Sint32 mTerrainSFX;
    EPhysicsState mPhysicsState;
    /** Never used. */
    Sint32 mUnusedState;
    EPhysicsState mOldPhysicsState;
    /**
     * PHYSICS_IN_AIR after a frame on an invisible face, and PHYSICS_ON_GROUND after one
     * on the ground, a rail or a wall or in a hand plant. It does not change in the air.
     */
    EPhysicsState mFramePhysicsState;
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
    Sint32 mSwitch;
    CVector mLastPos;
    /** The next three are never used. */
    CVector mNextPos;
    CSVector mLastAngles;
    CSVector mNextAngles;

    /**
     * Color of the glow on the skater, the color it moves to, how fast, and how fast it
     * fades to black afterward; zero keeps it.
     */
    Uint8 mGlowR;
    Uint8 mGlowG;
    Uint8 mGlowB;
    Uint8 mTargetGlowR;
    Uint8 mTargetGlowG;
    Uint8 mTargetGlowB;
    Uint8 mGlowSpeed;
    Uint8 mGlowDownSpeed;
    /** Brightness of the floor under the skater (256 is normal) and the value it moves to. */
    Sint32 mBrightness;
    Sint32 mBrightnessTarget;
    /** Scale the brightness gives the red, green and blue light and the ambient light. */
    Sint32 mDirectionalBrightness[3];
    Sint32 mAmbientBrightness;
    /** Never used. */
    Sint32 mUnusedScale;
    Sint32 mIgnoreBruceInputTimer;
    Sint32 mIgnoreBruceInputFreezeTimer;
    /** Never used. */
    Uint8 mAnalogue;
    /** Left/right analog stick deflection copied from the pad; negated when the screen is flipped. */
    Sint8 mAX;
    /** Forward/backward analog stick deflection copied from the pad. */
    Sint8 mAY;
    /** Analog aiming, which no code uses. */
    Uint8 mAnalogueAimInput;
    Sint8 mAnalogueAimForwardsBackwards;
    Sint8 mAnalogueAimLeftRight;
    Uint8 mDPadAimInput;
    Sint16 mAnalogueMotionAngle;
    Sint16 mAnalogueAimAngle;
    /** The skater's own copy of the level's light, and the light it follows. */
    SLight mLight;
    SLight *mpBaseLight;
    /** Goals of the level reached in this run. */
    Sint32 mSessionTapes;
    /** Set when the run earns a medal; nothing reads it. */
    Sint32 mSessionMedals;
    Uint16 mInAirTimer;
    Sint32 mBoardShift;
    Sint32 mNollieState;
    Sint32 mJustNollied;
    Sint32 mFakieOllie;
    /** Set by a push out of a wall: the next move is made without looking for walls. */
    Sint32 mMoveEvenIfLaterCollision;
    Sint32 mDriftUpright;
    Sint32 mLandSoundPlayed;
    Sint32 mOllieSoundPlayed;
    Sint32 mKeepManual;
    Sint32 mHistoryPos;
    enum { MAX_HISTORY = 100, NotInHistory = -1 };
    SHistory mHistory[MAX_HISTORY];

    /** Set the time for the level's command to ignore the player's input. */
    void SetIgnoreInputTimer(Sint32 time) { mIgnoreBruceInputTimer = time; }
    /** Set the time for the level's command to freeze the player's input. */
    void SetIgnoreInputFreezeTimer(Sint32 time) { mIgnoreBruceInputFreezeTimer = time; }

    /** Construct a skater and attach it to the live mech list. */
    CBruce();
    /** Stop skater sounds, release shadows and leave the mech list. */
    virtual ~CBruce();
    /** Refresh the orientation basis vectors from the skater matrix. */
    void FRUVectorsFromRotMatrix();
    /** Stand the skater upright, turned half a circle from the level's axes. */
    void ResetOrientation();
    /**
     * Count one more performance of a trick; return its new count. Spins is twice
     * the number of its spins, plus one in switch stance.
     */
    Sint32 History_Add(char *pName, Sint32 Spins);
    /** Count a trick once less after a bail. */
    void History_Remove(char *pName, Sint32 Spins);
    /** Empty this skater's trick history. */
    void History_Reset();
    /** Return a trick's index in the skater's history, or NotInHistory. */
    Sint32 History_Find(char *pName, Sint32 Spins);
    /** Initialize the inherited item and load this skater's hook packet. */
    void InitItem(char *pName);
    /** Work out the ratings and stat bonuses of the player's best board. */
    void GetBoardStats();
    /** Return one stat with every bonus, in tenths. */
    Sint32 GetStat(Sint32 Stat);
    /** Apply dynamic lighting from one collision face. */
    void CalculateDynamicLighting(Uint32 *p_face, Item *p_item, Sint32 x, Sint32 z);
    /** Flip the skater's orientation to follow current velocity. */
    Sint32 FlipToVelocity();
    /** Ask for blood from one of the skater's body hooks; HandleBloodSplat sheds it. */
    void BloodSplat(Sint32 BodyPart, Sint32 MaxBloodBits);
    /** Hide this skater's board and wheel subobjects. */
    void BoardOff();
    /** Show this skater's board and wheel subobjects. */
    void BoardOn();
    /** Advance all per-frame skater physics state. */
    void DoPhysics();
    /** Cast a downward ray and refresh this skater's shadow. */
    void DoShadowCheck();
    /** Respond to touching another body; does nothing. */
    void CollideWithObject(CBody *pOb);
    /** Cache the current analog-stick input. */
    void ReadAnalogueInput();
    /** Update water contact and emit periodic surface ripples. */
    void HandleWater();
    /** Advance the glow color toward its current target. */
    void GlowUpdate();
    /** Light the skater by the level's light and the brightness under it. */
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
    void Trick_PlayerInit(Uint16 player_num);
    /** Start a new airborne trick sequence. */
    void Trick_TakeOff();
    /** Clears accumulated trick state after a bail. */
    void Trick_Bail();
    /** Adds one named trick to the active scoring sequence. */
    void Trick_Trick(char *pName, Sint32 Points, Sint32 Lock, Sint32 GapNum = -1);
    /** Clears the buffered tap-turn state. */
    void ResetTrickBuffers();
    /** End an active manual and score its landing. */
    void EndManual();
    /** Remember an item to tag when the combo is landed. */
    void AddTrickItem(Item *pItem);
    /** Find the model that holds a body part of the animation. */
    Sint32 TranslatedPartNumber(Sint32 n);
    /** Spray the blood of a splat that is waiting. */
    void HandleBloodSplat();
    /** Move the board up or down in the skater's models. */
    void ShiftBoard(Sint32 Shift);
    /** Count completed half-turns for the active trick. */
    Sint32 Get180s();
    /** Finalize the current trick sequence after landing. */
    void Trick_Land();
    /** Look for a gap that ends at the lip trick just started. */
    void CheckForLipGaps();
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
    void Bail(Sint32 BailNumber, ELimitBailVel LimitBailVel);
    /** Count the trick object attached to a rail as tricked on. */
    void TrickObRailNode(Sint16 Node);
    /** Begin grinding, or a lip trick, on the pending rail contact. */
    void StartGrind(Sint32 Lipping);
    /** Decide whether he takes the rail he has reached, for a grind or a lip trick, or bails. */
    void HandleStickToRail();
    /** Bail when a landing cannot complete the current trick safely. */
    void HandleBailOnLanding(Sint32 line);
    /** Rate a landing, and bail when it is nearly sideways or from too high. */
    void HandleBailPerpendicular(SVECTOR Normal);
    /** Record a transition in the button-event ring. */
    void ButtonRecord(Uint8 Button, Uint8 Pressed);
    /** Find the previous pressed event in a time window. */
    Sint32 GetPreviousPressedEvent(Sint32 Event, Sint32 Skip, Sint32 Time, Sint32 Top, Sint32 IgnoreDiagonals);
    /** Resolve the current digital and analog direction. */
    Sint32 GetDirection();
    /** Clear the latest matching transition from the button-event ring. */
    void ButtonRemoveLast(Uint8 Button, Uint8 Pressed);
    /** Record the current state of every gameplay button. */
    void UpdateButtons();
    /** Add a trick request to the pending trick queue. */
    void QueueTrick(Uint8 *pTrick, Sint32 Button, Sint32 EventTime, Sint32 LipTrick, Sint32 Manual, Sint32 Special);
    /** Process the oldest pending trick request. */
    void UpdateQueue();
    /** Start the trick script addressed by one trick-table entry. */
    void TriggerTrick(Uint8 *pTrick);
    /** Start the grind trick selected by its table index. */
    void TriggerTrick(Sint32 Trick);
    /** Report whether the queued action button remains held. */
    Sint32 ActionButtonHeld();
    /** Resolve one relative or absolute script animation frame. */
    Sint16 GetScriptFrame(Sint32 Frame);
    /** Advance the active animation script until it requests a wait. */
    void UpdateScript();
    /** Update button history, trick queues, and the active trick script. */
    void HandleTricksNew();
    /** Queue the tricks whose button sequences the recent input completes. */
    void MaybeTriggerTrick();
    /** Limit the skater's movement while he bails, and slow him down. */
    void HandleBailStates();
    /** Resolve collisions against the other active skater. */
    void HandlePlayerCollisions();
    /** Enter a new physics state. The source line of the call is not used. */
    void StateTransition(EPhysicsState NewState, Sint32 line);
    /** Resolve collisions against the surfaces beside the skater. */
    void CheckSideCollisions();
    /** Clamp and damp the final per-frame velocity. */
    void LimitFinalSpeed();
    /** Probe the frame's movement segment for trigger zones. */
    void CheckForTriggers();
    /** Start a powerslide when the player taps R2 while rolling. */
    void MaybeCess();
    /** Run the update for the current physics state. */
    void HandlePhysicsStates();
    /** Brake while only Down is held, and run the braking animations. */
    void HandleBraking();
    /** Let L2 switch him to the nose of the board and back while he rolls. */
    void HandleNollie();
    /** Update the skater while a hand-plant animation is active. */
    void DoHandPlantPhysics();
    /** Apply grounded movement, collision, and friction behavior. */
    void DoOnGroundPhysics();
    /** Advance the skater along the active grind rail. */
    void DoOnRailPhysics();
    /** Bail when leaning too far into a surface normal. */
    void HandleLeaningBail(SVECTOR Normal);
    /** Resolve an airborne collision against an air polygon. */
    void HitAirPoly(SLineInfo &line_info);
    /** Start a manual when the recent input sequence permits it. */
    void MaybeManual(Sint32 Time, Sint32 FromGround);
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
    /** Update the active flip angle and the number of flips left. */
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
    void Trick_HoldTrick(Sint32 Points);
    /** Rebuild the skater rotation matrix from its orientation basis. */
    void RotMatrixFromFRUVectors();
    /** Copy the current heading matrix into the skater angle vector. */
    void SetAnglesFromHeading();
    /** Correct the skater's sideways lean toward world-up. */
    void UprightSideways();
    /** Steer the skater toward the current terrain fall line. */
    void AlignToFallLine(Sint32 Amount);
    /** Probe and resolve a collision along one side of the skater. */
    Sint32 CheckSide(Sint32 Side, Sint32 SideCol, Sint32 BounceOff);
    /** Emit speed-dependent terrain sparks and vibration. */
    void DoTerrainEffects();
    /** Update manual balance and bail state. */
    void DoManualPhysics();
    /** Move the skater origin through collision-safe axis fallbacks. */
    void MoveOriginTo(Sint32 x, Sint32 y, Sint32 z);
    /** Probe for ground when the skater flies off a transition; nothing uses the result. */
    void LeaveTransition();
    /** Forget the trick the skater is performing and the ones he has queued. */
    void CancelLastTrick();
    /** Bring the skater a step closer to upright in the air. */
    void DriftUpright();
    /** Turn the skater by his lean, or toward the fall line in the air, and count the spin. */
    void Handle_AutoTurn();
    /** Rotate the heading and optionally the current velocity. */
    void RotateHeadingAndVelocity(Sint32 TurnAngle, Sint32 RotateVelocity, Sint32 SlipAngle);
    /** Stop movement into a plane and turn the skater to run along it. */
    void ReflectHeadingVelocityInPlane(SVECTOR Normal, Sint32 Angle);
    /** Smooth the riding normal and rebuild the orientation basis. */
    void OrientToNormal();
};

/** First skater in the list of skaters, or null while there is none. */
#define SKATER_FIRST ((CBruce *)MechList)
/** The skater after another one in that list, or null for the last. */
#define SKATER_NEXT(skater) ((CBruce *)(skater)->mNextItem)

#endif // THPS2_CBRUCE_H
