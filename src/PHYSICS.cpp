// PHYSICS.cpp -- Skater physics: ground, air, rail, wall-ride, manual and plant
// movement, collisions and bails, button input and trick scripts, trick
// scoring, and the skater's rolling, grind and wind sounds.
//
// StateTransition, Debug_RunAnim and a few others are passed __LINE__, and the demo
// holds the numbers of the original file, so each call stands on its original line.
// Blank runs stand where that file had lines that left no code.  An edit here
// has to leave every call on its line.












































#include "TYPES.h"
#include "globals.h"
#include "PHYSICS.h"
#include "ANGLE.h"
// Particle classes
#include "CBIT.h"
#include "CGRINDSPARK.h"
#include "CSPARK.h"

#include "SBUTTONEVENT.h"
#include "STRICKQUEUE.h"

#include "M3D.h"
#include "PANEL.h"
#include "MECH.h"
#include "MAIN.h"
#include "RFRONT.h"
#include "STATS.h"
#include "M3DFACE.h"
// Current level, replay descriptors and the bit-cache switch.
#include "GLEVEL.h"
#include "VIDEOINFO.h"
#include "BIT.h"

#include <STDDEF.H>
#include <STDIO.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include <LIBGPU.H>
#include "MIPS.h"
#include "M3DUTILS.h"
#include "M3DZONE.h"
#include "PAD.h"
#include "PSXREGION.h"
#include "M3DCOLIJ.h"

#include "CTRICK.h"
#include "CPANELDATA.h"
#include "CAREER.h"
#include "EPHYSICSSTATE.h"
#include "BAIL.h"
#include "CROWD.h"
#include "FILEIO.h"
#include "RAIL.h"
#include "TRIG.h"
#include "TRIGNODE.h"
#include "TRIGSTATE.h"
#include "SPOOL.h"
#include "CSUPER.h"
#include "M3DMATHS.h"
#include "FIXEDVECTORLENGTH.h"
#include "CVECTOROPS.h"
#include "SFX.h"
#include "MEM.h"
#include "PLATFORM.h"
#include "TRICKOB.h"
#include "UTILS.h"
#include "DEFAULTANIMATIONS.h"
#include "ZEROVECTOR.h"
#include "CBRUCE.h"
#include "SKATERHOOKS.h"
#include "SVIDEOINFO.h"

// The frame of the head bail on which each skater bleeds.
#include "HEADBLOODATFRAME.h"

// The numbers of the skater's animations.
#include "SKATERANIMS.h"

// Called before they are defined.

void UberFrig(CBruce *pSkater, CVector Pos, char *text);
Sint16 *Trick_Skip(Sint16 *pTrick);

void ExtraAnims_AddTrick(Sint16 *pTrick);
void ExtraAnims_AddTrickTable(Sint16 *pKeys);
Sint32 InterpolateFrame(Sint32 Current, Sint32 Dest);

/** Animation phases used by mBrakeMode. */
enum {
    BRAKE_NOT = 0,
    BRAKE_START = 1,
    BRAKE_RETURN = 3,
    BRAKE_END = 4,
    BRAKE_FOOTDOWN = 5,
    BRAKE_FOOTBACK = 6
};

/** Frames that a trick stays in the queue. XFrames counts 60 of them in a second. */
enum { MAX_TRICK_QUEUE_TIME = 180 };

/** No event of the queue fits. */
enum { NoEvent = -1 };

/** Most buttons of a combination besides its last two. */
enum { MAXOTHERBUTTONS = 10 };

/** Pulling the stick back this far makes a turn sharp. */
enum { SharpTurnStick = 31 };

/** Frames for the tap of up before a jump, and for the second one of a boneless. */
enum { UpTapFrames = 20, SecondTapFrames = 35 };

/** Turn when he jumps off a rail to the side. */
enum { TURN_AWAY = 200 };

/** Most speed that the score of a landing adds. */
enum { MaxLandingBoost = 20 };

/** Frames until the next kick, and how steeply up he may ride to kick. */
enum { KickLockoutFrames = 20, KickSlope = -1228 };

/** Push of a kick, and with square held or from the first step; and the frames it works in. */
enum { KickPush = 4, StrongKickPush = 8, KickPushStart = 10, KickPushEnd = 16 };

/** Last frames of the lean animations: upright, and crouched to either side. */
enum { StandingLeanFrames = 22, CrouchedPositiveLeanFrames = 12, CrouchedNegativeLeanFrames = 15 };

/** Smallest step in which the lean of the animation wears off. */
enum { LeanReturnStep = 1024 };

/** Kinds of manual in mManual: leaning back on the tail and forward on the nose. */
enum { ManualOnTail = 1, ManualOnNose = 2 };















/** Default animation IDs followed by the writable extra-animation workspace. */
Sint16 DefaultAnimations[362] = {
    SKATER_ANIM_IDLE, SKATER_ANIM_KICK_OFF, SKATER_ANIM_KICK_LOOP, SKATER_ANIM_KICK_TO_IDLE,
    SKATER_ANIM_OLLIE, SKATER_ANIM_LAND, SKATER_ANIM_TURN_LEFT, SKATER_ANIM_TURN_RIGHT,
    SKATER_ANIM_CROUCH, SKATER_ANIM_CROUCH_TURN_LEFT, SKATER_ANIM_CROUCH_TURN_RIGHT, 11,
    SKATER_ANIM_FLAIL_HIT_BACK, SKATER_ANIM_NOLLIE, SKATER_ANIM_IN_AIR_IDLE, 16, 17,
    SKATER_ANIM_LAND_TO_CROUCHED, SKATER_ANIM_CROUCHED_TO_IN_AIR_IDLE,
    SKATER_ANIM_IDLE_TO_IN_AIR_IDLE, 33, SKATER_ANIM_HANDPLANT, SKATER_ANIM_WALLRIDE_LEFT,
    SKATER_ANIM_WALLRIDE_RIGHT, 37, 38, 39, ANIM_MANUAL, ANIM_NOSEBALANCE, 42, 44, 45,
    SKATER_ANIM_FALLBACK, 47, 48, SKATER_ANIM_BRAKE_OLD, SKATER_ANIM_FACESMASH,
    SKATER_ANIM_GETUP, 56, 57, 58, 65, 66, 67, 68, 69, 70, 71, 72, 99, 100, 101, 102, 103, 104,
    123, 124, 125, 126, 128, 129, 132, 133, SKATER_ANIM_CESS_SLIDE, SKATER_ANIM_BRAKE_SLIDE,
    135, 136, 137, 69, SKATER_ANIM_BONELESS, -1, -1,
};


/** Ground steering and the lean animation use the same base angle. */
enum { GroundLeanLimit = 45 * ONE };

/** The skater's vertical acceleration depends on the riding state. */

enum {
    AIR_GRAVITY_PER_POINT = 130,
    GROUND_GRAVITY = 6500,
    WALL_GRAVITY = 9000,
    RAIL_GRAVITY = 13000
};

/** Frames for the looping wall-ride stance on either side. */
enum { WallRideLoopStart = 7, WallRideLoopEnd = 9, WallRideLoopFPS = 15 };

/** Heading deflections are in 1/4096 turns. Push speed uses 20.12 units. */
enum { ANGLE_FROM_WALL = 25, WALLRIDE_REFLECTION_ANGLE = 200, REFLECTION_PUSH_SPEED = 205 };

/** The stat cheat, the direction up in the world, and a control scheme that nothing uses. */
int Cheat_StatsOverride = 0;
CVector WorldUp;
Sint32 SelectedControlScheme = 1;

/** Downward acceleration applied to gravity-driven gameplay objects. */
CVector WorldGravity(0, 8 * ONE, 0);

/** Nothing uses this. */
CVector UpNormal;

/** Player-one multiplayer wins, losses, streak, and high-tag record. */
Sint32 GWins1;
Sint32 GLosses1;
Sint32 GStreak1;
Sint32 GHighTags1;

/** Player-two multiplayer wins, losses, streak, and high-tag record. */
Sint32 GWins2;
Sint32 GLosses2;
Sint32 GStreak2;
Sint32 GHighTags2;

/** Flags of the last face GetFaceFlags looked at, and its kind of ground. */
Sint32 Face_Air;
Sint32 Face_Skateable;
Sint32 Face_WallRide;
Sint32 Face_Visible;
Sint32 Face_Terrain;

/** Number of extra animations appended to the default table. */
Sint32 NumExtraAnims;




/** The face flag of a face from which a jump sticks to invisible faces. */
enum { FU_STICKTOTAGGED = 1 << 5 };




/** The skater stays 30 units off the surface. */
enum { GROUND_OFFSET = 30 };

/** Measure ground and wall contacts from 70 units above the skater. */
enum {
    SurfaceProbeHeight = 70,
    ShortProbeDepth = 128,
    GroundProbeDepth = 256,
    SurfaceContactDistance = 116
};

/** A wall whose normal points down at least this much throws the skater off. */
enum { DownwardNormalLimit = 3278 };

/** A turn beyond this counts as half a turn. */
enum { NEAR180 = 1500 };

/** Riding into a wall faster and straighter than this turns him away from it. */
enum { WallBounceSpeed = 6, WallBounceDot = 2896, WallBounceTurn = 200 };

/** How far the walls beside him are looked for, in a bail and otherwise. */
enum { BailSideReach = 70, SideReach = 10 };

/** Speed from which the vibration on rough ground gets no weaker. */
enum { MaxFeedbackSpeed = 64 };

/** Dot product of unit vectors, about a hundredth, within which two directions are level. */
enum { LevelDot = 41 };

/** Values of mLastTurnDirection. */
enum { NotTurned, TurnedLeft, TurnedRight };

/** Angle he is turned upright by in each frame. */
enum { UprightStep = 11 };

/** Frames on one normal after which he stands by it. */
enum { SettledNormalFrames = 25 };

/** A trick script writes this for the frame its animation runs to. */
enum { ScriptTargetFrame = 10001 };

/** Frames without a kick after getting up from a bail. */
enum { BailLockoutFrames = 4 };

/** How far to the side a leaning skater looks for a wall. */
enum { MAX_LEAN_DIST = 90 };

/** Checksum for a gap that is lost: no trigger ends it. */
enum { LostGapChecksum = 12345 };

/** XFrames after which the automatic test leaves a level. */
enum { AutoTestFrames = 100 };

/** How long he turns to the fall line after a takeoff. Each frame of steering takes three off, or one with square or circle held. */
enum { AutoTurnTime = 15, AutoTurnStep = 3 };

/** Frames without a rail after he leaves one, and without that same rail, also when he jumps off it. */
enum { NoRailFrames = 5, NoSameRailFrames = 15, JumpNoSameRailFrames = 5 };

/** Frames without a rail, and without a trick, after something in the air turned him off. */
enum { DeflectedNoRailFrames = 10, DeflectedNoTrickFrames = 15 };

/** Strength with which he is steered toward the fall line on the ground and in a wall ride. */
enum { GroundFallLinePull = 40, WallRideFallLinePull = 4 };

/** How much farther he reaches for the ground after an invisible face, and what that loses in each frame. */
enum { AirReach = 20, AirReachStep = 5 };

/** Lengths and places of the probes for something above the skater and beside him while he leans. */
enum { HeadProbeHeight = 60, LeanProbeHeight = 100, LeanContactDistance = 60 };


/**
 * Copies the flags of the face a line check hit into the Face_* globals: air,
 * skateable, wallride, terrain type and visibility.  Does nothing when the
 * check hit no item.
 *
 * @param line_info  Collision result whose face data supplies the flags.
 */
void GetFaceFlags(SLineInfo *line_info)
{
    if (line_info->pItem != 0)
    {
        Face_Air = M3dFace_SurfaceFlags(line_info->pFace) & FU_BULLETSMISS;
        Face_Skateable = (M3dFace_SurfaceFlags(line_info->pFace) & FU_NONSKATEABLE) == 0;
        Face_WallRide = (M3dFace_SurfaceFlags(line_info->pFace) & FU_NONWALLRIDE) == 0;
        Face_Visible = line_info->pFace[CFACE_FLAGS] & FACEFLAGS_TRANSRATELO;
        Face_Terrain = (M3dFace_SurfaceFlags(line_info->pFace) & FU_TERRAIN) >> FU_TERRAINSHIFT;
    }
}

/**
 * Ping-pong a frame counter across a range at the requested rate
 *
 * @param a  First frame in the range.
 * @param b  Last frame in the range.
 * @param fps  Playback rate used to advance the range.
 * @return The current frame in the ping-pong cycle.
 */
Sint32 PingPong(Sint32 a, Sint32 b, Sint32 fps)
{
    Sint32 dif = b - a;
    Sint32 x = XFrames / (FramesPerSecond / fps) % (dif * 2);
    if (x > dif)
        x = dif * 2 - x;

    return a + x;
}

/**
 * Frames without a turn after which he can be turned to the other side, and the fall line for
 * each step of the turn.
 */
enum { TurnMemoryFrames = 10, FallLinePerStep = 260 };



/** Height of the skater's rotation pivot in 20.12 coordinates. */
enum { SpinPivotHeight = 70 * ONE };

/** How far he reaches for the ground on an invisible face. */
enum { InvisibleContactDistance = 160 };

/** Dot of the normals of two faces below which the edge between them is sharp: he reaches farther, or skates off. */
enum { SharpEdgeDot = 3800, SkateOffDot = 3000 };





/**
 * Saves the current position and rotation matrix for TempRestore, applies the
 * flip and X/Z spin angles about a point 70 units up the skater and any manual
 * lean, then rebuilds the world transform.
 */
void CBruce::TempTransform()
{
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;

    mTempRotationMatrix = mRotationMatrix;
    mTempPos = mPos;

    if (mFlipNum || mRotateTotal[0] || mRotateTotal[2])
    {
        VECTOR zero;
        VECTOR v;
        VECTOR v2;
        VECTOR v3;

        zero.vx = zero.vy = zero.vz = 0;
        TransMatrix(&mRotationMatrix, &zero);
        TransMatrix(&SurfaceRotMatrix, &zero);

        v.vx = 0;
        v.vy = SpinPivotHeight;
        v.vz = 0;
        ApplyMatrixLV(&mRotationMatrix, &v, &v2);

        RotAngle.vx = RotAngle.vy = RotAngle.vz = 0;
        if (mRotateCount[0])
            RotAngle.vx = mRotateTotal[0] & AngleMask;
        if (mRotateCount[2])
            RotAngle.vz = mRotateTotal[2] & AngleMask;
        if (mFlipNum)
            RotAngle.vx = mFlipAngle & AngleMask;

        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        ApplyMatrixLV(&mRotationMatrix, &v, &v3);

        mPos.vx = mPos.vx + v2.vx - v3.vx;
        mPos.vy = mPos.vy + v2.vy - v3.vy;
        mPos.vz = mPos.vz + v2.vz - v3.vz;
    }

    if (mManualLean)
    {
        MATRIX Rail_RotMatrix;
        SVECTOR RotAngle;

        RotAngle.vy = 0;
        RotAngle.vz = 0;
        RotAngle.vx = (mManualLean / 10) & AngleMask;
        RotMatrixYXZ(&RotAngle, &Rail_RotMatrix);
        MulMatrix(&mRotationMatrix, &Rail_RotMatrix);
        FRUVectorsFromRotMatrix();
    }

    // Rebuild the skater's world transform.
    M3d_BuildTransform(this);
}

/**
 * Restores the rotation matrix and position saved by TempTransform.
 */
void CBruce::TempRestore()
{
    mRotationMatrix = mTempRotationMatrix;
    mPos = mTempPos;
}

/**
 * Assigns this skater a score-panel slot through Panel_PlayerInit: slot 0 for
 * the skater at the head of MechList, slot 1 otherwise.
 *
 * @param player_num  Player number; Panel_PlayerInit ignores it.
 */
void CBruce::Trick_PlayerInit(Uint16 player_num)
{
    Panel_PlayerInit(player_num, this);
}

/**
 * Begin a new trick sequence as the skater leaves the ground.  Clears the
 * landing and no-trick flags, marks the take-off, starts the turn to the fall line, resets the
 * tap-turn buffer (unless on an invisible face) and the spin locks, and tells the panel; in
 * free skate the trick history is also cleared.  Does nothing while wall
 * riding or when the skater has no play time.
 */
void CBruce::Trick_TakeOff()
{
    if (mPhysicsState == PHYSICS_IN_WALLRIDE || mPlayTime == 0)
        return;
    mPerfectLanding = 0;
    mSloppyLanding = 0;
    mTrickTookOff = 1;
    mNoTrick = 0;
    mAutoTurn = AutoTurnTime;
    if (mPhysicsState != PHYSICS_ON_INVISIBLE)
    {
        ResetTrickBuffers();
    }
    mNoSpin = 0;
    mNoSpinScore = 0;
    Panel_TakeOff(this);
    if (GGame == GAME_PRACTICE)
    {
        History_Reset();
    }
}


















/** Extra lean of a manual begun soon after the last one, and what it loses in each frame. */
enum { MANUAL_CHEESE = 4000, MANUAL_CHEESE_STEP = 200 };

/**
 * Records a trick with the panel.  A negative score is recorded as positive
 * with repeat-score depreciation turned off.  Ignored unless the skater has
 * taken off; in HORSE it also ends the skater's play time.
 *
 * @param pName  Trick name.
 * @param Points  Trick score; a negative value exempts the trick from
 *                repeat-score depreciation.
 * @param Lock  Panel spin lock: SpinOpen counts the spins made until the next trick, SpinLocked takes
 *              the skater's spins now, SpinNone records the trick with no spins.
 */
void CBruce::Trick_Trick(char *pName, Sint32 Points, Sint32 Lock)
{
    if (mTrickTookOff == 0)
        return;


    if (GGame == GAME_HORSE)
        mPlayTime = 0;







    Sint32 Dep = 1;
    if (Points < 0)
    {
        Points = -Points;
        Dep = 0;
    }



    mPanelData.Trick(pName, Points, Lock, Dep);
}

/**
 * Adds points to the trick being held and refreshes its panel message.
 *
 * @param Points  Points to add to the held trick.
 */
void CBruce::Trick_HoldTrick(Sint32 Points)
{
    Panel_HoldTrick(this, Points);
}

/**
 * Ends a manual in progress and lands its trick sequence.
 */
void CBruce::EndManual()
{
    if (mManual != 0)
    {
        mManual = 0;
        Trick_Land();
    }
}

/**
 * Counts the half turns spun this trick.  Outside a manual, with spin scoring
 * allowed, more than 1500 units of rotation (about 132 degrees) count as
 * one more half turn and clear the tally.
 *
 * @return mNum180Spins plus any half turn completed from the tally.
 */
Sint32 CBruce::Get180s()
{
    Sint32 spins = mNum180Spins;
    if (!mManual && !mNoSpinScore && Abs(mTallyAngles) > NEAR180)
    {
        spins++;
        mTallyAngles = 0;
    }
    return spins;
}

/**
 * Finalize spin and landing bonuses, refresh the panel's trick queue, award
 * crowd/special-meter feedback, and reset the per-air trick state.
 */
void CBruce::Trick_Land()
{
    mFlipNum = 0;
    mTricks++;



    mNum180Spins = Get180s();



    // A lone half turn off an invisible face does not count.
    if (mNum180Spins == 1 && mOldPhysicsState == PHYSICS_ON_INVISIBLE)
        mNum180Spins = 0;



    if (mNum180Spins == 0)
    {
        mPerfectLanding = 0;
        mSloppyLanding = 0;
    }


    if (mPerfectLanding)
        SFX_PlayX(SND_PERFECT, NormalSoundVolume, 0);

    if (mSloppyLanding)
        SFX_PlayX(SND_SLOPPY, NormalSoundVolume, 0);


    mPanelData.TrickMessageRefresh();

    if ((mPanelData.mTQStack == 0
         || (mPanelData.mTQStack > 0
             && mPanelData.mTQ[mPanelData.mTQStack - 1].locked != 0))
        && mNum180Spins != 0
        && (mOldPhysicsState != PHYSICS_ON_INVISIBLE || mNum180Spins > 1))
    {
        Trick_Trick("OLLIE", mNum180Spins * -50, SpinOpen);
        mTrickAwarded = 1;
    }

    Panel_Land(this);

    mNoSpinScore = 0;
    mNoSpin = 0;


    if (mTrickAwarded && mLastSItem)
        mLastSItem = 0;





    if (mTrickAwarded && GGame == GAME_HORSE)
        mPlayTime = 0;


    Crowd_Cheer(mPanelData.mLandedTotal);

    if (mTrickAwarded)
    {
        if (mMagicTime == 0)
        {
            mMagicPoints += mPanelData.mLandedTotal;
            if (mMagicPoints >= MAGIC_POINTS)
            {
                mMagicPoints = 0;
                mMagicTime = MAGIC_TIME;
            }
        }
        else
        {
            mMagicTime += mPanelData.mLandedTotal / 5;
            if (mMagicTime > MAGIC_TIME)
                mMagicTime = MAGIC_TIME;
        }
    }

    mTrickAwarded = 0;
    mDoingWhatTrick = 0;
    mNum180Spins = 0;
    mTallyAngles = 0;
    mTrickTookOff = 0;
}

/**
 * Ends the trick sequence with a bail: clears the take-off, spin, gap and
 * special-meter state, has the crowd react (to the lost score, or to the bail
 * speed when there was none), deletes the blood particles, tells the panel and
 * vibrates the pad.  In HORSE it also ends the play time.
 */
void CBruce::Trick_Bail()
{
    if (GGame == GAME_HORSE)
    {
        mPlayTime = 0;
    }
    mTrickTookOff = 0;
    mNum180Spins = 0;
    mTallyAngles = 0;
    mGaps = 0;
    mpGrindGapTrick = 0;
    mFlipNum = 0;
    mNoSpinScore = 0;
    mNoSpin = 0;
    mMagicPoints = 0;
    mMagicTime = 0;
    Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));








    Sint32 Score = mPanelData.TotalScore();






    if (Score != 0)
        Crowd_Ahh(Score);
    else
        Crowd_Oww(Speed >> FRACBITS);



    mBlood.Reset();







    Panel_Bail(this);
    mTrickAwarded = 0;
    mDoingWhatTrick = 0;
    Vibrate(8, LargeMotor, 150);
}

/**
 * Switch on a vibration motor in this skater's controller.  Nothing happens
 * when vibration is disabled for the player in the options or while a replay
 * is playing back; in HORSE the pad index follows GHorsePlayer.
 *
 * @param time  Vibration duration.
 * @param motor  Controller actuator index.
 * @param value  Vibration intensity.
 */
void CBruce::Vibrate(Sint32 time, Sint32 motor, Sint32 value)
{
    Sint32 index = mIndex;
    if (GGame == GAME_HORSE)
        index ^= GHorsePlayer;
    if (GCareer.Options.VibrationEnabled[index])
    {

        if (GVInfo1.VideoMode != VIDEO_PLAYBACK && GVInfo2.VideoMode != VIDEO_PLAYBACK)
            Pad_ActuatorOn(index, time, motor, value);
    }
}



















/** Length of the fall line that counts as full tilt. An invisible face gets one this long. */
enum { FullFallLine = 13000 };

/**
 * Moves the skater into a new physics state.  Entering the air or an
 * invisible face from anything but the other counts one more air; entering an
 * invisible face records the fall line from the front vector; leaving a
 * wallride for the air awards WALL RIDE and swaps the right and up axes back.
 * The rotation matrix is then rebuilt from the axes.
 *
 * @param NewState  Destination physics state.
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::StateTransition(EPhysicsState NewState, Sint32 line)
{






    if (mPhysicsState != NewState)
    {
        if (NewState == PHYSICS_IN_AIR && mPhysicsState != PHYSICS_ON_INVISIBLE)
        {
            mAirs++;
        }
        if (NewState == PHYSICS_ON_INVISIBLE && mPhysicsState != PHYSICS_IN_AIR)
        {
            mAirs++;
        }
    }

    if (mPhysicsState != PHYSICS_ON_INVISIBLE && NewState == PHYSICS_ON_INVISIBLE)
    {
        mLastFallLine = mFront;
        mLastFallLine.vx = -Mips_FixMul(mLastFallLine.vx, FullFallLine);
        mLastFallLine.vy = Mips_FixMul(mLastFallLine.vy, FullFallLine);
        mLastFallLine.vz = -Mips_FixMul(mLastFallLine.vz, FullFallLine);
    }

    if (mPhysicsState == PHYSICS_IN_WALLRIDE && NewState == PHYSICS_IN_AIR)
    {
        Trick_Trick("WALL RIDE", 500, SpinLocked);


        if (mAnim == SKATER_ANIM_WALLRIDE_LEFT)
        {
            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
            {
                CVector Temp = mRight;
                mRight = -mUp;
                mUp = Temp;
            }
            else
            {

                CVector Temp = mRight;
                mRight = mUp;
                mUp = -Temp;
            }
        }
        else
        {
            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
            {
                CVector Temp = mRight;
                mRight = mUp;
                mUp = -Temp;
            }
            else
            {
                CVector Temp = mRight;
                mRight = -mUp;
                mUp = Temp;
            }
        }
    }

    RotMatrixFromFRUVectors();
    mPhysicsState = NewState;
}

/**
 * Applies the stance change or turn-around left pending by the previous
 * animation.  A powerslide played to frame 16 (which also clears mCess) or a
 * pending mFlipAfter toggles the model mirror flag. A pending mRotateAfter
 * turns the skater around by negating his front and right axes.
 */
void CBruce::MaybeFlipAnimationTransition()
{
    if (mAnim == SKATER_ANIM_CESS_SLIDE && mFrame >= 16)
    {
        mCess = 0;
        mExtraFlags ^= CSuper::EXTRAFLAGS_FLIPANIM;
    }
    if (mFlipAfter != 0)
    {


        mFlipAfter = 0;
        mExtraFlags ^= CSuper::EXTRAFLAGS_FLIPANIM;
    }


    if (mRotateAfter != 0)
    {



        mRotateAfter = 0;
        mFront.vx = mRotationMatrix.m[0][2] = -mFront.vx;
        mFront.vy = mRotationMatrix.m[1][2] = -mFront.vy;
        mFront.vz = mRotationMatrix.m[2][2] = -mFront.vz;
        mRight.vx = mRotationMatrix.m[0][0] = -mRight.vx;
        mRight.vy = mRotationMatrix.m[1][0] = -mRight.vy;
        mRight.vz = mRotationMatrix.m[2][0] = -mRight.vz;
    }
}

/**
 * Play an animation from its first frame to its last at normal speed, after
 * applying any pending flip or turn-around from the previous animation.
 *
 * @param x  Animation index.
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::Debug_RunAnim(Sint32 x, Sint32 line)
{
    MaybeFlipAnimationTransition();
    SetAnimSpeed(AnimationFrameUnit);
    RunAnim(x, 0, END, NO_TURN_BACK);
}

/**
 * Play an animation from a chosen frame to its last frame at normal speed,
 * after applying any pending flip or turn-around from the previous animation.
 *
 * @param x  Animation index.
 * @param y  Starting animation frame.
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::Debug_RunAnim1(Sint32 x, Sint32 y, Sint32 line)
{
    MaybeFlipAnimationTransition();
    SetAnimSpeed(AnimationFrameUnit);
    RunAnim(x, y, END, NO_TURN_BACK);
}

/**
 * Play an animation over a chosen frame range at normal speed, after applying
 * any pending flip or turn-around from the previous animation.
 *
 * @param x  Animation index.
 * @param y  Starting animation frame.
 * @param z  Ending animation frame.
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::Debug_RunAnim2(Sint32 x, Sint32 y, Sint32 z, Sint32 line)
{
    MaybeFlipAnimationTransition();
    SetAnimSpeed(AnimationFrameUnit);
    RunAnim(x, y, z, NO_TURN_BACK);
}

/**
 * Play an animation over a chosen frame range at normal speed with an explicit
 * secondary target frame, after applying any pending flip or turn-around from
 * the previous animation.
 *
 * @param x  Animation index.
 * @param y  Starting animation frame.
 * @param z  Ending animation frame.
 * @param zz  Frame to turn back toward on reaching the ending frame, or 0 or
 *            less to finish there.
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::Debug_RunAnim3(Sint32 x, Sint32 y, Sint32 z, Sint32 zz, Sint32 line)
{
    MaybeFlipAnimationTransition();
    SetAnimSpeed(AnimationFrameUnit);
    RunAnim(x, y, z, zz);
}

/**
 * Clears the buffered tap-turn state.
 */
void CBruce::ResetTrickBuffers()
{
    mTapTurn = 0;
}


/** Speed below which a bail is the slow one. */
enum { SlowBailSpeed = 45 * ONE };













/**
 * Reset trick/physics state for a bail, pick the bail script, and trigger it.
 *
 * @param BailNumber  Index in GBailsList. At low speed the default script
 *                    is replaced with the slow bail.
 * @param LimitBailVel  Whether the bail path limits the skater's velocity.
 */
void CBruce::Bail(Sint32 BailNumber, ELimitBailVel LimitBailVel)
{
    mLimitBailVel = LimitBailVel;
    mFlipAngle = 0;
    ++mBails;
    mpRailTrickQueued = 0;
    mTricksQueued = 0;
    mDontStickRail = 0;
    mOnRail = 0;

    mpJumpTrick = 0;
    mpOffTrick = 0;
    mBailNumber = DefaultBailScript;
    mTrickGravity = DefaultTrickGravity;


    mCess = 0;
    mManual = 0;
    mDoingAScript = 0;

    Trick_Bail();
    mHeadHit = 0;
    mInBail = 1;
    mJumpPending = 0;
    mJumpStrength = 0;
    ResetTrickBuffers();
    mDoingATrick = 0;
    mStickToRail = 0;
    StateTransition(PHYSICS_IN_AIR, __LINE__);


    if (BailNumber == DefaultBailScript)
    {
        Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

        if (Speed < SlowBailSpeed)
        {
            BailNumber = SlowBailScript;
        }
    }

    Sint32 Offset = GBailsList[BailNumber];

    TriggerTrick(GTricks + Offset / 2);
    UpdateScript();
    mDoingATrick = 0;
    return;



























    // This never runs: the script of the bail chooses the animation. A best
    // guess at what is left of an older way to bail.
    Debug_RunAnim2(SKATER_ANIM_FACESMASH, 0, 29, __LINE__);
}


















/** The skater goes along a rail while the dot of its direction with his side is less than this, or 0.7. */
enum { RAIL_TOLERANCE = 2867 };

/** Frames that another rail takes off the grind timer, and that the same one adds to it. */
enum { NewRailTime = 30, SameRailTime = 40 };

/** Added to a direction that is tapped twice, for the table of the grinds. */
enum { DoubleTapped = 8 };

/** Distance on a rail for which the grind scores again. */
enum { GrindScoreDistance = 30 };

/**
 * Speed that a standing skater gets on a rail, the speed up to which he is pushed, the push
 * down a slope, and the speed below which he bails.
 */
enum { GrindStartSpeed = 1000, GrindPushLimit = 60000, GrindSlopePush = 2000, GrindStallSpeed = 7000 };




















/**
 * Flatten a vector onto a plane by subtracting its component along the plane's
 * unit normal.  The result is not rescaled, so the vector loses length.
 *
 * @param V  Vector projected in place.
 * @param Normal  Plane normal.
 */
void ProjectCVectorToPlane(CVector *V, SVECTOR Normal)
{
    Sint32 dot;
    CVector N;




    COPYVEC(N, Normal);
    dot = Mips_CVecDotProd(V, &N);
    V->vx -= Mips_FixMul(dot, Normal.vx);
    V->vy -= Mips_FixMul(dot, Normal.vy);
    V->vz -= Mips_FixMul(dot, Normal.vz);
}

/** How far below the skater UberFrig looks for ground. */
enum { GroundSearchDepth = 8000 * ONE };



/**
 * Projects a vector onto a plane while preserving its original magnitude.
 *
 * @param InVector Source vector.
 * @param Normal Plane normal.
 * @param OutVector Receives the projected, rescaled vector.
 */
void CVectorRotateToPlane(CVector *InVector, SVECTOR *Normal, CVector *OutVector)
{


    Sint32 OldMag = FIXED_SQRT(Mips_CVecDotProd(InVector, InVector));

    *OutVector = *InVector;







    ProjectCVectorToPlane(OutVector, *Normal);








    Sint32 NewMag = FIXED_SQRT(Mips_CVecDotProd(OutVector, OutVector));
    OldMag >>= 8;
    NewMag >>= 8;
    *OutVector = (*OutVector * OldMag) / NewMag;
}

/**
 * Probe for ground below a skater unless the skater is on a rail.
 * A hit on the first vertical probe from `Pos` applies that face's dynamic
 * lighting. The second probe places the skater above the hit point. The
 * third and fourth probes retry from the safe X and then the safe Z
 * coordinate.  If all four miss, the skater returns to the safe position and
 * its X and Z velocity are recomputed from the Z velocity.
 *
 * @param pSkater  Skater to reposition.
 * @param Pos  Position to probe from.
 * @param text  Where the check was made. Not used.
 */
void UberFrig(CBruce *pSkater, CVector Pos, char *text)
{
    // The game holds this text but never prints it. That it belongs here is a best guess.
    const char *collisionFormat = "%d: Collision (%d,%d,%d)\n";

    if (pSkater->mOnRail != 0)
        return;

    SLineInfo LInfo;

    // First look for ground below the proposed position.
    COPYVEC(LInfo.StartCoords, Pos);
    LInfo.EndCoords = LInfo.StartCoords;
    LInfo.EndCoords.vy += GroundSearchDepth;
    M3dColij_InitLineInfo(&LInfo);
    M3dZone_LineToItem(&LInfo, 1);
    if (LInfo.pItem != 0)
    {
        pSkater->CalculateDynamicLighting(LInfo.pFace, LInfo.pItem);
    }
    else
    {
        Sint32 OldX;
        Sint32 OldOldX;

        // Retry from above the position, leaving clearance over a hit.
        enum { RecoverySearchHeight = 300 * ONE, RecoveryProbeLength = 400 * ONE };
        COPYVEC(LInfo.StartCoords, Pos);
        LInfo.StartCoords.vy -= RecoverySearchHeight;
        LInfo.EndCoords = LInfo.StartCoords;
        LInfo.EndCoords.vy += RecoveryProbeLength;
        M3dColij_InitLineInfo(&LInfo);
        M3dZone_LineToItem(&LInfo, 1);
        if (LInfo.pItem != 0)
        {
            COPYVEC(pSkater->mPos, LInfo.Position);
            pSkater->mPos.vy -= GROUND_OFFSET * ONE;
            pSkater->mOldPos = pSkater->mPos;

            return;
        }

        // Try the safe X coordinate while keeping the current Z.
        OldX = pSkater->mPos.vx;
        OldOldX = pSkater->mOldPos.vx;


        pSkater->mPos.vx = pSkater->mSafePos.vx;
        pSkater->mOldPos.vx = pSkater->mSafePos.vx;

        COPYVEC(LInfo.StartCoords, pSkater->mPos);
        LInfo.EndCoords = LInfo.StartCoords;
        LInfo.EndCoords.vy += RecoveryProbeLength;
        M3dColij_InitLineInfo(&LInfo);
        M3dZone_LineToItem(&LInfo, 1);
        if (LInfo.pItem != 0)
            return;









        // Try the safe Z coordinate with the original X coordinate.
        pSkater->mPos.vx = OldX;
        pSkater->mOldPos.vx = OldOldX;
        pSkater->mPos.vz = pSkater->mSafePos.vz;
        pSkater->mOldPos.vz = pSkater->mSafePos.vz;


        COPYVEC(LInfo.StartCoords, pSkater->mPos);
        LInfo.EndCoords = LInfo.StartCoords;
        LInfo.EndCoords.vy += RecoveryProbeLength;
        M3dColij_InitLineInfo(&LInfo);
        M3dZone_LineToItem(&LInfo, 1);
        if (LInfo.pItem != 0)
            return;



        // With no ground under either axis, restore the entire safe position.
        pSkater->mPos = pSkater->mSafePos;
        pSkater->mOldPos = pSkater->mPos;

        pSkater->mVel.vx = -pSkater->mVel.vz / 2;
        pSkater->mVel.vz = pSkater->mVel.vx / 2; // The new vx, not the old one: a mistake of the original.
    }
}

/**
 * Report the current trick score for the skater's last contact item.
 * TrickOb_TrickedOnItem returns without using the report.
 */
void CBruce::FrigDarkenObject()
{
    if (mLastSItem && mLastPSX)
    {
        Sint32 Score = mPanelData.TotalScore();
        if (Score > 0)
            TrickOb_TrickedOnItem(mLastSItem, this, Score);
    }
}

/**
 * Record the trick object attached to the rail the skater has just reached.
 * The function returns at once. The code after the return is a best guess; it
 * expects every rail start to carry two links, and some rails have only one.
 */
void CBruce::TrickObRail()
{
    return;

    if (*OffsetList[mCurrentRailStart] == RAILDEF)
    {
        Uint16 *pLinks = Trig_GetLinksPointer(mCurrentRailStart);
        Sint16 *pTrickOb;

        // Either link can lead to the trick object. The other is the next rail.
        Sint16 *pNode = OffsetList[pLinks[1]];
        if (*pNode == GOALOB || *pNode == TRICKOB)
        {
            pTrickOb = pNode;
        }
        else
        {
            pNode = OffsetList[pLinks[2]];
            if (*pNode == GOALOB || *pNode == TRICKOB)
                pTrickOb = pNode;
        }

        // The word-aligned model checksum follows the links.
        pTrickOb += pTrickOb[1] + NodeHeaderWords;
        if ((Uint32)pTrickOb & (sizeof(Uint32) - 1))
            pTrickOb++;
        Uint32 Checksum = *pTrickOb;

        // Score the previous contact before replacing it.
        FrigDarkenObject();
        mLastSItem = Spool_FindEnviroItem(Checksum);
        mLastPSX = PSXRegion[mLastSItem->Region].pPSX;
        if (GGame == GAME_CAREER)
            TrickOb_TrickedOnItem(mLastSItem, this, -1);
    }
}

/** A planted trick still held on landing can trigger a bail. */
enum { BailIfSquareHeld = 1 << 13, BailIfCircleHeld = 1 << 14 };

/** Balance points of a skater. */
#define BALANCE_STAT(skater) SKATER_STAT(skater, Balance, balance)

/** Steering step of grinds and manuals. */
enum { BalanceStep = 20 };




/** Minimum dot product of adjacent unit directions for a continuous grind. */
enum { RAIL_CORNER_COSINE = 2633 };

/** Frames in which a queued rail trick can still start. */
enum { RAIL_SPECIAL_TIME = 30 };

/** Two taps of a direction within this many frames choose another grind. */
enum { RailTapFrames = 60 };



/**
 * Starts a handplant on the rail the skater has reached.  If he has not taken
 * off and cannot, he just stops sticking to the rail.  Otherwise it awards the
 * Handplant trick, starts the animation at frame 8, enters
 * PHYSICS_IN_HANDPLANT, plays the sound, places him at the rail
 * point, stops him re-sticking to this rail, and reverses his vertical velocity
 * with the horizontal velocity cleared.
 */
void CBruce::StartHandPlant()
{
    mHandPlantTweaked = 0;
    if (mTrickTookOff == 0)
    {
        Trick_TakeOff();
        if (mTrickTookOff == 0)
        {
            mStickToRail = 0;
            return;
        }
    }

    Trick_Trick("Handplant", 1000, SpinLocked);
    Debug_RunAnim1(SKATER_ANIM_HANDPLANT, 8, __LINE__);
    mDoingWhatTrick |= BailIfCircleHeld;
    StateTransition(PHYSICS_IN_HANDPLANT, __LINE__);
    SFX_PlayX(SND_BODYSMACK, NormalSoundVolume / 2, 0);

    mPos = mRailPos;
    // Only 30/4096 of a unit, where 30 units were meant: a mistake of the original.
    mPos.vy -= 30;

    TrickObRail();

    mDontStickRail = mCurrentRailStart;
    mVel.vx = 0;
    mVel.vy = -mVel.vy;
    mVel.vz = 0;

}

/**
 * Put the skater onto the pending rail contact and start a grind.  Snaps him
 * just above the rail, updates the grind timer and balance lean, plays the
 * rail material's grind sound, enters PHYSICS_ON_RAIL and adds a speed boost
 * along the rail.  The grind trick is a rail trick queued in the last 30
 * frames if there is one, otherwise one picked from the side of the rail,
 * stance, approach angle and the held or double-tapped direction.
 */
void CBruce::StartGrind()
{
    mGrindReleasedLR = 0;
    mPos = mRailPos;
    mPos.vy -= RAIL_OFFSET;
    mStickToRail = 0;
    mOnRail = 1;
    mGrindPos = mPos;
    mGrindStartPos = mPos;

    /* Another rail clears the pull to one side and takes 30 frames off the
       timer, down to zero. The same rail again adds 40 frames. */
    if (mCurrentRailStart != mLastRailStart)
    {
        mGrindTime -= NewRailTime;
        if (mGrindTime < 0)
            mGrindTime = 0;
        mLastRailStart = mCurrentRailStart;
        mGrindLeanDir = 0;
    }
    else
    {
        mGrindTime += SameRailTime;
    }
    /* A best guess. The game keeps traces of a choice between two values that
       depend on balance, made by the direction of the lean and never used.
       MaybeManual gives a manual such a least lean. */
    Sint32 leastLean;
    if (mGrindLeanDir > 0)
        leastLean = BALANCE_STAT(this) * 30;
    else
        leastLean = -(BALANCE_STAT(this) * 30);
    // Balance damps the lean and time spent grinding adds to it.
    mGrindLeanDir = mGrindLeanDir * (100 - BALANCE_STAT(this) * 15) / 100 * (mGrindTime + 60) / 80;
    mNumGrinds++;
    switch (mRailType)
    {
    case 0:
        if (mRailSparks != 0)
            SFX_PlayX(SND_LAND, NormalSoundVolume, 0);
        else
            SFX_PlayX(SND_LAND, NormalSoundVolume, 0);
        break;
    case 1:
        if (mRailSparks != 0)
            SFX_PlayX(SND_GRINDON_METAL, NormalSoundVolume, 0);
        else
            SFX_PlayX(SND_SLIDEON_METAL, NormalSoundVolume, 0);
        break;
    case 2:
        if (mRailSparks != 0)
            SFX_PlayX(SND_GRINDON_WOOD, NormalSoundVolume, 0);
        else
            SFX_PlayX(SND_GRINDON_WOOD, NormalSoundVolume, 0);
        break;
    case 3:
        if (mRailSparks != 0)
            SFX_PlayX(SND_GRINDON_COPING, NormalSoundVolume, 0);
        else
            SFX_PlayX(SND_SLIDEON_COPING, NormalSoundVolume, 0);
        break;
    }
    StateTransition(PHYSICS_ON_RAIL, __LINE__);
    mDoingATrick = 1;
    mComboCounter++;

    mRails++;


    TrickObRail();

    /* The approach from the last ground position to the rail, flattened and
       turned a quarter turn; its dot with the rail direction tells which side
       of the rail the skater came from. */
    CVector mSideVel = mRailPos - mLastGroundPos;
    mSideVel.vy = 0;
    Sint32 temp = mSideVel.vx;
    mSideVel.vx = mSideVel.vz;
    mSideVel.vz = -temp;




    Sint32 FrontDot = Mips_CVecDotProd(&mRailDir, &mFront);
    Sint32 RightDot = Mips_CVecDotProd(&mRailDir, &mRight);
    Sint32 VelDot = Mips_CVecDotProd(&mRailDir, &mSideVel);



    if (mDontStickRail != mCurrentRailStart)
    {



        mRail_RightOfRail = 0;
        mRail_FrontSide = 0;

        if (VelDot > 0)
            mRail_RightOfRail = 1;
        mRail_SkaterFlipped = 0;

        if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
            mRail_SkaterFlipped = 1;


        if (mRail_RightOfRail != mRail_SkaterFlipped)
            mRail_FrontSide = 1;
    }



















    mRail_Backwards = 0;
    mRail_Parallel = 0;
    if (Abs(RightDot) < RAIL_TOLERANCE)
    {
        mRail_Parallel = 1;
        if (FrontDot > 0)
            mRail_Backwards = 1;
    }
    else
    {



        if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
            RightDot = -RightDot;



        if (RightDot < 0)
            mRail_Backwards = 1;
    }





    mDontStickRail = mCurrentRailStart;

    /* Scan the last 60 frames for two presses of the held cardinal direction.
       Other buttons may be pressed between the two taps. */

    Sint32 Direction = GetDirection();




    if (Direction >= PAD_U && Direction <= PAD_R)
    {
        Sint32 LastEvent = mEventQueuePos - 1;
        Sint32 FoundFirst = 0;
        if (LastEvent < 0)
            LastEvent = MAX_EVENT - 1;


        Sint32 Event = GetPreviousPressedEvent(LastEvent, 0, RailTapFrames, LastEvent);
        while (Event >= 0)
        {
            if (mEventQueue[Event].Button == Direction)
            {

                if (FoundFirst)
                {
                    Direction += DoubleTapped;
                    break;
                }
                FoundFirst = 1;
            }



            Event = GetPreviousPressedEvent(Event, 1, RailTapFrames, LastEvent);
        }
    }

    mRail_BadLedge = 0;
    if (mRail_LedgeType != RAIL_LEDGE_NONE)
    {
        mRail_BadLedge = (mRail_LedgeType >> 1) ^ mRail_RightOfRail
            ^ ((mRail_Direction + 1) >> 1);
    }



    Sint32 RailTrick =
        mRail_RightOfRail
        + mRail_Parallel * 2
        + mRail_Backwards * 4
        + mRail_SkaterFlipped * 8
        + Direction * 16;
    CVector Vel = mRailDir;

    Vel *= SKATER_STAT(this, Speed, speed) + 5;
    mVel += Vel;
    mRailFlip = 1;
    mRailSparks = 0;

    if (mpRailTrickQueued && XFrames - mRailTrickTime < RAIL_SPECIAL_TIME)
    {
        TriggerTrick(mpRailTrickQueued);
        mpRailTrickQueued = 0;
    }
    else
    {
        TriggerTrick(RailTrick);
    }
    UpdateScript();
}

/**
 * He can only plant a hand when his up axis, the surface's normal and his right axis point up
 * or down less than this.
 */
enum { HandPlantUpLimit = 3000, HandPlantNormalLimit = 1500, HandPlantTiltLimit = 1500 };

/** Allow the same unfinished rotation on a rail or on the ground. */
enum { BACKFLIP_SLACK = 300 };

/**
 * Decides whether the skater takes the rail he has reached.  Counts down the
 * same-rail and don't-stick timers, and lets go of the rail unless Triangle is
 * held and he is not bailing, falling on an invisible face, rail-inhibited or
 * already on a rail.  A trick that cannot yet end, or an unfinished flip,
 * bails him unless the animation is within the rail slack of its target frame.
 * Moving upward facing straight up a near-vertical surface (up, right and
 * surface normal all near horizontal) with Up held starts a handplant;
 * otherwise, once he has taken off, a grind.
 */
void CBruce::HandleStickToRail()
{

    if (mPad->Triangle.Pressed == 0)
        mJumpInhibit = 0;



    if (mSameRailTimer != 0)
        --mSameRailTimer;



    if (mDontStickTimer > 0)
    {


        --mDontStickTimer;
        mOnRail = 0;
        mStickToRail = 0;
        return;
    }





    if (!mPad->Triangle.Pressed || mInBail ||
        (mPhysicsState == PHYSICS_ON_INVISIBLE && mVel.vy > 0) ||
        mRailInhibit)
    {
        mStickToRail = 0;
        return;
    }



    if (mStickToRail == 0)
        return;


    if (mOnRail != 0)
    {
        mStickToRail = 0;
        return;
    }
    mDontStickTimer = 0;



    if (mPhysicsState == PHYSICS_ON_GROUND)
    {
        mNum180Spins = 0;
        mTallyAngles = 0;
    }


    Sint32 Bailing = 0;
    if (mFlipNum != 0)
    {




        if (mFlipSpeed > 0)
        {
            if ((mFlipAngle & AngleMask) < FullTurn - BACKFLIP_SLACK)
                Bailing = 1;
        }
        else if ((mFlipAngle & AngleMask) > BACKFLIP_SLACK)
        {
            Bailing = 1;
        }
    }



    if ((mDoingATrick != 0 && mCanStartNextTrick == 0) || Bailing)
    {
        Sint32 bail = 1;





        if (mRailSlack != 0)
        {
            if (mAnimDir == 1)
            {
                if (mFrame >= mTargetFrame - mRailSlack)
                    bail = 0;
            }
            else if (mFrame <= mTargetFrame + mRailSlack)
            {
                bail = 0;
            }
        }
        if (bail)
        {



            Bail(mRailBailNumber, DO_LIMIT);
            ++mTrickBails;
            mRailBailNumber = DefaultBailScript;
            return;
        }
    }




    if (mDoingATrick != 0)
        mTrickAwarded = 1;














    if (mVel.vy < 0 && Abs(mUp.vy) < HandPlantUpLimit &&
        Abs(mNormal.vy) < HandPlantNormalLimit && Abs(mRight.vy) < HandPlantTiltLimit &&
        mPad->Up.Pressed)
    {

        StartHandPlant();
        return;
    }




    if (mTrickTookOff == 0)
    {
        mStickToRail = 0;
        return;
    }



    StartGrind();

}

/**
 * Bails the skater on landing for a plant still held with Square or Circle,
 * a trick script that cannot yet end, or a flip more than 300 angle units
 * short of complete. Uses the trick's bail number and counts the bail.
 *
 * @param line  Source line of the call, for debugging; not used.
 */
void CBruce::HandleBailOnLanding(Sint32 line)
{
    if (mInBail != 0)
        return;

    if (mDoingATrick || mFlipNum)
    {
        Sint32 Bailing = 0;
        Bailing |= (mDoingWhatTrick & BailIfSquareHeld) && mPad->Square.Pressed;
        Bailing |= (mDoingWhatTrick & BailIfCircleHeld) && mPad->Circle.Pressed;
        Bailing |= (mCanStartNextTrick == 0);

        if (mFlipNum != 0)
        {




            if (mFlipSpeed > 0)
            {
                if ((mFlipAngle & AngleMask) < FullTurn - BACKFLIP_SLACK)
                    Bailing = 1;
            }
            else if ((mFlipAngle & AngleMask) > BACKFLIP_SLACK)
            {
                Bailing = 1;
            }
        }

        if (Bailing)
        {

            Bail(mBailNumber, DO_LIMIT);
            mBailNumber = DefaultBailScript;
            mTrickBails++;
        }
    }

}

/**
 * Projects the skater's velocity and heading into the landing plane, records
 * landing quality, and chooses the lateral bail direction when nearly sideways.
 * Nothing is rated when the in-plane speed is low.
 *
 * @param Normal  Surface normal used to resolve the perpendicular bail.
 */
void CBruce::HandleBailPerpendicular(SVECTOR Normal)
{
    enum {
        PERFECT_COSINE = 4034,
        SLOPPY_COSINE = 2896,
        PERPENDICULAR_BAIL_COSINE = 1638
    };
    CVector InplaneVel;
    Sint32 Speed;
    Sint32 Dot;

    mPerfectLanding = 0;
    mSloppyLanding = 0;

    InplaneVel = mVel;
    ProjectCVectorToPlane(&InplaneVel, Normal);

    Speed = FIXED_SQRT(Mips_CVecDotProd(&InplaneVel, &InplaneVel));
    if (Speed > 30 * ONE)
    {
        CVector PlaneUnitVector;

        PlaneUnitVector = InplaneVel;
        M3dUtils_NormaliseVector(&PlaneUnitVector);

        CVector InplaneFront = mFront;
        ProjectCVectorToPlane(&InplaneFront, Normal);
        M3dUtils_NormaliseVector(&InplaneFront);

        // A backwards landing counts as aligned, too.
        Dot = Mips_CVecDotProd(&PlaneUnitVector, &InplaneFront);


        if (Abs(Dot) >= PERFECT_COSINE)
            mPerfectLanding = 1;



        if (Abs(Dot) < SLOPPY_COSINE)
            mSloppyLanding = 1;









        if (Abs(Dot) < PERPENDICULAR_BAIL_COSINE)
        {
            Sint32 RightDot;
            VECTOR v;
            CVector vv;

            FlipToVelocity();






            RightDot = Mips_CVecDotProd(&InplaneVel, &mRight);






            vv = mOldPos - mOldPos2;
            COPYVEC(v, vv);



            if (Abs(vv.vx) + Abs(vv.vy) + Abs(vv.vz) > 8 * ONE)
                setVector(&v, vv.vx >> 4, vv.vy >> 4, vv.vz >> 4);




            VectorNormal(&v, &v);

            setVector(&mFront, -v.vx, -v.vy, -v.vz);

            COPYVEC(mUp, Normal);

            gte_ldopv1(&mFront);
            gte_ldopv2(&mUp);
            gte_op12();
            gte_stlvnl(&mRight);
            gte_ldopv1(&mUp);
            gte_ldopv2(&mRight);
            gte_op12();
            gte_stlvnl(&mFront);

            RotMatrixFromFRUVectors();




            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
                RightDot = -RightDot;









            if (RightDot <= 0)
                Bail(HeadBailScript, DO_LIMIT);
            else
                Bail(DefaultBailScript, DO_LIMIT);

            mPerpendicularBails++;
        }
    }
}

/**
 * Start a trick script: mark a trick and script as running at normal animation
 * speed, clear the script's return, off and jump cursors, bail numbers and rail
 * slack, and set the default trick points and name.
 *
 * @param pTrick  Trick script to run.
 */
void CBruce::TriggerTrick(Sint16 *pTrick)
{
    mDoingATrick = 1;
    mCanStartNextTrick = 0;
    mpReturn = 0;
    mDoingAScript = 1;
    mpOffTrick = 0;
    mpJumpTrick = 0;
    mpTrick = pTrick;
    mRailBailNumber = DefaultBailScript;
    mBailNumber = DefaultBailScript;
    mRailSlack = 0;
    SetAnimSpeed(AnimationFrameUnit);

    mTrickPoints = 123;
    mpTrickName = "Trick";
}

/** Writable extra-animation cursor. */
Sint16 *pExtraAnim = 0;

/**
 * Starts a grind trick by converting the signed byte offset in GGrindTricksList
 * to an index into the script words in GTricks.
 *
 * @param Trick  Index into the grind-trick table.
 */
void CBruce::TriggerTrick(Sint32 Trick)
{
    Sint32 Offset = GGrindTricksList[Trick];
    TriggerTrick(GTricks + Offset / 2);
}

/**
 * Log a change in one button's state.  When the state differs from the one
 * last recorded, it is stored and an event (button, state, frame time) is
 * appended to the 32-entry circular button-event queue.
 *
 * @param Button  Event button number: 1-8 for the directions, 9 Circle,
 *                10 Square, 11 X, 12 Triangle, 14 L2, 16 R2.
 * @param Pressed  1 while the button is held, 0 when released.
 */
void CBruce::ButtonRecord(Uint8 Button, Uint8 Pressed)
{



    if (mCurrentButtonState[Button] == Pressed)
        return;


    mCurrentButtonState[Button] = Pressed;





    mEventQueue[mEventQueuePos].Button = Button;
    mEventQueue[mEventQueuePos].Pressed = Pressed;
    mEventQueue[mEventQueuePos].Time = XFrames;




    if (++mEventQueuePos == MAX_EVENT)
        mEventQueuePos = 0;
}




































































/**
 * Walk backward through button history and clear the most recent matching event.
 *
 * @param Button  Event button number to find.
 * @param Pressed  Recorded state to match: 1 for a press, 0 for a release.
 */
void CBruce::ButtonRemoveLast(Uint8 Button, Uint8 Pressed)
{


    Sint32 Event = mEventQueuePos - 1;
    if (Event < 0)
        Event = MAX_EVENT - 1;
    while (Event != mEventQueuePos)
    {
        if (mEventQueue[Event].Button == Button && mEventQueue[Event].Pressed == Pressed)
        {
            mEventQueue[Event].Button = 0;

            return;
        }
        Event--;
        if (Event < 0)
            Event = MAX_EVENT - 1;
    }
}




/**
 * Read the direction the player is pushing, combining the D-pad with the
 * analog stick (dead zone of 40).  Returns 0 for none, 1-4 for up, down, left
 * and right, and 5-8 for up-left, up-right, down-left and down-right.
 *
 * @return The direction number, 0-8 as above.
 */
Sint32 CBruce::GetDirection()
{
    // The four low bits represent up, down, left and right respectively.
    static Sint32 DirectionMap[16] = {
        0, PAD_U, PAD_D, PAD_D,
        PAD_L, PAD_UL, PAD_DL, PAD_DL,
        PAD_R, PAD_UR, PAD_DR, PAD_DR,
        PAD_R, PAD_UR, PAD_DR, PAD_DR,
    };

    Sint32 Direction = mPad->Up.Pressed + mPad->Down.Pressed * 2 + mPad->Left.Pressed * 4 +
                    mPad->Right.Pressed * 8;
    if (mAY < -ANALOGTRICKZONE)
        Direction |= 1;
    if (mAY > ANALOGTRICKZONE)
        Direction |= 2;
    if (mAX < -ANALOGTRICKZONE)
        Direction |= 4;
    if (mAX > ANALOGTRICKZONE)
        Direction |= 8;






    return DirectionMap[Direction];
}

/**
 * Record this frame's input in the button-event queue.  The current direction
 * is logged as one of eight exclusive direction buttons (1-8), followed by
 * Circle (9), Square (10), X (11), Triangle (12), L2 (14) and R2 (16).
 */
void CBruce::UpdateButtons()
{
    Sint32 Direction = GetDirection();
    ButtonRecord(PAD_U, Direction == PAD_U);
    ButtonRecord(PAD_D, Direction == PAD_D);
    ButtonRecord(PAD_L, Direction == PAD_L);
    ButtonRecord(PAD_R, Direction == PAD_R);
    ButtonRecord(PAD_UL, Direction == PAD_UL);
    ButtonRecord(PAD_UR, Direction == PAD_UR);
    ButtonRecord(PAD_DL, Direction == PAD_DL);
    ButtonRecord(PAD_DR, Direction == PAD_DR);

    ButtonRecord(PAD_GRAB, mPad->Circle.Pressed);
    ButtonRecord(PAD_KICK, mPad->Square.Pressed);
    ButtonRecord(PAD_JUMP, mPad->X.Pressed);
    ButtonRecord(PAD_GRIND, mPad->Triangle.Pressed);
    ButtonRecord(PAD_L2, mPad->LeftTwo.Pressed);
    ButtonRecord(PAD_R2, mPad->RightTwo.Pressed);
}

/**
 * Adds a trick request to the skater's ten-entry pending trick queue, ignoring
 * it when the queue is full.  A Triangle trick is instead kept as the pending
 * rail trick.
 *
 * @param pTrick Trick script to queue.
 * @param Button Event button number that completed the trick (an ETrickButton).
 * @param EventTime Time of the triggering button event.
 */
void CBruce::QueueTrick(Sint16 *pTrick, Sint32 Button, Sint32 EventTime)
{
    if (mTricksQueued == MAX_TRICKS_QUEUED)
        return;
    if (Button == PAD_GRIND)
    {
        mpRailTrickQueued = pTrick;
        mRailTrickTime = EventTime;
    }
    else
    {
        Sint32 Head = (mTrickQueueTail + mTricksQueued) % MAX_TRICKS_QUEUED;
        mTrickQueue[Head].pTrick = pTrick;
        mTrickQueue[Head].Time = XFrames;
        mTrickQueue[Head].EventTime = EventTime;
        mTrickQueue[Head].Button = Button;
        mTricksQueued++;
    }
}

/**
 * Takes the oldest trick off the queue once the skater is free to start one.
 * Nothing happens during a trick or bail; outside the air and invisible faces
 * the queue is emptied.  The oldest entry is started only if it was queued
 * less than MAX_TRICK_QUEUE_TIME ago.
 */
void CBruce::UpdateQueue()
{
    if (mDoingATrick || mInBail || mTricksQueued == 0)
        return;

    if (mPhysicsState != PHYSICS_IN_AIR && mPhysicsState != PHYSICS_ON_INVISIBLE)
    {
        mTricksQueued = 0;
        return;
    }

    if (XFrames - mTrickQueue[mTrickQueueTail].Time < MAX_TRICK_QUEUE_TIME)
    {
        mActionButton = mTrickQueue[mTrickQueueTail].Button;
        mActionButtonEventTime = mTrickQueue[mTrickQueueTail].EventTime;
        TriggerTrick(mTrickQueue[mTrickQueueTail].pTrick);
    }
    mTrickQueueTail = (mTrickQueueTail + 1) % MAX_TRICKS_QUEUED;
    mTricksQueued--;
}

/**
 * Reports whether the button that started the current trick is still held,
 * that is, whether the event queue has no release of it after the triggering
 * press.
 *
 * @return 0 if the action event was released after its trigger time; otherwise 1.
 */
Sint32 CBruce::ActionButtonHeld()
{
    Sint32 Event = mEventQueuePos - 1;
    if (Event < 0)
        Event = MAX_EVENT - 1;
    while (Event != mEventQueuePos)
    {
        if (mEventQueue[Event].Button == mActionButton && !mEventQueue[Event].Pressed &&
            mEventQueue[Event].Time > mActionButtonEventTime)
        {
            return 0;
        }
        Event--;
        if (Event < 0)
            Event = MAX_EVENT - 1;
    }
    return 1;
}

/**
 * Finds the previous pressed event within a requested time window.
 *
 * @param Event Event queue position from which to start searching.
 * @param Skip Number of recent events to skip.
 * @param Time Maximum age of a matching event.
 * @param Top Queue position at which to stop searching.
 * @return The matching queue position, or NoEvent if none is found.
 */
Sint32 CBruce::GetPreviousPressedEvent(Sint32 Event, Sint32 Skip, Sint32 Time, Sint32 Top)
{
    Event -= Skip;
    if (Event < 0)
        Event += MAX_EVENT;
    for (;;)
    {
        if (mEventQueue[Event].Button)
        {
            if (Time < XFrames - mEventQueue[Event].Time)
                return NoEvent;
            if (mEventQueue[Event].Pressed)
                return Event;
        }
        Event--;
        if (Event < 0)
            Event = MAX_EVENT - 1;
        if (Event == Top)
            return NoEvent;
    }
}

/** The timing word packs a special-trick flag above a 12-bit input window. */
enum { TrickNeedsMagic = 1 << 15, TrickTimeMask = (1 << 12) - 1 };

/**
 * Match the recent button-event history against the current skater's trick
 * key table and queue the tricks whose button sequences are complete.  Only
 * runs in the air, on an invisible face or in stick-to air, and not while
 * bailing; special tricks also need magic time.
 */
void CBruce::MaybeTriggerTrick()
{
    if (mInBail)
        return;

    Sint16 *pKeys = TrickTable(GTricksKeys[mSkaterType]);
    if (mPhysicsState >= PHYSICS_IN_AIR && mPhysicsState <= PHYSICS_IN_AIR_STICK_TO)
    {
        while (*pKeys != 0)
        {
            Sint16 NumButtons = *pKeys++;
            pKeys += NumButtons;
            Sint16 *pTrick = TrickTable(*pKeys++);
            Sint16 Time = *pKeys++;
            Sint32 Special = Time & TrickNeedsMagic;
            Time &= TrickTimeMask;
            Sint16 *pKey = pKeys - 5;
            Sint16 ActionButton = pKeys[-3];
            Sint16 Button1 = pKeys[-4];
            Sint32 LastEvent = mEventQueuePos - 1;
            if (LastEvent < 0)
                LastEvent = MAX_EVENT - 1;

            if (Special && !mMagicTime)
                continue;

            Uint32 ActionButtonEventTime;
            if (NumButtons == 2 && Button1 >= PAD_U && Button1 <= PAD_DR)
            {
                Sint32 Event2;
                Sint32 Direction;
                Sint32 Event1 = GetPreviousPressedEvent(LastEvent, 0, Time, LastEvent);
                if (Event1 == NoEvent)
                    continue;
                Event2 = GetPreviousPressedEvent(Event1, 1, Time, LastEvent);
                Direction = GetDirection();
                if (Direction == 0 && Event2 == NoEvent)
                    continue;

                if (Event2 != NoEvent)
                {
                    if (mEventQueue[Event1].Button == Button1 &&
                        mEventQueue[Event2].Button == ActionButton)
                    {
                        ActionButtonEventTime = mEventQueue[Event2].Time;
                        ButtonRemoveLast(Button1, 1);
                    }
                    else if (mEventQueue[Event2].Button == Button1 &&
                             mEventQueue[Event1].Button == ActionButton)
                    {
                        ButtonRemoveLast(Button1, 1);
                        ActionButtonEventTime = mEventQueue[Event1].Time;
                    }
                    else if (Direction == Button1)
                    {
                        if (mEventQueue[Event1].Button == ActionButton)
                            ActionButtonEventTime = mEventQueue[Event1].Time;
                        else if (mEventQueue[Event2].Button == ActionButton)
                            ActionButtonEventTime = mEventQueue[Event2].Time;
                        else
                            continue;
                    }
                    else
                    {
                        continue;
                    }
                }
                else
                {
                    if (Direction != Button1 || mEventQueue[Event1].Button != ActionButton)
                        continue;
                    ActionButtonEventTime = mEventQueue[Event1].Time;
                }

                ButtonRemoveLast(ActionButton, 1);
                QueueTrick(pTrick, ActionButton, ActionButtonEventTime);
            }
            else
            {
                Sint32 Event1 = GetPreviousPressedEvent(LastEvent, 0, Time, LastEvent);
                if (Event1 == NoEvent)
                    return;
                Sint32 Event2 = GetPreviousPressedEvent(Event1, 1, Time, LastEvent);
                if (Event2 == NoEvent)
                    continue;

                Sint32 OtherButton[MAXOTHERBUTTONS];
                Sint32 OtherButtonIndex = 0;
                if ((mEventQueue[Event1].Button == Button1 &&
                     mEventQueue[Event2].Button == ActionButton) ||
                    (mEventQueue[Event2].Button == Button1 &&
                     mEventQueue[Event1].Button == ActionButton))
                {
                    if (mEventQueue[Event1].Button == ActionButton)
                        ActionButtonEventTime = mEventQueue[Event1].Time;
                    else
                        ActionButtonEventTime = mEventQueue[Event2].Time;

                    Sint32 ButtonsLeft = NumButtons - 2;
                    Sint32 EventX = Event2;
                    while (ButtonsLeft != 0)
                    {
                        Sint16 WantButton = *pKey--;
                        EventX = GetPreviousPressedEvent(EventX, 1, Time, LastEvent);
                        if (EventX == NoEvent || mEventQueue[EventX].Button != WantButton)
                            break;
                        if (OtherButtonIndex < MAXOTHERBUTTONS)
                            OtherButton[OtherButtonIndex++] = mEventQueue[EventX].Button;
                        --ButtonsLeft;
                    }

                    if (ButtonsLeft == 0)
                    {
                        ButtonRemoveLast(Button1, 1);
                        ButtonRemoveLast(ActionButton, 1);
                        for (Sint32 i = 0; i < OtherButtonIndex; ++i)
                            ButtonRemoveLast(OtherButton[i], 1);
                        QueueTrick(pTrick, ActionButton, ActionButtonEventTime);
                        return;
                    }
                }
            }
        }
    }
}

/**
 * Turn a frame number from a trick script into a real animation frame.  10001
 * means the current target frame, a non-negative value is an absolute frame,
 * and a negative value counts back from the target frame against the
 * direction of playback.
 *
 * @param Frame  Script frame value: 10001, an absolute frame, or a negative
 *               offset from the target frame.
 * @return The resolved frame, clamped to the active animation.
 */
Sint16 CBruce::GetScriptFrame(Sint32 Frame)
{
    Sint32 NewFrame;

    if (Frame == ScriptTargetFrame)
    {
        return mTargetFrame;
    }
    if (Frame >= 0)
    {
        NewFrame = Frame;
        if (mNumFrames - 1 < Frame)
        {
            NewFrame = mNumFrames - 1;
        }
    }
    else
    {
        if (mAnimDir > 0)
        {
            NewFrame = mTargetFrame + Frame;
            if (NewFrame < 0)
            {
                NewFrame = 0;
            }
        }
        else
        {
            NewFrame = mTargetFrame - Frame;
            if (mNumFrames - 1 < NewFrame)
            {
                NewFrame = mNumFrames - 1;
            }
        }
    }
    return NewFrame;
}

/**
 * Trick script commands. Commands and operands in tricks.bin have 16 bits, and
 * names include a terminating zero. Each command starts on a halfword boundary.
 * The animation scan must skip exactly the operands the skater reads,
 * including the single point value for TRICK_TWEAK.
 */
enum TrickScriptCommand {
    TRICK_NOP = 0x00,
    TRICK_ANIM = 0x01,
    TRICK_PLAY_FORWARDS = 0x02,
    TRICK_REVERSE = 0x03,
    TRICK_EXIT = 0x07,
    TRICK_SKIP_FRAMES = 0x09,
    TRICK_SET_SCORE = 0x0A,
    TRICK_SET_NAME = 0x0B,
    TRICK_DISPLAY = 0x0C,
    TRICK_WAIT_FRAME = 0x0D,
    TRICK_FREEZE = 0x0E,
    TRICK_VELOCITY = 0x0F,
    TRICK_EXTEND_TO = 0x10,
    TRICK_HOLD_TWEAK = 0x11,
    TRICK_GOTO_HELD = 0x12,
    TRICK_PAUSE_ANIM = 0x13,
    TRICK_CONTINUE_ANIM = 0x14,
    TRICK_GOTO = 0x15,
    TRICK_FRAMEDONE = 0x16,
    TRICK_TWEAK = 0x17,
    TRICK_PINGPONG = 0x18,
    TRICK_SETOFF = 0x19,
    TRICK_WAITRAIL = 0x1A,
    TRICK_RAILFLIP = 0x1B,
    TRICK_LOOP = 0x1C,
    TRICK_ANIMSPEED = 0x1D,
    TRICK_BAIL = 0x1E,
    TRICK_DEBUG = 0x1F,
    TRICK_DONE = 0x20,
    TRICK_TURN = 0x21,
    TRICK_MIRROR = 0x22,
    TRICK_GRINDTWEAK = 0x23,
    TRICK_IFPARALLEL = 0x24,
    TRICK_IFBACKWARDS = 0x25,
    TRICK_IFRIGHTOFRAIL = 0x26,
    TRICK_IFFRONTSIDE = 0x27,
    TRICK_GRINDIFFLIPPED = 0x28,
    TRICK_SPARKS = 0x29,
    TRICK_SETJUMP = 0x2A,
    TRICK_ROTATE = 0x2B,
    TRICK_WAITROTATE = 0x2C,
    TRICK_RAILSLACK = 0x2D,
    TRICK_HEAVYFRICTION = 0x2E,
    TRICK_IFINAIR = 0x2F,
    TRICK_BLOODSPLAT = 0x30,
    TRICK_BAILDONE = 0x31,
    TRICK_BOARDON = 0x32,
    TRICK_BOARDOFF = 0x33,
    TRICK_IFBADLEDGE = 0x34,
    TRICK_FLIPAFTER = 0x35,
    TRICK_PLAYSFX = 0x36,
    TRICK_PLAYSFX2 = 0x37,
    TRICK_PLAYSFX3 = 0x38,
    TRICK_RANDOMGOTO = 0x39,
    TRICK_IFSWITCH = 0x3A,
    TRICK_NOSPIN = 0x3B,
    TRICK_CANSPIN = 0x3C,
    TRICK_GOSUB = 0x3D,
    TRICK_RETURN = 0x3E,
    TRICK_SETRAILBAIL = 0x3F,
    TRICK_SETBAIL = 0x40,
    TRICK_IFLEDGE = 0x41,
    TRICK_MOVESIDEWAYS = 0x42,
    TRICK_IFFLIPPED = 0x43,
    TRICK_GRAVITY = 0x44,
    TRICK_VIBRATE = 0x45,
    TRICK_DUST = 0x46,
    TRICK_IFSPEEDGT = 0x47,
    TRICK_IFFRAME = 0x48
};

/**
 * Advance the active skater-animation script until an opcode requests a wait.
 *
 * Script commands update animation frames, velocity, trick state, sounds, and
 * several gameplay flags.  Branch commands store byte offsets into
 * the loaded GTricks image. TRICK_GOSUB saves a single return cursor for
 * TRICK_RETURN.
 */
void CBruce::UpdateScript()
{
    Sint32 Done = 0;

    while (!Done)
    {
        switch (*mpTrick)
        {
        case TRICK_ANIM:
            mpTrick++;
            mAnim = *mpTrick++;
            mFrame = 0;
            break;

        case TRICK_SET_SCORE:
            mpTrick++;
            mTrickPoints = *mpTrick++;
            break;

        case TRICK_SET_NAME:
        {
            mpTrick++;
            mpTrickName = (char *)mpTrick;
            char *pSkip = mpTrickName;
            while (*pSkip)
                pSkip++;
            // Advance past the terminator and align to the next halfword.
            pSkip = (char *)(((Uint32)pSkip + sizeof(Sint16)) & ~1);
            mpTrick = (Sint16 *)pSkip;
            break;
        }

        case TRICK_PLAY_FORWARDS:
            mpTrick++;
            Debug_RunAnim(mAnim, __LINE__);
            break;


        case TRICK_REVERSE:
        {
            mpTrick++;
            Sint32 temp = mStartFrame;
            mAnimFinished = 0;
            mAnimDir = -mAnimDir;
            mStartFrame = mTargetFrame;
            mTargetFrame = temp;




            break;
        }

        case TRICK_SKIP_FRAMES:
        {
            mpTrick++;
            Sint32 Frames = *mpTrick++;
            mFrame += mAnimDir * Frames;

            if (mAnimDir > 0)
            {
                if (mFrame < mStartFrame)
                    mFrame = mStartFrame;
                if (mTargetFrame < mFrame)
                    mFrame = mTargetFrame;
            }
            else
            {
                if (mStartFrame < mFrame)
                    mFrame = mStartFrame;
                if (mFrame < mTargetFrame)
                    mFrame = mTargetFrame;
            }




            break;
        }


        case TRICK_DISPLAY:
            mpTrick++;
            if (mPhysicsState == PHYSICS_ON_RAIL)
                Trick_Trick(mpTrickName, mTrickPoints, SpinLocked);
            else
                Trick_Trick(mpTrickName, mTrickPoints, SpinOpen);
            mTrickAwarded = 1;




            break;

        case TRICK_WAIT_FRAME:
        {
            Sint32 targetFrame = GetScriptFrame(mpTrick[1]);
            if (mFrame * mAnimDir >= targetFrame * mAnimDir
                || mAnimFinished != 0)
            {
                mpTrick += 2;
            }
            else
            {
                Done = 1;
            }
            break;
        }

        case TRICK_EXIT:
            mpTrick++;
            mDoingATrick = 0;
            mDoingAScript = 0;
            mCanStartNextTrick = 1;
            Done = 1;




            break;

        case TRICK_FREEZE:
            mpTrick++;
            mFrozen = *mpTrick++;




            break;

        case TRICK_VELOCITY:
            mpTrick++;
            mVel.vx = *mpTrick++ * ONE;
            mVel.vy = *mpTrick++ * ONE;
            mVel.vz = *mpTrick++ * ONE;




            break;


        case TRICK_EXTEND_TO:
        {
            Sint32 targetFrame = GetScriptFrame(mpTrick[1]);
            if (mFrame * mAnimDir < targetFrame * mAnimDir
                && mAnimFinished == 0
                && ActionButtonHeld() != 0)
            {
                Done = 1;
            }
            else
            {
                mpTrick += 2;
            }
            break;
        }

        case TRICK_TWEAK:
            mpTrick++;
            Trick_HoldTrick(*mpTrick++);


            break;



        case TRICK_HOLD_TWEAK:
            if (ActionButtonHeld() != 0)
            {
                Trick_HoldTrick(mpTrick[1]);
                Done = 1;
            }
            else
            {
                mpTrick += 2;
            }


            break;


        case TRICK_GOTO_HELD:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (ActionButtonHeld() != 0)
                mpTrick = TrickTable(Offset);





            break;
        }

        case TRICK_PAUSE_ANIM:
            mpTrick++;
            mAnimMode = ANIM_PAUSED;



            break;

        case TRICK_CONTINUE_ANIM:
            mpTrick++;
            mAnimMode = ANIM_RUNSTOP;




            break;

        case TRICK_FRAMEDONE:
            mpTrick++;
            Done = 1;




            break;

        case TRICK_GOTO:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            mpTrick = TrickTable(Offset);





            break;
        }


        case TRICK_PINGPONG:
        {
            mpTrick++;
            Sint32 End = GetScriptFrame(*mpTrick++);
            mPingPongStart = mFrame;
            mPingPongEnd = End;

            mPingPongFrame = XFrames;
            mAnimMode = ANIM_PINGPONG;
            break;
        }


        case TRICK_SETOFF:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            mpOffTrick = TrickTable(Offset);





            break;
        }

        case TRICK_SETJUMP:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            mpJumpTrick = TrickTable(Offset);





            break;
        }

        case TRICK_WAITRAIL:
            if (mOnRail == 0)
            {
                mpTrick++;
                break;
            }
            Done = 1;










            break;


        case TRICK_RAILFLIP:
            mpTrick++;
            mRailFlip = *mpTrick++;






            break;

        case TRICK_LOOP:
            mpTrick++;
            mAnimMode = ANIM_LOOP;




            break;

        case TRICK_ANIMSPEED:
        {
            mpTrick++;
            Sint32 fps = *mpTrick++;
            SetAnimSpeed((fps * (2 * AnimationFrameUnit)) / 60);





            break;
        }

        case TRICK_BAIL:
            mpTrick++;




            Bail(DefaultBailScript, DO_LIMIT);
            break;

        case TRICK_DEBUG:
            mpTrick++;
            mDebugScript = *mpTrick++;



            break;

        case TRICK_DONE:
            mpTrick++;
            mDoingATrick = 0;




            break;

        case TRICK_TURN:
        {
            SVECTOR RotAngle;
            MATRIX RotMatrix;
            mpTrick++;
            Sint16 rotationY = *mpTrick++;
            RotAngle.vx = RotAngle.vz = 0;
            RotAngle.vy = rotationY & AngleMask;
            RotMatrixYXZ(&RotAngle, &RotMatrix);
            MulMatrix(&mRotationMatrix, &RotMatrix);
            FRUVectorsFromRotMatrix();





            break;
        }


        case TRICK_MIRROR:
            mpTrick++;
            mExtraFlags ^= CSuper::EXTRAFLAGS_FLIPANIM;




            break;




        case TRICK_BOARDON:
            mpTrick++;
            BoardOn();




            break;



        case TRICK_BOARDOFF:
            mpTrick++;
            BoardOff();




            break;






        case TRICK_GRINDTWEAK:
            mpTrick++;
            mGrindTweak = *mpTrick++;





            break;



        case TRICK_RAILSLACK:
            mpTrick++;
            // Three words are read, because Abs repeats its argument: a mistake of the original.
            mRailSlack = Abs(*mpTrick++);




            break;



        case TRICK_IFPARALLEL:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_Parallel != 0)
                mpTrick = TrickTable(Offset);





            break;
        }

        case TRICK_IFBACKWARDS:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_Backwards != 0)
                mpTrick = TrickTable(Offset);




            break;
        }

        case TRICK_IFRIGHTOFRAIL:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_RightOfRail != 0)
                mpTrick = TrickTable(Offset);




            break;
        }

        case TRICK_IFFRONTSIDE:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_FrontSide != 0)
                mpTrick = TrickTable(Offset);




            break;
        }

        case TRICK_GRINDIFFLIPPED:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_SkaterFlipped != 0)
                mpTrick = TrickTable(Offset);




            break;
        }

        case TRICK_IFSWITCH:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            Sint32 Flipped = (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM) != 0;

            if (Flipped != (Stats[mSkaterType].Ability[SkaterStanceSlot] == StanceRegular))
                mpTrick = TrickTable(Offset);





            break;
        }


        case TRICK_SPARKS:
            mpTrick++;
            mRailSparks = *mpTrick++;





            break;

        case TRICK_ROTATE:
        {
            mpTrick++;
            Sint16 slot = *mpTrick++;
            mRotateCount[slot] = *mpTrick++;
            mRotateSpeed[slot] = *mpTrick++;
            mRotateTotal[slot] = 0;





            break;
        }

        case TRICK_WAITROTATE:
            if (mRotateCount[0] != 0
                || mRotateCount[1] != 0
                || mRotateCount[2] != 0)
            {
                Done = 1;
            }
            else
            {
                mpTrick++;
            }
            break;

        case TRICK_NOP:
            mpTrick++;
            break;




        case TRICK_HEAVYFRICTION:
            mpTrick++;
            mHeavyFriction = *mpTrick++;





            break;

        case TRICK_IFINAIR:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mPhysicsState == PHYSICS_IN_AIR
                || mPhysicsState == PHYSICS_ON_INVISIBLE)
                mpTrick = TrickTable(Offset);




            break;
        }

        case TRICK_BLOODSPLAT:
            mpTrick++;
            BloodSplat(SKATER_HEAD_BLOOD_HOOK, DefaultBloodSplatLimit);






            break;



        case TRICK_DUST:
            mpTrick++;

            mDust.Reset(mTerrain, DUST_BAIL);





            break;

        case TRICK_VIBRATE:
        {
            mpTrick++;
            Sint16 time = Abs(*mpTrick);
            mpTrick++;
            Sint16 motor = *mpTrick++;
            Sint16 value = *mpTrick++;

            Vibrate(time, motor, value);




            break;
        }


        case TRICK_BAILDONE:
            mpTrick++;
            mInBail = 0;
            mHeavyFriction = 0;
            mKickLockout = BailLockoutFrames;
            if (mManIsCrouched != 0
                && mPad->Square.Pressed != 0)
            {
                Debug_RunAnim3(SKATER_ANIM_CROUCH, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
            {
                mManIsCrouched = 0;
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            }
            mInBail = 0;
            mVel.vx = mVel.vy = mVel.vz = 0;
            BoardOn();







            break;


        case TRICK_IFBADLEDGE:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_BadLedge != 0)
                mpTrick = TrickTable(Offset);
            mRail_BadLedge = 0;





            break;
        }


        case TRICK_FLIPAFTER:
            mpTrick++;
            mFlipAfter = 1;




            break;


        case TRICK_PLAYSFX:
        {
            mpTrick++;
            Sint32 sfx = *mpTrick++;
            SFX_PlayX(sfx, NormalSoundVolume, 0);





            break;
        }

        case TRICK_PLAYSFX2:
        {
            mpTrick++;
            Sint32 sfx = *mpTrick++;
            Sint32 vol = *mpTrick++;
            SFX_PlayX(sfx, vol, 0);





            break;
        }

        case TRICK_PLAYSFX3:
        {
            mpTrick++;
            Sint32 sfx = *mpTrick++;
            Sint32 vol = *mpTrick++;
            Sint32 pitch = *mpTrick++;
            SFX_PlayX(sfx, vol, pitch);





            break;
        }

        case TRICK_RANDOMGOTO:
        {
            mpTrick++;
            Sint32 narg = *mpTrick++;
            // The first number drawn is thrown away.
            Rnd(narg);
            Sint32 Offset = mpTrick[Rnd(narg)];
            mpTrick = TrickTable(Offset);



            break;
        }


        case TRICK_NOSPIN:
            mpTrick++;
            mNoSpin = 1;




            break;



        case TRICK_CANSPIN:
            mpTrick++;
            mNoSpin = 0;




            break;


        case TRICK_GOSUB:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;

            mpReturn = mpTrick;
            mpTrick = TrickTable(Offset);





            break;
        }


        case TRICK_RETURN:
            mpTrick = mpReturn;
            mpReturn = 0;





            break;

        case TRICK_IFLEDGE:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_LedgeType != RAIL_LEDGE_NONE)
                mpTrick = TrickTable(Offset);





            break;
        }

        case TRICK_SETRAILBAIL:
            mpTrick++;
            mRailBailNumber = *mpTrick++;





            break;


        case TRICK_SETBAIL:
            mpTrick++;
            mBailNumber = *mpTrick++;





            break;

        case TRICK_MOVESIDEWAYS:
        {
            mpTrick++;
            Sint32 side = *mpTrick++;
            CVector sidevec = mRight;
            sidevec.vy = 0;
            M3dUtils_NormaliseVector(&sidevec);
            mPos = mPos + sidevec * side;





            break;
        }

        case TRICK_IFFLIPPED:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
                mpTrick = TrickTable(Offset);





            break;
        }


        case TRICK_GRAVITY:
            mpTrick++;
            mTrickGravity = *mpTrick++;





            break;



        case TRICK_IFSPEEDGT:
        {
            mpTrick++;
            Sint32 Value = *mpTrick++;
            Sint32 Offset = *mpTrick++;
            Sint32 Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

            if (Value < (Spd >> FRACBITS))
                mpTrick = TrickTable(Offset);





            break;
        }

        case TRICK_IFFRAME:
        {
            Sint32 targetFrame = GetScriptFrame(mpTrick[1]);
            mpTrick += 2;
            Sint32 Offset = *mpTrick++;
            if (mFrame * mAnimDir >= targetFrame * mAnimDir
                || mAnimFinished != 0)
            {
                mpTrick = TrickTable(Offset);
            }

            break;
        }
        // The loop never gets past an unknown command: a mistake of the original.
        default:
        {
            printf(
                "%d %d %d %d (%d) %d %d %d\n",
                mpTrick[-4], mpTrick[-3], mpTrick[-2], mpTrick[-1],
                mpTrick[0], mpTrick[1], mpTrick[2], mpTrick[3]);

            mDoingATrick = 0;
            break;
        }
        }
    }
}

/**
 * Advance a trick-script cursor past one encoded command.
 *
 * @param pTrick  Cursor at the command opcode.
 * @return Cursor at the following command.
 */
Sint16 *Trick_Skip(Sint16 *pTrick)
{
    switch (*pTrick)
    {
    case TRICK_ANIM:
    case TRICK_SKIP_FRAMES:
    case TRICK_SET_SCORE:
    case TRICK_WAIT_FRAME:
    case TRICK_FREEZE:
    case TRICK_EXTEND_TO:
    case TRICK_HOLD_TWEAK:
    case TRICK_GOTO_HELD:
    case TRICK_GOTO:
    case TRICK_TWEAK:
    case TRICK_PINGPONG:
    case TRICK_SETOFF:
    case TRICK_RAILFLIP:
    case TRICK_ANIMSPEED:
    case TRICK_DEBUG:
    case TRICK_TURN:
    case TRICK_GRINDTWEAK:
    case TRICK_IFPARALLEL:
    case TRICK_IFBACKWARDS:
    case TRICK_IFRIGHTOFRAIL:
    case TRICK_IFFRONTSIDE:
    case TRICK_GRINDIFFLIPPED:
    case TRICK_SPARKS:
    case TRICK_SETJUMP:
    case TRICK_RAILSLACK:
    case TRICK_HEAVYFRICTION:
    case TRICK_IFINAIR:
    case TRICK_IFBADLEDGE:
    case TRICK_PLAYSFX:
    case TRICK_IFSWITCH:
    case TRICK_GOSUB:
    case TRICK_SETRAILBAIL:
    case TRICK_SETBAIL:
    case TRICK_IFLEDGE:
    case TRICK_MOVESIDEWAYS:
    case TRICK_IFFLIPPED:
    case TRICK_GRAVITY:
        pTrick += 2;

        break;
    case TRICK_PLAYSFX2:
    case TRICK_IFSPEEDGT:
    case TRICK_IFFRAME:
        pTrick += 3;
        break;
    case TRICK_VELOCITY:
    case TRICK_ROTATE:
    case TRICK_PLAYSFX3:
    case TRICK_VIBRATE:
        pTrick += 4;
        break;
    case TRICK_SET_NAME:
    {
        pTrick++;
        char *pSkip = (char *)pTrick;
        while (*pSkip != 0)
        {
            pSkip++;
        }
        pTrick = (Sint16 *)(((Uint32)pSkip + sizeof(Sint16)) & ~1);
        break;
    }
    case TRICK_RANDOMGOTO:
    {
        pTrick++;
        Sint32 narg = *pTrick++;
        pTrick += narg;
        break;
    }
    case TRICK_NOP:
    case TRICK_PLAY_FORWARDS:
    case TRICK_REVERSE:
    case TRICK_EXIT:
    case TRICK_DISPLAY:
    case TRICK_PAUSE_ANIM:
    case TRICK_CONTINUE_ANIM:
    case TRICK_FRAMEDONE:
    case TRICK_WAITRAIL:
    case TRICK_LOOP:
    case TRICK_BAIL:
    case TRICK_DONE:
    case TRICK_MIRROR:
    case TRICK_WAITROTATE:
    case TRICK_BLOODSPLAT:
    case TRICK_BAILDONE:
    case TRICK_BOARDON:
    case TRICK_BOARDOFF:
    case TRICK_FLIPAFTER:
    case TRICK_NOSPIN:
    case TRICK_CANSPIN:
    case TRICK_RETURN:
    case TRICK_DUST:
        pTrick++;
        break;
    default:
        printf("Script Error %d\n", *pTrick);
        pTrick++;
        break;
    }
    return pTrick;
}

/**
 * Loads the trick file if it is not already in memory, and points GTricksKeys,
 * GGrindTricksList and GBailsList at the tables its header offsets name.
 *
 * @return 1 when the tables were loaded, or 0 when already resident.
 */
Sint32 EnsureGTricksLoaded(void)
{
    if (!GTricks)
    {
        printf("Loading GTricks\n");
        GTricks = (Sint16 *)FileIO_OpenLoad("tricks.bin");
        GTricksKeys = TrickTable(GTricks[0]);
        GGrindTricksList = TrickTable(GTricks[1]);
        GBailsList = TrickTable(GTricks[2]);
        return 1;
    }
    return 0;
}

/**
 * Release cached GTricks table memory
 */
void UnloadGTricks(void)
{
    if (GTricks)
    {
        printf("UnLoading GTricks\n");
        Mem_Delete(GTricks);
        GTricks = 0;
    }
}

/**
 * Empties the extra-animation list, which starts just after the -1 that ends
 * the default animations in DefaultAnimations.
 */
void ExtraAnims_Reset(void)
{
    pExtraAnim = DefaultAnimations;
    while (*pExtraAnim != EndOfAnimations)
    {
        pExtraAnim++;
    }
    pExtraAnim++;
    *pExtraAnim = EndOfAnimations;
    NumExtraAnims = 0;
}

/**
 * Appends an animation to the extra-animation list and ends the list with -1.
 *
 * @param Anim  Animation index.
 */
void ExtraAnims_Add(Sint16 Anim)
{
    NumExtraAnims++;
    *pExtraAnim++ = Anim;
    *pExtraAnim = EndOfAnimations;
}

/**
 * Adds every animation a trick script plays to the extra-animation list.
 *
 * @param pTrick  Trick script. It is scanned up to its end command.
 */
void ExtraAnims_AddTrick(Sint16 *pTrick)
{
    while (*pTrick != TRICK_EXIT)
    {
        if (*pTrick == TRICK_ANIM)
            ExtraAnims_Add(pTrick[1]);
        pTrick = Trick_Skip(pTrick);
    }
}

/**
 * Walk the trick key table and add each trick's animation entries
 *
 * @param pKeys  Trick key table, terminated by a zero word; each entry's trick
 *               offset is relative to GTricks.
 */
void ExtraAnims_AddTrickTable(Sint16 *pKeys)
{
    while (*pKeys != 0)
    {
        Sint32 NumButtons = *pKeys++;
        pKeys += NumButtons;
        ExtraAnims_AddTrick(TrickTable(*pKeys++));
        ++pKeys; // Skip the time window.
    }
}

/**
 * Rebuild the extra-animation list from every animation used by the selected
 * skater's trick table, and the second player's in a two-player game.  The
 * trick file is loaded for the scan and unloaded again if it was not already
 * in memory.
 */
void ExtraAnims_AddSkatersAnims(void)
{
    Sint32 Loaded = EnsureGTricksLoaded();
    printf("Adding Extra animations......\n");
    ExtraAnims_Reset();

    ExtraAnims_AddTrickTable(TrickTable(GTricksKeys[SelectedSkater]));

    if (GNumberOfPlayers == 2)
    {
        ExtraAnims_AddTrickTable(TrickTable(GTricksKeys[SelectedSkater2]));
    }

    if (Loaded != 0)
    {
        UnloadGTricks();
    }
}

/**
 * Runs one frame of trick input: records the buttons, matches trick sequences,
 * starts a queued trick and advances any running trick script.
 */
void CBruce::HandleTricksNew()
{
    UpdateButtons();
    MaybeTriggerTrick();
    UpdateQueue();
    if (mDoingAScript)
        UpdateScript();
}

/**
 * Steps an animation frame toward a destination frame: by 5 when 13 or more
 * frames away, by 3 when 4 to 12 away, and by 1 when closer.
 *
 * @param Current  Current animation frame.
 * @param Dest  Destination animation frame.
 * @return The next frame after stepping toward Dest.
 */
Sint32 InterpolateFrame(Sint32 Current, Sint32 Dest)
{
    Sint32 Diff = Dest - Current;
    Sint32 Sign;

    if (Current == Dest)
    {
        return Current;
    }

    if (Diff < 0)
    {
        Sign = -1;
    }
    else
    {
        Sign = 1;
    }

    Diff = Abs(Diff);

    if (Diff >= 13)
    {
        return Current + Sign * 5;
    }

    if (Diff >= 4)
        return Current + Sign * 3;

    return Current + Sign;
}


/**
 * Selects and interpolates the regular and crouched lean animation frames,
 * including truck-squeak triggers at the animation limits.  With no lean, a
 * lean animation goes back to rolling or to the crouch.
 */
void CBruce::CalcAnimLeanFrame()
{
    Sint32 MaxLeanAngle = GroundLeanLimit;
    if (mAY >= SharpTurnStick || mPad->Down.Pressed != 0)
        MaxLeanAngle = 2 * GroundLeanLimit;

    // Standing: lean into the turn.
    if (mAnimLeanAngle != 0 && mManIsCrouched == 0)
    {
        switch (mAnim)
        {
        case SKATER_ANIM_IDLE:
        case SKATER_ANIM_TURN_LEFT:
        case SKATER_ANIM_TURN_RIGHT:
        case SKATER_ANIM_CROUCH:
        case SKATER_ANIM_CROUCH_TURN_LEFT:
        case SKATER_ANIM_CROUCH_TURN_RIGHT:
            Sint32 Frame;

            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
            {
                if (mAnimLeanAngle < 0)
                {
                    Frame = -StandingLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > StandingLeanFrames) Frame = StandingLeanFrames;
                    if (mAnim != SKATER_ANIM_TURN_RIGHT)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_TURN_RIGHT, mFrame, mFrame, __LINE__);
                }
                else
                {
                    Frame = StandingLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > StandingLeanFrames) Frame = StandingLeanFrames;
                    if (mAnim != SKATER_ANIM_TURN_LEFT)
                        mFrame = 0;
                    if (mFrame < Frame) mFrame++;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_TURN_LEFT, mFrame, mFrame, __LINE__);
                }
            }
            else
            {

                if (mAnimLeanAngle < 0)
                {
                    Frame = -StandingLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > StandingLeanFrames) Frame = StandingLeanFrames;
                    if (mAnim != SKATER_ANIM_TURN_LEFT)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_TURN_LEFT, mFrame, mFrame, __LINE__);
                }
                else
                {
                    Frame = StandingLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > StandingLeanFrames) Frame = StandingLeanFrames;
                    if (mAnim != SKATER_ANIM_TURN_RIGHT)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_TURN_RIGHT, mFrame, mFrame, __LINE__);
                }
            }
        }
    }

    // Crouched: lean into the turn.
    if (mAnimLeanAngle != 0 && mManIsCrouched != 0)
    {
        switch (mAnim)
        {
        case SKATER_ANIM_IDLE:
        case SKATER_ANIM_TURN_LEFT:
        case SKATER_ANIM_TURN_RIGHT:
        case SKATER_ANIM_CROUCH:
        case SKATER_ANIM_CROUCH_TURN_LEFT:
        case SKATER_ANIM_CROUCH_TURN_RIGHT:
            Sint32 Frame;




            if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
            {
                if (mAnimLeanAngle < 0)
                {
                    Frame = -CrouchedPositiveLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > CrouchedPositiveLeanFrames) Frame = CrouchedPositiveLeanFrames;
                    if (mAnim == SKATER_ANIM_TURN_RIGHT)
                    {
                        mAnim = SKATER_ANIM_CROUCH_TURN_RIGHT;
                        mFrame = Frame;
                    }
                    if (mAnim != SKATER_ANIM_CROUCH_TURN_RIGHT)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_CROUCH_TURN_RIGHT, mFrame, mFrame, __LINE__);
                    if (mFrame == CrouchedPositiveLeanFrames)
                        HandleTruckSqueakSound();
                }
                else
                {
                    Frame = CrouchedNegativeLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > CrouchedNegativeLeanFrames) Frame = CrouchedNegativeLeanFrames;
                    if (mAnim == SKATER_ANIM_TURN_LEFT)
                    {
                        mAnim = SKATER_ANIM_CROUCH_TURN_LEFT;
                        mFrame = Frame;
                    }
                    if (mAnim != SKATER_ANIM_CROUCH_TURN_LEFT)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_CROUCH_TURN_LEFT, mFrame, mFrame, __LINE__);
                    if (mFrame == CrouchedNegativeLeanFrames)
                        HandleTruckSqueakSound();
                }
            }
            else
            {

                if (mAnimLeanAngle < 0)
                {
                    Frame = -CrouchedNegativeLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > CrouchedNegativeLeanFrames) Frame = CrouchedNegativeLeanFrames;
                    if (mAnim == SKATER_ANIM_TURN_LEFT)
                    {
                        mAnim = SKATER_ANIM_CROUCH_TURN_LEFT;
                        mFrame = Frame;
                    }

                    if (mAnim != SKATER_ANIM_CROUCH_TURN_LEFT)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_CROUCH_TURN_LEFT, mFrame, mFrame, __LINE__);
                    if (mFrame == CrouchedNegativeLeanFrames)
                        HandleTruckSqueakSound();
                }
                else
                {
                    Frame = CrouchedPositiveLeanFrames * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame > CrouchedPositiveLeanFrames) Frame = CrouchedPositiveLeanFrames;
                    if (mAnim == SKATER_ANIM_TURN_RIGHT)
                    {
                        mAnim = SKATER_ANIM_CROUCH_TURN_RIGHT;
                        mFrame = Frame;
                    }
                    if (mAnim != SKATER_ANIM_CROUCH_TURN_RIGHT)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    Debug_RunAnim2(SKATER_ANIM_CROUCH_TURN_RIGHT, mFrame, mFrame, __LINE__);
                    if (mFrame == CrouchedPositiveLeanFrames)
                        HandleTruckSqueakSound();
                }
            }
        }
    }
    // Upright again: back to rolling or to the crouch.
    if (mAnimLeanAngle == 0)
    {
        switch (mAnim)
        {
        case SKATER_ANIM_TURN_LEFT:
        case SKATER_ANIM_TURN_RIGHT:

            Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            break;
        case SKATER_ANIM_CROUCH_TURN_LEFT:
        case SKATER_ANIM_CROUCH_TURN_RIGHT:


            Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            break;
        }
    }
}

/**
 * Update rotation and steering for this frame.  Advances script-driven timed
 * rotations about the board pivot and, in the air or on an invisible face,
 * queued 180-degree tap turns; while a tap turn is under way the lean is
 * cleared and nothing more is done.  Otherwise steers the lean angle from the
 * D-pad, stick and L1/R1 with separate on-ground and off-ground turn rates
 * (holding down on the ground turns sharply and scrubs speed).  Finally
 * refreshes the lean animation frame and, in the air, sets the pitch from
 * up/down while Square and Circle are not held.
 */
void CBruce::HandleSpin()
{
    enum { TAP_TURN_STEP = 150, AIR_PITCH_STEP = 20 };
    // Lean angles are kept in 20.12 fixed point until the turn is applied.
    enum {
        AirLeanLimit = 160 * ONE,
        AirLeanRate = 10 * ONE,
        FastAirLeanRate = 100 * ONE
    };

    Sint32 DeltaAngle;
    Sint32 MaxLeanAngle;
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;
    Sint32 LeftPressed;
    Sint32 RightPressed;

    /* Advance the three timed rotation channels; the Y channel turns the
       skater about a point 70 units up, and TempTransform applies the X and Z
       totals. */
    if (mRotateCount[0] != 0 || mRotateCount[1] != 0 ||
        mRotateCount[2] != 0)
    {
        Sint32 ActualRot[3];
        VECTOR zero;
        VECTOR v;
        VECTOR v2;
        VECTOR v3;

        for (Sint32 i = 0; i < 3; i++)
        {
            ActualRot[i] = 0;
            if (mRotateCount[i] != 0)
            {
                Sint32 Speed = (Abs(mRotateSpeed[i]) * TimeScale)
                    >> TimeScaleShift;
                Sint32 Sign = 1;
                if (mRotateSpeed[i] < 0)
                    Sign = -1;

                if (mRotateCount[i] >= Speed)
                {
                    mRotateCount[i] -= Speed;
                    ActualRot[i] = (mRotateSpeed[i] * TimeScale) >> TimeScaleShift;
                    mRotateTotal[i] += ActualRot[i];
                }
                else
                {
                    ActualRot[i] = Sign * mRotateCount[i];
                    mRotateCount[i] = 0;
                    mRotateTotal[i] = 0;
                }
            }
        }

        zero.vx = zero.vy = zero.vz = 0;
        TransMatrix(&mRotationMatrix, &zero);
        TransMatrix(&SurfaceRotMatrix, &zero);

        v.vx = 0;
        v.vy = SpinPivotHeight;
        v.vz = 0;
        ApplyMatrixLV(&mRotationMatrix, &v, &v2);

        RotAngle.vx = 0;
        RotAngle.vz = 0;
        RotAngle.vy = ActualRot[1] & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        ApplyMatrixLV(&mRotationMatrix, &v, &v3);

        mPos.vx = mPos.vx + v2.vx - v3.vx;
        mPos.vy = mPos.vy + v2.vy - v3.vy;
        mPos.vz = mPos.vz + v2.vz - v3.vz;
    }

    /* Queued 180-degree tap turns while airborne or on an invisible face. */
    if (mPhysicsState == PHYSICS_IN_AIR || mPhysicsState == PHYSICS_ON_INVISIBLE)
    {









        if (mTapTurn > 0)
        {
            RotateHeadingAndVelocity((TimeScale * TAP_TURN_STEP) >> TimeScaleShift, 0, 0);


            mTallyAngles += (TimeScale * TAP_TURN_STEP) >> TimeScaleShift;
            if (mTallyAngles >= HalfTurn)
            {
                mTallyAngles -= HalfTurn;
                mTapTurn--;
                if (mNoSpinScore == 0)
                    mNum180Spins++;
            }
        }

        if (mTapTurn < 0)
        {
            RotateHeadingAndVelocity(-((TimeScale * TAP_TURN_STEP) >> TimeScaleShift), 0, 0);

            mTallyAngles -= (TimeScale * TAP_TURN_STEP) >> TimeScaleShift;
            if (mTallyAngles <= -HalfTurn)
            {
                mTallyAngles += HalfTurn;
                mTapTurn++;
                if (mNoSpinScore == 0)
                    mNum180Spins++;
            }
        }
    }
    else
    {

        mTapTurn = 0;
    }



    if (mTapTurn != 0)
    {
        mLeanAngle = 0;
        return;
    }





    mTurning = 0;

    if (mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED)
    {

        if (mpBoardStats->turning != 1)
        {
            if (mpBoardStats->turning == 3)
                DeltaAngle = TimeScale * (31 * ONE / 8) >> TimeScaleShift;
            else
                DeltaAngle = TimeScale * (15 * ONE / 2) >> TimeScaleShift;
        }
        else
        {
            DeltaAngle = TimeScale * (5 * ONE / 2) >> TimeScaleShift;
        }

        MaxLeanAngle = GroundLeanLimit;
        LeftPressed = mPad->Left.Pressed;
        RightPressed = mPad->Right.Pressed;
        mFirstLeftRightPressed = 0;
        if (LeftPressed == 0 && RightPressed == 0)
            mTruckSqueak = 0;

        if (mAY >= SharpTurnStick ||
            mPad->Down.Pressed != 0)
        {
            mDoingSharpTurn = 1;
            Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel)) >> FRACBITS;
            DeltaAngle *= 2;
            MaxLeanAngle *= 2;
            mAcc.vx -= mVel.vx / Speed;
            mAcc.vy -= mVel.vy / Speed;
            mAcc.vz -= mVel.vz / Speed;
        }
    }
    else
    {
        if (Pad[0].LeftOne.Pressed != 0 || Pad[0].RightOne.Pressed != 0) // For both skaters: a mistake.
            DeltaAngle = TimeScale * FastAirLeanRate >> TimeScaleShift;
        else
            DeltaAngle = TimeScale * AirLeanRate >> TimeScaleShift;
        MaxLeanAngle = AirLeanLimit;

        LeftPressed = 0;
        if (mPad->Left.Pressed != 0 ||
            mPad->LeftOne.Pressed != 0)
            LeftPressed = 1;
        RightPressed = 0;
        if (mPad->Right.Pressed != 0 ||
            mPad->RightOne.Pressed != 0)
            RightPressed = 1;
        // A direction turns him only when it is held for 8 frames.
        if (LeftPressed != 0 || RightPressed != 0)
        {
            if (mFirstLeftRightPressed > 0 &&
                XFrames - mFirstLeftRightPressed < 8)
            {
                LeftPressed = 0;
                RightPressed = 0;
            }
        }
        else
        {
            mFirstLeftRightPressed = XFrames;
        }

        LeftPressed |= mPad->LeftOne.Pressed;
        RightPressed |= mPad->RightOne.Pressed;
        if (mNoSpin != 0)
        {
            RightPressed = 0;
            LeftPressed = 0;
        }
        if (LeftPressed == 0 && RightPressed == 0 &&
            mAX == 0)
            mLeanAngle = 0;
        mDoingSharpTurn = 0;
    }



    if (mAX != 0 &&
        LeftPressed == 0 && RightPressed == 0)
    {


        Sint32 TargetAngle = (mAX * MaxLeanAngle) / 128;
        if (TargetAngle < -MaxLeanAngle)
            TargetAngle = -MaxLeanAngle;
        if (TargetAngle > MaxLeanAngle)
            TargetAngle = MaxLeanAngle;

        if (mLeanAngle < TargetAngle)
        {
            mTurning = 1;
            Sint32 Diff = DeltaAngle
                + (DeltaAngle * ((TargetAngle - mLeanAngle) >> FRACBITS))
                      / ((MaxLeanAngle >> FRACBITS) / 2);
            mLeanAngle += Diff;
            if (mLeanAngle > TargetAngle)
                mLeanAngle = TargetAngle;
            mAnimLeanAngle += DeltaAngle;
            if (mAnimLeanAngle > TargetAngle)
                mAnimLeanAngle = TargetAngle;
        }

        if (mLeanAngle > TargetAngle)
        {
            mTurning = 1;
            Sint32 Diff = DeltaAngle
                + (DeltaAngle * ((mLeanAngle - TargetAngle) >> FRACBITS))
                      / ((MaxLeanAngle >> FRACBITS) / 2);
            mLeanAngle -= Diff;
            if (mLeanAngle < TargetAngle)
                mLeanAngle = TargetAngle;
            mAnimLeanAngle -= DeltaAngle;
            if (mAnimLeanAngle < TargetAngle)
                mAnimLeanAngle = TargetAngle;
        }
    }
    else if (LeftPressed != 0)
    {
        mTurning = 1;
        mLeanAngle -= DeltaAngle;
        if (mLeanAngle < -MaxLeanAngle)
            mLeanAngle = -MaxLeanAngle;
        if (mAnimLeanAngle - DeltaAngle >= -MaxLeanAngle)
            mAnimLeanAngle -= DeltaAngle;
    }
    else if (RightPressed != 0)
    {
        mTurning = 1;
        mLeanAngle += DeltaAngle;
        if (mLeanAngle > MaxLeanAngle)
            mLeanAngle = MaxLeanAngle;
        if (mAnimLeanAngle + DeltaAngle <= MaxLeanAngle)
            mAnimLeanAngle += DeltaAngle;
    }
    else
    {
        if (mDoingSharpTurn != 0)
            mLeanAngle -= mLeanAngle >> 1;
        else
            mLeanAngle -= mLeanAngle >> 2;
        if ((mLeanAngle + ONE / 2) >> FRACBITS == 0)
            mLeanAngle = 0;

        Sint32 LeanBack = mAnimLeanAngle >> 4;
        if (LeanBack < 0 && LeanBack > -LeanReturnStep)
            LeanBack = -LeanReturnStep;
        if (LeanBack > 0 && LeanBack < LeanReturnStep)
            LeanBack = LeanReturnStep;
        mAnimLeanAngle -= LeanBack;
        if ((mAnimLeanAngle + ONE / 2) >> FRACBITS == 0)
            mAnimLeanAngle = 0;
    }

    mAnimLeanAngle = mLeanAngle;
    CalcAnimLeanFrame();

    /* While airborne, pitch the board with up/down or the stick unless Square or Circle is held. */
    mPitchAngle = 0;
    if (mPhysicsState == PHYSICS_IN_AIR)
    {
        if (mPad->Square.Pressed == 0 &&
            mPad->Circle.Pressed == 0)
        {
            if (mPad->Up.Pressed != 0 ||
                mAY < -ANALOGTRICKZONE)
                mPitchAngle = -((TimeScale * AIR_PITCH_STEP) >> TimeScaleShift);
            if (mPad->Down.Pressed != 0 ||
                mAY > ANALOGTRICKZONE)
                mPitchAngle = (TimeScale * AIR_PITCH_STEP) >> TimeScaleShift;
        }
    }
}




/**
 * Stands the skater upright along his heading on a rail: with world up as the
 * reference, rebuilds the right axis as the normalized cross product of front
 * and up, then the up axis from right and front, and the rotation matrix.
 */
void CBruce::AlignHeadingOnRail()
{
    mUp.Set(0, -ONE, 0);

    gte_ldopv1(&mFront);
    gte_ldopv2(&mUp);
    gte_op12();
    gte_stlvnl(&mRight);

    M3dUtils_NormaliseVector(&mRight);
    gte_ldopv1(&mRight);
    gte_ldopv2(&mFront);
    gte_op12();
    gte_stlvnl(&mUp);

    RotMatrixFromFRUVectors();
}

/**
 * Throw a burst of grind sparks off the skater while he grinds a sparking
 * rail.  The spark trajectory is aimed along his heading; nothing is spawned
 * once 200 or more bits are active.
 */
void CBruce::CreateRailSparks()
{

    if (BitCount < MaxBitsForEffects)
    {
        SetAnglesFromHeading();
        Bit_SetSparkTrajectory(mAngles);
        CSVector cone(GrindSparkPitchCone, GrindSparkYawCone, 0);
        Bit_SetSparkTrajectoryCone(cone);
        UseCacheForBits = 0;
        CVector SparkPos;
        SparkPos.vx = SparkPos.vz = 0;
        SparkPos.vy = RAIL_OFFSET;
        for (Sint32 i = 0; i < GrindSparkCount; ++i)
        {

            new CGrindSpark(this, SparkPos, GrindSparkSpeed, GrindSparkGravity, GrindSparkLife);
        }
        UseCacheForBits = 1;
    }
}

/**
 * Award grind points as the skater travels along a rail.  Each time he has
 * moved more than 30 units since the last award, the script-set grind tweak
 * value is added to the held trick and the award position is reset.
 */
void CBruce::TweakRailScore()
{
    CVector RailMove = mPos - mGrindPos;
    if (RailMove.Length() > GrindScoreDistance)
    {
        Trick_HoldTrick(mGrindTweak);
        mGrindPos = mPos;
    }
}

/**
 * Play the grind-off sound that matches the current rail type and whether it
 * was sparking.
 */
void CBruce::HandleGrindOffSound()
{
    switch (mRailType)
    {
    case 0:
        if (mRailSparks != 0)
            SFX_PlayX(SND_OLLIE, NormalSoundVolume, 0);
        else
            SFX_PlayX(SND_OLLIE, NormalSoundVolume, 0);
        break;
    case 1:
        if (mRailSparks != 0)
            SFX_PlayX(SND_GRINDOFF_METAL, NormalSoundVolume, 0);
        else
            SFX_PlayX(SFX_UNKNOWN, NormalSoundVolume, 0);

        break;
    case 2:
        if (mRailSparks != 0)
            SFX_PlayX(SND_GRINDOFF_WOOD, NormalSoundVolume, 0);
        else
            SFX_PlayX(SND_GRINDOFF_WOOD, NormalSoundVolume, 0);
        break;
    case 3:

        SFX_PlayX(SND_GRINDOFF_COPING, NormalSoundVolume, 0);

        break;
    }
}

/**
 * Drop the skater off the rail he is grinding and put him in the air.  Starts
 * the timers that stop him re-sticking straight away, clears the rail and spin
 * state, plays the grind-off sound, then starts the queued off-rail trick or,
 * if none is queued, the default airborne animation.
 */
void CBruce::LeaveRail()
{
    StateTransition(PHYSICS_IN_AIR, __LINE__);
    mDontStickTimer = NoRailFrames;
    mSameRailTimer = NoSameRailFrames;
    mOnRail = 0;
    mStickToRail = 0;
    mManIsJumping = 1;
    mDoingATrick = 0;
    mNum180Spins = 0;
    mTallyAngles = 0;

    HandleGrindOffSound();
    mpJumpTrick = 0;

    if (mpOffTrick != 0)
    {

        TriggerTrick(mpOffTrick);
        mpOffTrick = 0;
    }
    else
    {

        Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
        mDoingAScript = 0;
    }
}

/**
 * Height at which walls are looked for, and how far one beside him and one ahead can lean
 * from standing square to him.
 */
enum { SideProbeHeight = 30, SideWallDot = ONE / 4, FrontWallDot = ONE / 2 };

/**
 * Short movements still sweep 30 units, or 100 during a bail. Speed is
 * in 20.12 units. Use at least half a unit when dividing by it.
 */
enum {
    ProbeReach = 30,
    BailProbeReach = 100,
    ProbeDistance = ProbeReach * ONE,
    BailProbeDistance = BailProbeReach * ONE,
    MinProbeSpeed = ONE / 2
};

/** Lengthen a movement from its start to the reach of the probe. */
#define PHYSICS_PROBE_END(origin, delta, speed, inBail)                      \
    ((origin) + (delta) * ((inBail) ? BailProbeReach : ProbeReach) / (speed) * ONE)

/**
 * Advance the skater along the rail he is grinding.  Each pass round the loop
 * rebuilds the current segment's unit direction, re-projects velocity and
 * acceleration onto it and works out where along the segment the requested
 * movement lands.  Running off either end walks to the neighboring node when
 * the joint is close enough to parallel.  A sharper bend ends the grind.
 * A nonzero remainder starts another pass, which projects the velocity
 * onto the new segment to determine the next speed.  Once the
 * position has settled the grind direction, the balance meter and the
 * rail-lean rotation are updated, and the segment just traveled is probed for
 * geometry that should knock the skater off.
 */
void CBruce::DoOnRailPhysics()
{
    CVector SegStart;
    CVector SegEnd;
    CVector SegDir;
    Sint32 Speed;
    Sint32 LastSpeed;
    Sint32 RemainingSpeed;
    Sint32 NextSegment;
    Sint32 Length;
    Sint32 t;
    Sint32 MajorAxis;
    Sint32 FirstTimeThroughLoop = 1;

    mManualLean = 0;
    Vibrate(2, SmallMotor, 1);

    if (mRailSparks != 0)
        CreateRailSparks();

    mAcc.Set(0, 0, 0);

    CVector Gravity;
    Gravity.Set(0, RAIL_GRAVITY, 0);

    TweakRailScore();

    do
    {
        NextSegment = Rail_NextNode(mCurrentRailSegment);
        Trig_GetPosition(SegStart, mCurrentRailSegment);
        Trig_GetPosition(SegEnd, NextSegment);

        SegDir = SegEnd - SegStart;
        M3dUtils_NormaliseVector(&SegDir);

        Speed = Mips_CVecDotProd(&SegDir, &mVel);

        if (FirstTimeThroughLoop)
        {
            FirstTimeThroughLoop = 0;
            mAcc += Gravity;

            if (Speed == 0)
                Speed = GrindStartSpeed;

            /* Below 60000, push the grind along: a sloped segment gains 2000
               toward its lower end, a level one a quarter more speed. */
            if (Abs(Speed) < GrindPushLimit)
            {
                if (SegDir.vy != 0)
                {
                    if (SegDir.vy < 0)
                        Speed -= GrindSlopePush;
                    else
                        Speed += GrindSlopePush;
                }
                else
                {
                    Speed = (Speed * 5) / 4;
                }
            }
        }

        /* Keep only the component of the motion that runs along the rail. */
        Sint32 AccMagnitude = Mips_CVecDotProd(&SegDir, &mAcc);
        mAcc.vx = Mips_FixMul(SegDir.vx, AccMagnitude);
        mAcc.vy = Mips_FixMul(SegDir.vy, AccMagnitude);
        mAcc.vz = Mips_FixMul(SegDir.vz, AccMagnitude);
        mVel.vx = Mips_FixMul(SegDir.vx, Speed);
        mVel.vy = Mips_FixMul(SegDir.vy, Speed);
        mVel.vz = Mips_FixMul(SegDir.vz, Speed);

        MajorAxis = 0;
        if (Abs(SegDir.vy) > Abs(SegDir.vx))
        {
            MajorAxis = 1;
            if (Abs(SegDir.vy) < Abs(SegDir.vz))
                MajorAxis = 2;
        }
        else if (Abs(SegDir.vx) < Abs(SegDir.vz))
        {
            MajorAxis = 2;
        }

        switch (MajorAxis)
        {
        case 0:
            Length = ((SegEnd.vx - SegStart.vx) / SegDir.vx) * ONE;
            t = ((mPos.vx - SegStart.vx) / SegDir.vx) * ONE;
            break;
        case 1:
            Length = ((SegEnd.vy - SegStart.vy) / SegDir.vy) * ONE;
            t = ((mPos.vy - SegStart.vy) / SegDir.vy) * ONE;
            break;
        case 2:
        default:
            Length = ((SegEnd.vz - SegStart.vz) / SegDir.vz) * ONE;
            t = ((mPos.vz - SegStart.vz) / SegDir.vz) * ONE;
            break;
        }

        LastSpeed = Speed;
        t += Speed;

        if (t >= 0 && t <= Length)
        {
            CVector Old = mPos; // Nothing uses this.
            mPos += ((mVel * TimeScale) >> TimeScaleShift)
                + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);
            RemainingSpeed = 0;
        }
        else if (t < 0)
        {
            /* Off the near end: step back a node if the joint is shallow. */
            Sint32 PreviousSegment = Rail_PrevNode(mCurrentRailSegment);
            if (PreviousSegment == 0)
            {
                LeaveRail();
                RemainingSpeed = 0;
            }
            else
            {
                CVector SegStart2;
                CVector SegEnd2;
                CVector SegDir2;

                Trig_GetPosition(SegStart2, PreviousSegment);
                Trig_GetPosition(SegEnd2, mCurrentRailSegment);
                SegDir2 = SegEnd2 - SegStart2;
                M3dUtils_NormaliseVector(&SegDir2);
                if (Mips_CVecDotProd(&SegDir, &SegDir2) < RAIL_CORNER_COSINE)
                {
                    LeaveRail();
                    RemainingSpeed = 0;
                }
                else
                {
                    mCurrentRailSegment = PreviousSegment;
                    RemainingSpeed = t;
                    mPos = SegStart;
                    mPos.vy -= RAIL_OFFSET;
                }
            }
        }
        else if (t > Length)
        {
            /* Off the far end: step forward a node if the joint is shallow. */
            Sint32 NextSegment2 = Rail_NextNode(NextSegment);
            if (NextSegment2 == 0)
            {
                LeaveRail();
                RemainingSpeed = 0;
            }
            else
            {
                CVector SegStart2;
                CVector SegEnd2;
                CVector SegDir2;

                Trig_GetPosition(SegStart2, NextSegment);
                Trig_GetPosition(SegEnd2, NextSegment2);
                SegDir2 = SegEnd2 - SegStart2;
                M3dUtils_NormaliseVector(&SegDir2);
                if (Mips_CVecDotProd(&SegDir, &SegDir2) < RAIL_CORNER_COSINE)
                {
                    LeaveRail();
                    RemainingSpeed = 0;
                }
                else
                {
                    mCurrentRailSegment = NextSegment;
                    RemainingSpeed = t - Length;
                    mPos = SegEnd;
                    mPos.vy -= RAIL_OFFSET;
                }
            }
        }

        Speed = RemainingSpeed; // The next pass works it out again.
    } while (RemainingSpeed != 0);

    /* The grind direction always opposes the signed travel along the rail. */
    if (LastSpeed >= 0)
        mRailDir = -SegDir;
    else
        mRailDir = SegDir;


    mFront = mRailDir * mRailFlip;



















    AlignHeadingOnRail();





    /* Apply the drift from the current lean, then the change in direction.
       Both contributions grow with time on the rail. */
    mGrindLean += mGrindLean / (BALANCE_STAT(this) * 3 + 28) * (mGrindTime + 60) / 80;
    mGrindLean += mGrindLeanDir * (mGrindTime + 60) / 80;

    mGrindLeanDir += (Rnd(Abs(mGrindLeanDir))
         - Abs(mGrindLeanDir) / 2) / 10;

    if (Cheat_L2KillsBaddies != 0)
    {
        mGrindLean = 0;
    }

    if (mPad->Left.Pressed == 0
        && mAX >= -ANALOGTRICKZONE
        && mPad->Right.Pressed == 0
        && mAX <= ANALOGTRICKZONE)
    {
        mGrindReleasedLR = 1;
    }
    if ((mPad->Left.Pressed != 0
         || mAX < -ANALOGTRICKZONE)
        && mGrindReleasedLR != 0)
    {
        mGrindLeanDir -= BalanceStep;
    }
    else if ((mPad->Right.Pressed != 0
              || mAX > ANALOGTRICKZONE)
             && mGrindReleasedLR != 0)
    {
        mGrindLeanDir += BalanceStep;
    }
    else if (Abs(mGrindLeanDir)
             < 20 - BALANCE_STAT(this))
    {
        /*
         * Pick a random lean direction centered on zero; its range narrows as
         * the effective balance increases.
         */
        mGrindLeanDir = Rnd(80 - BALANCE_STAT(this) * 3)
            - (80 - BALANCE_STAT(this) * 3) / 2;
    }

    if (Abs(mGrindLean) > BalanceLimit)
    {
        Bail(mRailBailNumber, DO_LIMIT);
        mRailBailNumber = DefaultBailScript;
        mRailBails++;
    }

    if (mInBail == 0 && Abs(LastSpeed) < GrindStallSpeed)
    {
        Bail(mRailBailNumber, DO_LIMIT);
        mRailBailNumber = DefaultBailScript;
    }
    MATRIX Rail_RotMatrix;
    SVECTOR RotAngle;

    RotAngle.vx = RotAngle.vy = 0;
    RotAngle.vz = (mGrindLean / 10) & AngleMask;
    RotMatrixYXZ(&RotAngle, &Rail_RotMatrix);
    MulMatrix(&mRotationMatrix, &Rail_RotMatrix);
    FRUVectorsFromRotMatrix();

    /* Probe the segment just traveled for geometry that blocks the grind. */
    if (mOnRail != 0 && mGrindTime >= 3)
    {
        SLineInfo line_info;

        COPYVEC(line_info.StartCoords, mOldPos);
        COPYVEC(line_info.EndCoords, mPos);
        line_info.StartCoords.vy -= RAIL_OFFSET;
        line_info.EndCoords.vy -= RAIL_OFFSET;

        CVector vMovement = mPos - mOldPos;

        if (vMovement != ZeroVector)
        {
            Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));

            if (Speed < (mInBail ? BailProbeDistance : ProbeDistance))
            {
                if (Speed < MinProbeSpeed)
                    Speed = MinProbeSpeed;

                // Short sweeps replace all three end coordinates from mOldPos.
                // Only the start keeps the 25-unit lift in this case.
                line_info.EndCoords.vx = PHYSICS_PROBE_END(
                    mOldPos.vx, vMovement.vx, Speed, mInBail);
                line_info.EndCoords.vy = PHYSICS_PROBE_END(
                    mOldPos.vy, vMovement.vy, Speed, mInBail);
                line_info.EndCoords.vz = PHYSICS_PROBE_END(
                    mOldPos.vz, vMovement.vz, Speed, mInBail);
            }

            Sint32 OldBul = BulletCollisionCheck;
            BulletCollisionCheck = 1;
            M3dColij_InitLineInfo(&line_info);
            M3dZone_LineToItem(&line_info, 1);
            BulletCollisionCheck = OldBul;

            if (line_info.pItem != 0)
            {
                mPos = mOldPos;
                LeaveRail();
            }
        }
    }
}



/**
 * Switch the skater to airborne physics when he rolls off the ground.  From an
 * invisible face this is only a state change; otherwise a take-off is started,
 * the spin tally, manual and powerslide are cleared and, unless bailing, the
 * crouched or standing airborne animation begins.
 */
void CBruce::SkateOffGround()
{
    if (mPhysicsState == PHYSICS_ON_INVISIBLE)
    {
        StateTransition(PHYSICS_IN_AIR, __LINE__);
        return;
    }



    StateTransition(PHYSICS_IN_AIR, __LINE__);






    Trick_TakeOff();
    mTallyAngles = 0;
    mNum180Spins = 0;

    mDoingATrick = 0;
    mManIsJumping = 1;
    mManual = 0;
    mCess = 0;

    if (mInBail != 0)
        return;
    if (mManIsCrouched != 0)
        Debug_RunAnim(SKATER_ANIM_CROUCHED_TO_IN_AIR_IDLE, __LINE__);
    else
        Debug_RunAnim(SKATER_ANIM_IDLE_TO_IN_AIR_IDLE, __LINE__);
}


/**
 * Probe sideways from the skater for a wall and push him clear of it.  On a
 * wall hit he returns to last frame's position and can be bounced off it (a
 * fast, square-on hit outside a trick also ends any manual and plays a recoil
 * animation with a grunt), then is moved out along the wall normal if that
 * path is clear.
 *
 * @param Side  1 or -1: which side of the skater to probe along his right vector.
 * @param SideCol  Probe distance, also used to push the skater out from the wall.
 * @param BounceOff  Whether a collision reflects the skater away from the wall.
 * @return 1 when a wall was hit and the skater was pushed clear of it; otherwise 0.
 */
Sint32 CBruce::CheckSide(Sint32 Side, Sint32 SideCol, Sint32 BounceOff)
{
    SLineInfo line_info;

    line_info.StartCoords.vx = mPos.vx + mUp.vx * SideProbeHeight;
    line_info.EndCoords.vx = line_info.StartCoords.vx + Side * mRight.vx * SideCol;
    line_info.StartCoords.vy = mPos.vy + mUp.vy * SideProbeHeight;
    line_info.EndCoords.vy = line_info.StartCoords.vy + Side * mRight.vy * SideCol;
    line_info.StartCoords.vz = mPos.vz + mUp.vz * SideProbeHeight;
    line_info.EndCoords.vz = line_info.StartCoords.vz + Side * mRight.vz * SideCol;



    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);

    if (line_info.pItem != 0)
    {
        CVector WallFloorNormal;
        COPYVEC(WallFloorNormal, line_info.Normal);
        Sint32 UpDot = Mips_CVecDotProd(&WallFloorNormal, &mUp);


        if (UpDot > -SideWallDot && UpDot < SideWallDot)
        {

            mPos = mOldPos;

            CVector OldVel = mVel;
            Sint32 TurnAway = 0;


            if (BounceOff != 0)
            {
                if (mAnim != SKATER_ANIM_FLAIL_HIT_BACK
                    && OldVel.Length() > WallBounceSpeed
                    && mInBail == 0
                    && mDoingWhatTrick == 0)
                {
                    CVector WallFloorNormal;
                    COPYVEC(WallFloorNormal, line_info.Normal);
                    if (Mips_CVecDotProd(&WallFloorNormal, &mFront) > WallBounceDot)
                    {
                        EndManual();
                        Debug_RunAnim(SKATER_ANIM_FLAIL_HIT_BACK, __LINE__);
                        TurnAway = WallBounceTurn;
                        SFX_Grunt(this);
                    }
                }

                ReflectHeadingVelocityInPlane(line_info.Normal, TurnAway);
            }


            line_info.StartCoords.vx = mPos.vx;
            line_info.StartCoords.vy = mPos.vy;
            line_info.StartCoords.vz = mPos.vz;
            line_info.EndCoords.vx = line_info.StartCoords.vx + line_info.Normal.vx * SideCol;
            line_info.EndCoords.vy = line_info.StartCoords.vy + line_info.Normal.vy * SideCol;
            line_info.EndCoords.vz = line_info.StartCoords.vz + line_info.Normal.vz * SideCol;
            M3dColij_InitLineInfo(&line_info);
            M3dZone_LineToItem(&line_info, 1);
            GetFaceFlags(&line_info);
            if (line_info.pItem == 0)
            {
                COPYVEC(mPos, line_info.EndCoords);
                return 1;
            }
        }
    }





    return 0;
}

/**
 * Terrain feedback while skating.  On dirt, grass and water, moving faster
 * than 16 units throws six terrain-colored sparks off the skater (while fewer
 * than 200 bits are live and memory allows) and vibrates the pad with a
 * strength set by the terrain that falls as speed rises.
 */
void CBruce::DoTerrainEffects()
{
    enum { TerrainFeedbackSpeed = 16 * ONE };
    Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    if (mTerrain == GrassTerrain || mTerrain == WaterTerrain || mTerrain == DirtTerrain)
    {
        if (BitCount < MaxBitsForEffects)
        {



            SetAnglesFromHeading();
            Bit_SetSparkTrajectory(mAngles);
            CSVector cone(EighthTurn, FullTurn, 0);

            Bit_SetSparkTrajectoryCone(cone);
            Bit_SetSparkSize(1);
            if (Speed > TerrainFeedbackSpeed)
            {
                switch (mTerrain)
                {
                case GrassTerrain:
                    Bit_SetSparkRGB(2, 160, 32);
                    break;
                case WaterTerrain:
                    Bit_SetSparkRGB(160, 160, 160);
                    break;
                case DirtTerrain:
                    Bit_SetSparkRGB(128, 64, 32);
                    break;
                }
                Bit_SetSparkFadeRGB(0, 0, 0);

                UseCacheForBits = 0;
                for (Sint32 i = 0; i < 6; i++)
                {

                    if (Mem_GetFree(BIGHEAP) > MinMemoryForEffects)
                    {
                        CSpark *pSpark = new CSpark(mPos, 20, Speed >> 16, 20);
                        pSpark->mVel += mVel;
                    }
                }
                UseCacheForBits = 1;
            }
        }
    }





    if (Speed > TerrainFeedbackSpeed)
    {
        Speed >>= FRACBITS;
        if (Speed > MaxFeedbackSpeed)
            Speed = MaxFeedbackSpeed;
        switch (mTerrain)
        {
        case 0:
        case 1:
        case 2:
        case 4:
            return;
        case GrassTerrain:
            Vibrate(8, LargeMotor, 9600 / Speed);
            break;
        case WaterTerrain:
            Vibrate(8, LargeMotor, 4480 / Speed);

            break;
        case DirtTerrain:


            Vibrate(8, LargeMotor, 16320 / Speed);
            break;
        default:
            return;
        }
    }
}


/**
 * Run the balance meter while the skater holds a manual.  Each frame scores
 * the held trick and lets the lean drift further off center, faster for low
 * balance stats and long manuals; up and down push it back and a random wobble
 * is added otherwise.  Past the limit a manual leaning positive or a nose
 * manual leaning negative bails, and any other overbalance just ends the
 * manual.
 */
void CBruce::DoManualPhysics()
{
    if (mManual == 0)
    {
        return;
    }

    /* The extra starting lean given to a manual begun soon after the last one
       wears off by 200 a frame. */
    if (mManualCheese != 0)
    {
        mManualCheese -= MANUAL_CHEESE_STEP;
        if (mManualCheese < 0)
        {
            mManualCheese = 0;
        }
    }

    Trick_HoldTrick(1);







    mManualTime++;

    // The lean grows by itself, and by what the player and chance add to it.
    mManualLean += mManualLean / (BALANCE_STAT(this) * 3 + 28) * (mManualTime + 30) / 80;
    mManualLean += mManualLeanDir * (mManualTime + 30) / 80;
    if (Cheat_L2KillsBaddies != 0)
    {
        mManualLean = 0;
    }

    if (mPad->Up.Pressed == 0 && mAY >= -ANALOGTRICKZONE &&
        mPad->Down.Pressed == 0 && mAY <= ANALOGTRICKZONE)
    {
        mManualReleasedLR = 1;
    }
    if ((mPad->Up.Pressed != 0 || mAY < -ANALOGTRICKZONE) && mManualReleasedLR != 0)
    {
        mManualLeanDir -= BalanceStep;
    }
    else if ((mPad->Down.Pressed != 0 || mAY > ANALOGTRICKZONE) && mManualReleasedLR != 0)
    {
        mManualLeanDir += BalanceStep;
    }
    else if (Abs(mManualLeanDir) < 20 - BALANCE_STAT(this))
    {
        mManualLeanDir = Rnd(80 - BALANCE_STAT(this) * 3)
            - (80 - BALANCE_STAT(this) * 3) / 2;
    }
    else
    {
        mManualLeanDir += Rnd(4) - 2;
    }

    if (Abs(mManualLean) > BalanceLimit)
    {

        if (mManual == ManualOnTail && mManualLean > 0)
        {
            mManualLean = 0;
            Bail(ManualBailScript, DO_LIMIT);
        }
        else if (mManual == ManualOnNose && mManualLean < 0)
        {
            mManualLean = 0;
            Bail(DefaultBailScript, DO_LIMIT);
        }
        else
        {
            mManualLean = 0;
            EndManual();
            Debug_RunAnim(SKATER_ANIM_LAND, __LINE__);
            return;
        }
    }
}

/**
 * Moves the skater to a position if a line probe from where he stands reaches
 * it unblocked.  Otherwise it tries moving in Y and Z, X and Y, X and Z, then
 * X, Z and Y alone, taking the first unblocked move, and leaves him where he is
 * if every probe is blocked.  The probes run with BulletCollisionCheck set.
 *
 * @param x  World X to move to.
 * @param y  World Y to move to.
 * @param z  World Z to move to.
 */
void CBruce::MoveOriginTo(Sint32 x, Sint32 y, Sint32 z)
{
    Sint32 OldBul = BulletCollisionCheck;
    SLineInfo line_info;
    BulletCollisionCheck = 1;
    line_info.StartCoords.vx = mPos.vx;
    line_info.StartCoords.vy = mPos.vy;
    line_info.StartCoords.vz = mPos.vz;
    // First the whole move.
    line_info.EndCoords.vx = x;
    line_info.EndCoords.vy = y;
    line_info.EndCoords.vz = z;

    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);


    if (line_info.pItem != 0)
    {
        // Then without X.
        line_info.EndCoords.vx = mPos.vx;
        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        if (line_info.pItem != 0)
        {
            // Without Z.
            line_info.EndCoords.vx = x;
            line_info.EndCoords.vz = mPos.vz;
            M3dColij_InitLineInfo(&line_info);
            M3dZone_LineToItem(&line_info, 1);
            if (line_info.pItem != 0)
            {
                // Without Y.
                line_info.EndCoords.vz = z;
                line_info.EndCoords.vy = mPos.vy;
                M3dColij_InitLineInfo(&line_info);
                M3dZone_LineToItem(&line_info, 1);
                if (line_info.pItem != 0)
                {
                    // X alone.
                    line_info.EndCoords.vx = x;
                    line_info.EndCoords.vy = mPos.vy;
                    line_info.EndCoords.vz = mPos.vz;
                    M3dColij_InitLineInfo(&line_info);
                    M3dZone_LineToItem(&line_info, 1);
                    if (line_info.pItem != 0)
                    {
                        // Z alone.
                        line_info.EndCoords.vx = mPos.vx;
                        line_info.EndCoords.vy = mPos.vy;
                        line_info.EndCoords.vz = z;
                        M3dColij_InitLineInfo(&line_info);
                        M3dZone_LineToItem(&line_info, 1);
                        if (line_info.pItem != 0)
                        {
                            // Y alone.
                            line_info.EndCoords.vx = mPos.vx;
                            line_info.EndCoords.vy = y;
                            line_info.EndCoords.vz = mPos.vz;
                            M3dColij_InitLineInfo(&line_info);
                            M3dZone_LineToItem(&line_info, 1);
                            if (line_info.pItem != 0)
                            {
                                // Every way is blocked: stay.
                                line_info.EndCoords.vy = mPos.vy;
                            }
                        }
                    }
                }
            }
        }
    }

    BulletCollisionCheck = OldBul;
    mPos.vx = line_info.EndCoords.vx;
    mPos.vy = line_info.EndCoords.vy;
    mPos.vz = line_info.EndCoords.vz;
}

/**
 * Play the truck squeak when a lean animation reaches its full lean.  It plays
 * once per lean (the latch is cleared when left and right are released) and
 * not at all while the skater is almost stationary.
 */
void CBruce::HandleTruckSqueakSound()
{
    Sint32 stopped = 0;
    if ((mVel.vx >> FRACBITS) >= -1 && (mVel.vx >> FRACBITS) <= 1
        && (mVel.vz >> FRACBITS) <= 1 && (mVel.vz >> FRACBITS) >= -1)
        stopped = 1;
    if (mTruckSqueak || stopped)
        return;
    SFX_PlayX(SND_TRUCKSQUEAK, NormalSoundVolume, 0);
    mTruckSqueak = 1;
}

/** Share of the forward velocity, in 4096ths, that is taken from the acceleration. */
enum { RollingDrag = 8, TooFastDrag = 82, GrassDrag = 120, WaterDrag = 120, DirtDrag = 180, ManualDrag = 20 };

/** Up counts as held, and lets him leave an invisible face, from this many frames on. */
enum { JustUpFrames = 5 };

/**
 * Move the skater over the ground or an invisible face: bounce him off walls, put him
 * on the surface or let him off it, and set the gravity along it and the drag.
 */
void CBruce::DoOnGroundPhysics()
{
    Sint32 NewMag;
    CVector vMovement;
    CVector InplaneGravity;
    Sint32 Speed;
    Sint32 TurnAngle;
    Sint32 dot;
    SLineInfo line_info;
    Sint32 OnInvisible = mPhysicsState == PHYSICS_ON_INVISIBLE;
    Sint32 AutoKickEnabled;
    CVector Gravity;






    if (XFrames - mLandedTime > 20 && GState != 1)
        MaybeManual(15, 1);


    mLastGroundPos = mPos;


    if (GGame != GAME_HORSE)
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex];
    else
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex ^ GHorsePlayer];


    Gravity.Set(0, GROUND_GRAVITY, 0);

    if (mPhysicsState == PHYSICS_ON_GROUND)
        mFlipAngle = 0;

    DoTerrainEffects();





    CVector Old = mPos; // Nothing uses this.

    mPos += ((mVel * TimeScale) >> TimeScaleShift)
        + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);

    Platform_HandleBounce(this);

    if (!OnInvisible
        && mInBail == 0
        && FlipToVelocity() != 0
        && mPhysicsState == PHYSICS_ON_GROUND
        && XFrames - mLandedTime > 5
        && mManual != 0)
    {




        EndManual();
        Debug_RunAnim(SKATER_ANIM_LAND, __LINE__);
    }









    if (mFlipNum != 0
        || mTapTurn != 0
        || mNoSpin != 0)
    {
        mAutoTurn = 0;
    }

    TurnAngle = mLeanAngle >> FRACBITS;
    mFallLineAdjustment = 0;
    if (mAutoTurn != 0)
    {
        if (TurnAngle == 0)
        {
            AlignToFallLine(GroundFallLinePull);
        }
        else
        {
            if (mPad->Square.Pressed != 0 || mPad->Circle.Pressed != 0)
            {
                mAutoTurn--;
            }
            else
            {
                mAutoTurn -= AutoTurnStep;
                if (mAutoTurn < 0)
                    mAutoTurn = 0;
            }
        }
        TurnAngle += mFallLineAdjustment;
    }
    else
    {
        mAutoTurn = 0;
    }

    RotateHeadingAndVelocity((TurnAngle * TimeScale) >> TimeScaleShift, !OnInvisible, 0);





    if (mManual == 0)
        mTallyAngles += (TurnAngle * TimeScale) >> TimeScaleShift;

    if (mTallyAngles >= HalfTurn)
    {
        mTallyAngles -= HalfTurn;
        if (mNoSpinScore == 0)
            mNum180Spins++;
    }
    if (mTallyAngles <= -HalfTurn)
    {
        mTallyAngles += HalfTurn;
        if (mNoSpinScore == 0)
            mNum180Spins++;
    }






    COPYVEC(line_info.StartCoords, mOldPos);
    COPYVEC(line_info.EndCoords, mPos);

    vMovement = mPos - mOldPos;

    if (vMovement != ZeroVector)
    {
        Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));


        if (Speed < (mInBail ? BailProbeDistance : ProbeDistance))
        {



            if (Speed < MinProbeSpeed)
                Speed = MinProbeSpeed;


            line_info.EndCoords.vx = PHYSICS_PROBE_END(mOldPos.vx, vMovement.vx, Speed, mInBail);
            line_info.EndCoords.vy = PHYSICS_PROBE_END(mOldPos.vy, vMovement.vy, Speed, mInBail);
            line_info.EndCoords.vz = PHYSICS_PROBE_END(mOldPos.vz, vMovement.vz, Speed, mInBail);
        }





        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        GetFaceFlags(&line_info);



        if (line_info.pItem != 0
            && Face_Skateable == 0
            && Face_WallRide == 0
            && Face_Air == 0)
        {
                mPos = mOldPos;

                Sint32 TurnAway = 0;
                if (mAnim != SKATER_ANIM_FLAIL_HIT_BACK
                    && mInBail == 0
                    && mDoingWhatTrick == 0)
                {
                    CVector WallFloorNormal;
                    COPYVEC(WallFloorNormal, line_info.Normal);
                    if (Mips_CVecDotProd(&WallFloorNormal,
                            &mFront) > WallBounceDot)
                    {
                        EndManual();
                        Debug_RunAnim(SKATER_ANIM_FLAIL_HIT_BACK, __LINE__);
                        TurnAway = WallBounceTurn;
                        SFX_Grunt(this);
                    }
                }





                ReflectHeadingVelocityInPlane(line_info.Normal, TurnAway);
        }
        else if (line_info.pItem != 0 && (Face_Air == 0 || Face_Visible != 0))
        {
                CVector WallFloorNormal;

                COPYVEC(WallFloorNormal, line_info.Normal);
                Sint32 UpDot = Mips_CVecDotProd(&WallFloorNormal, &mUp);



                if (UpDot > -FrontWallDot && UpDot < FrontWallDot)
                {




                    if (-line_info.Normal.vy > Abs(line_info.Normal.vx)
                        && -line_info.Normal.vy > Abs(line_info.Normal.vz))
                    {
                        MoveOriginTo(line_info.Position.vx + line_info.Normal.vx * GROUND_OFFSET,
                            line_info.Position.vy + line_info.Normal.vy * GROUND_OFFSET,
                            line_info.Position.vz + line_info.Normal.vz * GROUND_OFFSET);
                        mSameNormal = 0;
                        COPYVEC(mNormal, line_info.Normal);
                        OrientToNormal();


                        if (mPhysicsState == PHYSICS_ON_INVISIBLE)
                        {





                            COPYVEC(mNormal, line_info.Normal);
                            COPYVEC(mOldNormal, line_info.Normal);
                            mSameNormal = SettledNormalFrames;
                            ProjectCVectorToPlane(&mFront, line_info.Normal);
                            M3dUtils_NormaliseVector(&mFront);
                            COPYVEC(mUp, line_info.Normal);

                            gte_ldopv1(&mFront);
                            gte_ldopv2(&mUp);
                            gte_op12();
                            gte_stlvnl(&mRight);
                            RotMatrixFromFRUVectors();
                        }
                        StateTransition(PHYSICS_ON_GROUND, __LINE__);
                    }
                    else
                    {

                        mPos = mOldPos;
                        CVector OldVel = mVel;
                        Sint32 TurnAway = 0;

                        if (mAnim != SKATER_ANIM_FLAIL_HIT_BACK
                            && OldVel.Length() > WallBounceSpeed && mInBail == 0
                            && mDoingWhatTrick == 0)
                        {
                            CVector WallFloorNormal;
                            COPYVEC(WallFloorNormal, line_info.Normal);
                            if (Mips_CVecDotProd(&WallFloorNormal,
                                    &mFront) > WallBounceDot)
                            {
                                EndManual();
                                Debug_RunAnim(SKATER_ANIM_FLAIL_HIT_BACK, __LINE__);
                                SFX_Grunt(this);
                                TurnAway = WallBounceTurn;
                            }
                        }












                        ReflectHeadingVelocityInPlane(line_info.Normal, TurnAway);
                    }
                }
                else if (line_info.Distance <= (Speed >> FRACBITS))
                {
                    MoveOriginTo(line_info.Position.vx + line_info.Normal.vx * GROUND_OFFSET,
                        line_info.Position.vy + line_info.Normal.vy * GROUND_OFFSET,
                        line_info.Position.vz + line_info.Normal.vz * GROUND_OFFSET);

                    if (line_info.Normal.vx == mNormal.vx
                        && line_info.Normal.vy == mNormal.vy
                        && line_info.Normal.vz == mNormal.vz)
                        mSameNormal++;
                    else
                    {
                        mSameNormal = 0;
                        COPYVEC(mNormal, line_info.Normal);
                    }
                    OrientToNormal();
                }
        }
    }






    NewMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));


    if (SKATER_SPEED_LIMIT(this, BaseSpeedPoints) < NewMag)
        mTooFast = 1;
    else
        mTooFast = 0;




    FRUVectorsFromRotMatrix();















    line_info.StartCoords.vx = mPos.vx + mUp.vx * SurfaceProbeHeight;
    line_info.StartCoords.vy = mPos.vy + mUp.vy * SurfaceProbeHeight;
    line_info.StartCoords.vz = mPos.vz + mUp.vz * SurfaceProbeHeight;





    line_info.EndCoords.vx = line_info.StartCoords.vx - mUp.vx * GroundProbeDepth;
    line_info.EndCoords.vy = line_info.StartCoords.vy - mUp.vy * GroundProbeDepth;
    line_info.EndCoords.vz = line_info.StartCoords.vz - mUp.vz * GroundProbeDepth;




    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);


    if (line_info.pItem != 0)
        mTerrain = Face_Terrain;


    if (line_info.pItem != 0 && Face_Skateable == 0
        && Face_WallRide == 0
        && Face_Air == 0)
    {
        StateTransition(PHYSICS_IN_AIR, __LINE__);
    }

    else if (line_info.pItem != 0)
    {
        Sint32 d = line_info.Distance;
        Sint32 CheckDist;

        if (mPhysicsState == PHYSICS_ON_INVISIBLE)
        {
            mWasAir = AirReach;
            CheckDist = InvisibleContactDistance;
        }
        else
            CheckDist = mWasAir + SurfaceContactDistance;

        if (CheckDist < d && mPad->Up.Pressed != 0)
        {
            CVector TmpCV;



            COPYVEC(TmpCV, line_info.Normal);
            CVector LastNormal;
            COPYVEC(LastNormal, mNormal);
            dot = Mips_CVecDotProd(&LastNormal, &TmpCV);




            if (dot > 0 && dot < SharpEdgeDot)
                CheckDist *= 2;
        }



        if (CheckDist >= d)
        {


            mIsOnTaggedPoly = M3dFace_SurfaceFlags(line_info.pFace) & FU_STICKTOTAGGED;


            CVector Orig = mPos;



            MoveOriginTo(line_info.Position.vx + mUp.vx * GROUND_OFFSET,
                line_info.Position.vy + mUp.vy * GROUND_OFFSET,
                line_info.Position.vz + mUp.vz * GROUND_OFFSET);



            CVector Move = Orig - mPos;
            if (Mips_CVecDotProd(&Move, &Move) < ONE)
            {



                mPos = Orig;
            }


            if (Face_Air != 0)
            {
                if (mPhysicsState != PHYSICS_ON_INVISIBLE)
                {


                    if (mJustUp != 0
                        && XFrames - mJustUp >= JustUpFrames
                        && Face_Visible == 0
                        && mInBail == 0)
                    {


                        SVECTOR Push = line_info.Normal;
                        mVel.vx -= Mips_FixMul(Push.vx, NewMag / 4);
                        mVel.vz -= Mips_FixMul(Push.vz, NewMag / 4);

                        mVel.vy /= 2;


                        if (mPhysicsState == PHYSICS_ON_GROUND)
                        {
                            mNum180Spins = 0;
                            mTallyAngles = 0;
                        }

                        StateTransition(PHYSICS_IN_AIR, __LINE__);
                        Trick_TakeOff();
                        mIsOnTaggedPoly = 0;
                        Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
                        mManIsJumping = 1;
                    }
                    else
                    {
                        if (mManIsJumping == 0
                            && mInBail == 0)
                        {
                            Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
                            mManIsJumping = 1;
                        }

                        Trick_TakeOff();
                        mTallyAngles = 0;
                        mNum180Spins = 0;
                        StateTransition(PHYSICS_ON_INVISIBLE, __LINE__);
                    }
                }
                else
                {
                    CVector NewNormal;

                    COPYVEC(NewNormal, line_info.Normal);

                    CVector VelNormal;
                    VelNormal = mVel;
                    M3dUtils_NormaliseVector(&VelNormal);

                    // Utils_ArcCos(0) stops one step short of a quarter turn.
                    // Sliding parallel to a face should add no air snap.
                    Sint32 Angle = Utils_ArcCos(Mips_CVecDotProd(&VelNormal, &NewNormal))
                        - (QuarterTurn - 1);
                    if (Abs(Angle) > 2 &&
                        (Angle < 0 ? -1 : 1) != (mTotalAirSnap < 0 ? -1 : 1))
                        mTotalAirSnap = Angle;
                    else
                        mTotalAirSnap += Angle;
                    if (mTotalAirSnap < -QuarterTurn)
                    {
                        StateTransition(PHYSICS_IN_AIR, __LINE__);
                    }
                }
            }



            else if (Face_Skateable != 0)
            {
                Sint32 UpDot;

                if (mPhysicsState == PHYSICS_ON_GROUND)
                {
                    CVector TmpCV;




                    COPYVEC(TmpCV, line_info.Normal);
                    CVector LastNormal;
                    COPYVEC(LastNormal, mNormal);
                    UpDot = Mips_CVecDotProd(&LastNormal, &TmpCV);

                    dot = Mips_CVecDotProd(&mFront, &TmpCV);









                    if (dot < 0
                        && mVel.vy <= 0
                        && UpDot > 0
                        && UpDot < SkateOffDot)
                    {









                        SkateOffGround();
                    }
                }
                else if (mPhysicsState != PHYSICS_STOPPED)
                {
                    HandleBailPerpendicular(line_info.Normal);
                    StateTransition(PHYSICS_ON_GROUND, __LINE__);
                    mLandedTime = XFrames;
                }
                else
                {

                    mVel.vx = 0;
                    mVel.vy = 0;
                    mVel.vz = 0;
                }



                if (!OnInvisible)
                {
                    mLastSItem = line_info.pItem;
                    mLastPSX = PSXRegion[mLastSItem->Region].pPSX;
                }
            }
            else
            {



                SkateOffGround();
            }





            if (mPhysicsState != PHYSICS_IN_AIR)
            {
                if (line_info.Normal.vx == mNormal.vx
                    && line_info.Normal.vy == mNormal.vy
                    && line_info.Normal.vz == mNormal.vz)
                    mSameNormal++;
                else
                {
                    mSameNormal = 0;
                    COPYVEC(mNormal, line_info.Normal);
                }
                OrientToNormal();
            }





        }
        else
        {
            mIsOnTaggedPoly = M3dFace_SurfaceFlags(line_info.pFace) & FU_STICKTOTAGGED;







            SkateOffGround();
        }
    }
    else
    {






        SkateOffGround();
    }








    if (mPhysicsState != PHYSICS_IN_AIR && line_info.pItem != 0)
    {



        if (mPhysicsState == PHYSICS_ON_INVISIBLE)
            InplaneGravity = mAirGravity;
        else
            InplaneGravity.Set(0, GROUND_GRAVITY, 0);


        ProjectCVectorToPlane(&InplaneGravity, line_info.Normal);

        mAcc += InplaneGravity;






        if (mPhysicsState != PHYSICS_ON_INVISIBLE)
            mLastFallLine = InplaneGravity;

        mLastPolyNormal = line_info.Normal;









        CVectorRotateToPlane(
            &mVel, &line_info.Normal, &mVel);
    }
    else
    {

        mAcc += Gravity;
    }





    if (mPhysicsState != PHYSICS_ON_INVISIBLE && mInBail == 0)
    {



        CVector SideVelocity;
        dot = Mips_CVecDotProd(&mVel, &mRight);
        SideVelocity.vx = Mips_FixMul(dot, mRight.vx);
        SideVelocity.vy = Mips_FixMul(dot, mRight.vy);
        SideVelocity.vz = Mips_FixMul(dot, mRight.vz);


        mVel -= SideVelocity;









        CVector ForwardsVelocity;
        dot = Mips_CVecDotProd(&mVel, &mFront);
        ForwardsVelocity.vx = Mips_FixMul(dot, mFront.vx);
        ForwardsVelocity.vy = Mips_FixMul(dot, mFront.vy);
        ForwardsVelocity.vz = Mips_FixMul(dot, mFront.vz);

        if (mTooFast == 0)
        {

            if (AutoKickEnabled != 0)
            {
                mAcc.vx -= Mips_FixMul(RollingDrag, ForwardsVelocity.vx);
                mAcc.vy -= Mips_FixMul(RollingDrag, ForwardsVelocity.vy);
                mAcc.vz -= Mips_FixMul(RollingDrag, ForwardsVelocity.vz);
            }
        }
        else
        {
            mAcc.vx -= Mips_FixMul(TooFastDrag, ForwardsVelocity.vx);
            mAcc.vy -= Mips_FixMul(TooFastDrag, ForwardsVelocity.vy);
            mAcc.vz -= Mips_FixMul(TooFastDrag, ForwardsVelocity.vz);
        }

        if (mTerrain == GrassTerrain)
        {
            mAcc.vx -= Mips_FixMul(GrassDrag, ForwardsVelocity.vx);
            mAcc.vy -= Mips_FixMul(GrassDrag, ForwardsVelocity.vy);
            mAcc.vz -= Mips_FixMul(GrassDrag, ForwardsVelocity.vz);
        }

        if (mTerrain == WaterTerrain)
        {
            mAcc.vx -= Mips_FixMul(WaterDrag, ForwardsVelocity.vx);
            mAcc.vy -= Mips_FixMul(WaterDrag, ForwardsVelocity.vy);
            mAcc.vz -= Mips_FixMul(WaterDrag, ForwardsVelocity.vz);
        }

        if (mTerrain == DirtTerrain)
        {
            mAcc.vx -= Mips_FixMul(DirtDrag, ForwardsVelocity.vx);
            mAcc.vy -= Mips_FixMul(DirtDrag, ForwardsVelocity.vy);
            mAcc.vz -= Mips_FixMul(DirtDrag, ForwardsVelocity.vz);
        }

        if (mManual != 0)
        {
            mAcc.vx -= Mips_FixMul(ManualDrag, ForwardsVelocity.vx);
            mAcc.vy -= Mips_FixMul(ManualDrag, ForwardsVelocity.vy);
            mAcc.vz -= Mips_FixMul(ManualDrag, ForwardsVelocity.vz);
        }
    }
}

/** Dot of his up axis with the surface's normal, and with straight up, below which a skater bails. */
enum { LeanBailDot = 2000 };











































/**
 * An arc cosine that was never written. Only frug, in SHELL.cpp, calls it.
 *
 * @param a The cosine. Not used.
 * @return Always 0.
 */
Sint32 arccos(Sint32 a)
{
    return 0;
}

/**
 * Bail when the skater's up axis leans too far from the supplied surface
 * normal and he is not standing upright, then pitch him onto the surface (his
 * front becomes his old down and his up his old front) and give him a small
 * horizontal velocity against the new front.  Not checked while bailing or on
 * an invisible face.
 *
 * @param Normal     Surface normal used for the lean test.
 */
void CBruce::HandleLeaningBail(SVECTOR Normal)
{
    CVector TmpCV;
    if (mInBail == 0 && mPhysicsState != PHYSICS_ON_INVISIBLE)
    {
        COPYVEC(TmpCV, Normal);

        if (Mips_CVecDotProd(&mUp, &TmpCV) < LeanBailDot
            && mUp.vy > -LeanBailDot)
        {
            Bail(LeanBailScript, DO_LIMIT);





            CVector Temp = mFront;
            mFront = -mUp;
            mUp = Temp;

            RotMatrixFromFRUVectors();

            mVel = -mFront * 10;
            mVel.vy = 0;
        }
    }
}


/**
 * React to the skater hitting a face flagged as air.  If he can stick to
 * invisible faces he enters PHYSICS_ON_INVISIBLE, unless the face is not
 * visible and up has been held for 5 or more frames.  Otherwise he goes
 * airborne, holding up takes a quarter of his speed off his horizontal
 * velocity along the face normal, and a take-off with the default airborne
 * animation starts unless he is already jumping and doing a trick.
 *
 * @param line_info  Collision query containing the face normal.
 */
void CBruce::HitAirPoly(SLineInfo &line_info)
{
    Sint32 NewMag;

    if (mStickToInvisible != 0
        && (mJustUp == 0
            || (XFrames - mJustUp) < JustUpFrames
            || Face_Visible != 0))
    {
        StateTransition(PHYSICS_ON_INVISIBLE, __LINE__);
    }
    else
    {



        StateTransition(PHYSICS_IN_AIR, __LINE__);

        if (mPad->Up.Pressed != 0
            || mAY < -ANALOGTRICKZONE)
        {
            NewMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
            SVECTOR Push = line_info.Normal;
            mVel.vx -= Mips_FixMul(Push.vx, NewMag / 4);
            mVel.vz -= Mips_FixMul(Push.vz, NewMag / 4);
        }

        mIsOnTaggedPoly = 0;
        if (mManIsJumping == 0 || mDoingATrick == 0)
        {






            Trick_TakeOff();
            Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
            mManIsJumping = 1;
        }
    }
}







/**
 * Start a manual if the recent button events end in up then down (manual,
 * mManual 1) or down then up (nose manual, mManual 2).  The two events are
 * consumed, the balance lean is seeded from the balance stat, and on the
 * ground the matching animation starts.  Ignored while bailing,
 * powersliding, already in a manual or on an invisible face.
 *
 * @param Time  Maximum age, in frames, of the button presses that count.
 * @param FromGround  Nonzero when starting from the ground, which also clears
 *                    the spin tally.
 */
void CBruce::MaybeManual(Sint32 Time, Sint32 FromGround)
{
    if (mInBail == 0 && mAnim != SKATER_ANIM_CESS_SLIDE && mManual == 0
        && mPhysicsState != PHYSICS_ON_INVISIBLE)
    {
        Sint32 Direction;
        Sint32 OtherDirection;

        /* Walk back through the input ring for a matching up/down pair. */
        Sint32 LastEvent = mEventQueuePos - 1;
        Sint32 FoundFirst = 0;
        if (LastEvent < 0)
            LastEvent = MAX_EVENT - 1;


        Sint32 FirstEvent = -1;
        Sint32 Event = GetPreviousPressedEvent(LastEvent, 0, Time, LastEvent);

        while (Event >= 0)
        {
            if (FoundFirst == 0)
            {
                // The most recent press must be up or down to start a pair.
                if (mEventQueue[Event].Button < PAD_U || mEventQueue[Event].Button > PAD_D)
                    break;
                Direction = mEventQueue[Event].Button;
                OtherDirection = PAD_U;
                if (Direction == PAD_U)
                    OtherDirection = PAD_D;
                FoundFirst = 1;

                FirstEvent = Event;
            }
            else
            {
                if (mEventQueue[Event].Button == OtherDirection)
                {
                    mManual = OtherDirection == PAD_U ? ManualOnTail : ManualOnNose;






                    if (FromGround != 0)
                    {
                        mNum180Spins = 0;
                        mTallyAngles = 0;
                    }

                    if (mNum180Spins == 0)
                        mPerfectLanding = 0;
                    mEventQueue[FirstEvent].Button = 0;
                    mEventQueue[Event].Button = 0;
                }
                break;
            }


            Event = GetPreviousPressedEvent(Event, 1, Time, LastEvent);
        }

        if (mManual == 0)
            return;

        mManualPos = mPos;
        mManualReleasedLR = 0;

























        // Keep any stronger lean in the requested direction before damping.
        if (mManual == ManualOnTail)
        {
            if (mManualLeanDir < BALANCE_STAT(this) * 30)
                mManualLeanDir = BALANCE_STAT(this) * 30;
        }
        else if (mManualLeanDir > -(BALANCE_STAT(this) * 30))
        {
            mManualLeanDir = -(BALANCE_STAT(this) * 30);
        }

        mManualLeanDir = mManualLeanDir * (100 - BALANCE_STAT(this) * 15) / 100 * (mManualTime + 60) / 80;

        mManualLean += mManualCheese * (mManualLean < 0 ? -1 : 1);
        mManualLean = Abs(mManualLean) * (mManualLeanDir < 0 ? -1 : 1);
        mManualCheese = MANUAL_CHEESE;











        if (mPhysicsState == PHYSICS_ON_GROUND)
        {
            if (mManual == ManualOnTail)
                Debug_RunAnim(ANIM_MANUAL, __LINE__);
            else
                Debug_RunAnim(ANIM_NOSEBALANCE, __LINE__);
        }
        else
        {
            printf("Need manual anim!!!!!!!!!!!!!!!!!!!!!!!\n");
        }
    }
}




















/**
 * Move the airborne skater one frame, turn him by the pitch and lean angles,
 * then check the line he moved along. With Triangle a wall starts a wall ride, or a
 * bail if a trick is not finished, the wall leans over him, he meets it too squarely
 * or it comes too soon after the last one. A skateable or air face is a landing, and
 * anything else turns him off the surface. In the first 30 frames of a jump that
 * sticks to invisible faces, a second short line below the board catches air
 * faces that the first one missed.
 */
void CBruce::DoInAirPhysics()
{
    enum {
        WALLRIDE_RELEASE_WINDOW = 20,
        WALLRIDE_DELAY = 40,
        WALLRIDE_APPROACH_LIMIT = 3547,
        MANUAL_DOUBLE_TAP_TIME = 40,
        DEFLECTION_ANGLE = FullTurn / 16,
        DEFLECTION_SPEED = 2 * ONE,
        STICK_TO_FRAMES = 30
    };
    CVector vMovement;
    Sint32 Speed;
    Sint32 TurnAngle;
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;
    SLineInfo line_info;
    CVector Old = mPos; // Nothing uses this.

    mPos += ((mVel * TimeScale) >> TimeScaleShift)
        + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);

    Platform_HandleBounce(this);



    if (mPitchAngle != 0)
    {
        VECTOR zero;
        VECTOR v;
        VECTOR v2;
        VECTOR v3;

        zero.vx = zero.vy = zero.vz = 0;
        TransMatrix(&mRotationMatrix, &zero);
        TransMatrix(&SurfaceRotMatrix, &zero);


        v.vx = 0;
        v.vy = SpinPivotHeight;
        v.vz = 0;
        ApplyMatrixLV(&mRotationMatrix, &v, &v2);

        RotAngle.vy = RotAngle.vz = 0;
        RotAngle.vx = mPitchAngle & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        ApplyMatrixLV(&mRotationMatrix, &v, &v3);




        mPos.vx = mPos.vx + v2.vx - v3.vx;
        mPos.vy = mPos.vy + v2.vy - v3.vy;
        mPos.vz = mPos.vz + v2.vz - v3.vz;
    }

    // The speed is not looked at after this.
    vMovement = mPos - mOldPos;




    Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));

    if (Speed > SKATER_SPEED_LIMIT(this, BaseSpeedPoints))
        Speed = SKATER_SPEED_LIMIT(this, BaseSpeedPoints);


    TurnAngle = mLeanAngle >> FRACBITS;

    // Nothing uses this product, here and in DoWallRidePhysics.
    Mips_FixMul(TurnAngle, 3 * ONE / 4);







    if (TurnAngle != 0)
    {




        RotAngle.vx = RotAngle.vz = 0;
        RotAngle.vy = TurnAngle & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);


        mTallyAngles += TurnAngle;
        if (mTallyAngles >= HalfTurn)
        {
            mTallyAngles -= HalfTurn;
            if (mNoSpinScore == 0)
                mNum180Spins++;
        }
        if (mTallyAngles <= -HalfTurn)
        {
            mTallyAngles += HalfTurn;
            if (mNoSpinScore == 0)
                mNum180Spins++;
        }
    }





    if (mPhysicsState != PHYSICS_ON_INVISIBLE)
        UprightSideways();








    COPYVEC(line_info.StartCoords, mOldPos);
    COPYVEC(line_info.EndCoords, mPos);
    vMovement = mPos - mOldPos;



























    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);



    if (line_info.pItem != 0
        && Face_Air != 0
        && Face_Visible == 0
        && mPhysicsState != PHYSICS_IN_AIR_STICK_TO)
    {
        BulletCollisionCheck = 1;
        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        GetFaceFlags(&line_info);
        BulletCollisionCheck = 0;
    }







    if (line_info.pItem != 0)
    {

        if ((Face_Skateable == 0 || (Face_Air != 0 && Face_Visible != 0))
            && Face_WallRide != 0
            && mInBail == 0
            && (mPad->Triangle.Pressed != 0
                || mPad->Triangle.ReleasedTime < WALLRIDE_RELEASE_WINDOW))
        {






            Sint32 TooFlat = line_info.Normal.vy >= DownwardNormalLimit;






            CVector UnitVel = mVel;
            UnitVel.vy = 0;
            M3dUtils_NormaliseVector(&UnitVel);


            CVector FaceNormal;
            FaceNormal.vx = line_info.Normal.vx;
            FaceNormal.vy = 0;
            FaceNormal.vz = line_info.Normal.vz;
            M3dUtils_NormaliseVector(&FaceNormal);



            Sint32 VelNormal = Mips_CVecDotProd(&FaceNormal, &UnitVel);









            if (!TooFlat
                && Abs(VelNormal) < WALLRIDE_APPROACH_LIMIT
                && XFrames - mWallrideTime > WALLRIDE_DELAY)
            {

















                if (mDoingATrick != 0
                    && mCanStartNextTrick == 0
                    && mFrame < 10000)
                {


                    Bail(DefaultBailScript, DO_LIMIT);
                    mTrickBails++;
                }
                else
                {
                    mCanStartNextTrick = 1;
                }

                if (mInBail == 0)
                {

                    FrigDarkenObject();

                    StateTransition(PHYSICS_IN_WALLRIDE, __LINE__);
                    SFX_PlayX(SND_WALLIN, NormalSoundVolume, 0);

                    mWallrideTime = XFrames;
                    MoveOriginTo(line_info.Position.vx + line_info.Normal.vx * GROUND_OFFSET,
                        line_info.Position.vy + line_info.Normal.vy * GROUND_OFFSET,
                        line_info.Position.vz + line_info.Normal.vz * GROUND_OFFSET);
                    ProjectCVectorToPlane(&mFront, line_info.Normal);
                    M3dUtils_NormaliseVector(&mFront);
                    COPYVEC(mUp, line_info.Normal);
                    gte_ldopv1(&mFront);
                    gte_ldopv2(&mUp);
                    gte_op12();
                    gte_stlvnl(&mRight);

                    RotMatrixFromFRUVectors();


                    FlipToVelocity();

                    mSameNormal = 0;
                    COPYVEC(mNormal, line_info.Normal);
                    COPYVEC(mOldNormal, line_info.Normal);

                    ProjectCVectorToPlane(&mVel, line_info.Normal);



                    gte_ldopv1(&WorldUp);
                    gte_ldopv2(&mUp);
                    gte_op12();
                    CVector WallRight;
                    gte_stlvnl(&WallRight);
                    RotMatrixFromFRUVectors();

                    // Mirroring exchanges the two wall-ride animations.
                    if (mExtraFlags & CSuper::EXTRAFLAGS_FLIPANIM)
                    {
                        if (Mips_CVecDotProd(&WallRight, &mVel) >= 0)
                            Debug_RunAnim(SKATER_ANIM_WALLRIDE_LEFT, __LINE__);
                        else


                            Debug_RunAnim(SKATER_ANIM_WALLRIDE_RIGHT, __LINE__);
                    }
                    else
                    {


                        if (Mips_CVecDotProd(&WallRight, &mVel) >= 0)
                            Debug_RunAnim(SKATER_ANIM_WALLRIDE_RIGHT, __LINE__);
                        else


                            Debug_RunAnim(SKATER_ANIM_WALLRIDE_LEFT, __LINE__);
                    }
                }
                else
                {



                    mPos = mOldPos;
                }
            }
            else
            {



                mPos = mOldPos;

                printf("...............New Bail..............\n");



















                Bail(DefaultBailScript, DO_LIMIT);
            }
        }
        else
        {
            if (Face_Skateable == 0
                && (Face_Air == 0 || mPhysicsState != PHYSICS_IN_AIR_STICK_TO))
            {


                switch (Face_Terrain)
                {
                case 7:
                    SFX_PlayX(SND_FENCEHIT2, NormalSoundVolume, 0);
                    break;
                case 9:




                    if (GLevel == RoswellLevel)
                        SFX_PlayX(SND_BUMP_TERRAIN9_ROSWELL, NormalSoundVolume, 0);
                    else
                        SFX_PlayX(SND_SMACKMETAL, NormalSoundVolume, 0);
                    break;
                }











                if (mDontStickTimer != 0)
                {


                    mDontStickTimer = DeflectedNoRailFrames;

                    RotateHeadingAndVelocity(
                        Rnd(2) * (2 * DEFLECTION_ANGLE) - DEFLECTION_ANGLE, 1, 0);
                }






                mNormal.vx = 0;
                mNormal.vy = -ONE;
                mNormal.vz = 0;
                COPYVEC(mOldNormal, mNormal);
                mSameNormal = 0;
                OrientToNormal();


                mNoTrick = DeflectedNoTrickFrames;


                MoveOriginTo(
                    line_info.Position.vx + line_info.Normal.vx,
                    line_info.Position.vy + line_info.Normal.vy,
                    line_info.Position.vz + line_info.Normal.vz);
                mNoTrick = DeflectedNoTrickFrames;



                StateTransition(PHYSICS_IN_AIR, __LINE__);

                mManIsJumping = 1;
                ReflectHeadingVelocityInPlane(line_info.Normal, 0);

                mVel.vx += line_info.Normal.vx / 4;
                mVel.vy += line_info.Normal.vy / 4;
                mVel.vz += line_info.Normal.vz / 4;





                if (Rnd(3) == 0)
                {



                    mVel.vx += Rnd(2 * DEFLECTION_SPEED) - DEFLECTION_SPEED;
                    mVel.vz += Rnd(2 * DEFLECTION_SPEED) - DEFLECTION_SPEED;
                }















                return;
            }
            else
            {
                MoveOriginTo(line_info.Position.vx + line_info.Normal.vx * GROUND_OFFSET,
                    line_info.Position.vy + line_info.Normal.vy * GROUND_OFFSET,
                    line_info.Position.vz + line_info.Normal.vz * GROUND_OFFSET);
                if (mInBail == 0 && Face_Air != 0)
                {









                    HitAirPoly(line_info);
                }
                else
                {



                    mLeanAngle = 0;
                    mpRailTrickQueued = 0;


                    if (mPhysicsState != PHYSICS_IN_AIR_STICK_TO
                        || XFrames - mJumpFrame > STICK_TO_FRAMES)
                    {



                        mTerrain = Face_Terrain;
                        StateTransition(PHYSICS_ON_GROUND, __LINE__);

                        if (mInBail == 0)
                        {
                            HandleBailPerpendicular(line_info.Normal);
                            HandleLeaningBail(line_info.Normal);
                            HandleBailOnLanding(__LINE__);

                            MaybeManual(MANUAL_DOUBLE_TAP_TIME, 0);
                        }

                        mLandedTime = XFrames;
                    }
                }
            }









































            mIsOnTaggedPoly = M3dFace_SurfaceFlags(line_info.pFace) & FU_STICKTOTAGGED;

            if (mPhysicsState != PHYSICS_IN_AIR)
            {

                ProjectCVectorToPlane(&mVel, line_info.Normal);




                COPYVEC(mNormal, line_info.Normal);
                COPYVEC(mOldNormal, line_info.Normal);
                mSameNormal = 0;
                OrientToNormal();
            }
        }
    }
    else
    {


        mAcc += mAirGravity;
    }


    if (mVel.vy < 0
        && mPhysicsState == PHYSICS_IN_AIR_STICK_TO
        && XFrames - mJumpFrame < STICK_TO_FRAMES
        && mInBail == 0)
    {
        line_info.StartCoords.vx = mPos.vx;
        line_info.StartCoords.vy = mPos.vy;
        line_info.StartCoords.vz = mPos.vz;
        line_info.EndCoords.vx = line_info.StartCoords.vx - mUp.vx * ShortProbeDepth;
        line_info.EndCoords.vy = line_info.StartCoords.vy - mUp.vy * ShortProbeDepth;
        line_info.EndCoords.vz = line_info.StartCoords.vz - mUp.vz * ShortProbeDepth;
        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        GetFaceFlags(&line_info);

        if (line_info.pItem != 0 && Face_Air != 0)
            HitAirPoly(line_info);
    }
}

/** Ollie strength uses the skater's toughness and the board's ollie stat. */
#define PHYSICS_OLLIE_STAT(skater) SKATER_STAT(skater, Toughness, ollie)
#define PHYSICS_AIR_STAT(skater) SKATER_STAT(skater, Air, air)

/** Jump charge time depends on both stats. Launch strength uses one of them. */
#define FRAMES_TO_MAX_JUMP_STRENGTH(skater) \
    (15 - (PHYSICS_OLLIE_STAT(skater) + PHYSICS_AIR_STAT(skater)) / 2)
#define JUMPMIN(stat) (18 - (10 - (stat)) / 3)
#define JUMPMAX(stat) (32 - (10 - (stat)) / 2)

/** Apply the charged jump using the air or ollie stat for this surface. */
#define PHYSICS_JUMP_BOOST(skater, stat)                                  \
    ((((skater)->mJumpStrength *                                          \
       ((JUMPMAX(stat) - JUMPMIN(stat)) << 10))                           \
      / FRAMES_TO_MAX_JUMP_STRENGTH(skater)                               \
      + JUMPMAX(stat) * 1024) * 3)

/**
 * Award FOOTPLANT and launch the skater into the air at full jump strength.
 * His velocity keeps its speed but points against his front axis, is nudged
 * slightly back toward his front in X and Z, and gains the upward speed of an
 * ollie at full strength.
 */
void CBruce::DoFootPlantPhysics()
{
    Trick_Trick("FOOTPLANT", 100, SpinOpen);

    mJumpStrength = FRAMES_TO_MAX_JUMP_STRENGTH(this);
    StateTransition(PHYSICS_IN_AIR, __LINE__);
    mManIsJumping = 1;

    mVel = -mFront * mVel.Length();
    mVel.vx += mFront.vx * 5;
    mVel.vz += mFront.vz * 5;

    mVel.vy -= PHYSICS_JUMP_BOOST(this, PHYSICS_OLLIE_STAT(this));
}

/**
 * Update the skater during a hand-plant animation.  Holding Triangle through
 * the hold frames loops them and scores the plant, bailing if held too long;
 * when the animation ends he drops back onto the ground and lands the trick,
 * and after the second plant animation he is also turned to face the other
 * way.  Any other animation in this state is a bail.
 */
void CBruce::DoHandPlantPhysics()
{
    enum {
        ReverseAnimThreshold = 62,
        HoldStart = 20,
        HoldEnd = 24,
        MaxHoldFrames = 20,
        LatestPlantFrame = 30,
        ExitOffset = 30
    };

    mDontStickTimer = NoRailFrames;

    if (mAnim != SKATER_ANIM_HANDPLANT && mAnim != SKATER_ANIM_REVERSE_HANDPLANT)
    {
        Bail(DefaultBailScript, DO_LIMIT);
        return;
    }

    if (mAnim < ReverseAnimThreshold
        && mFrame >= HoldStart
        && mFrame <= HoldEnd
        && mHandPlantTweaked >= 0)
    {
        if (mPad->Triangle.Pressed != 0)
        {
            mFrame = PingPong(HoldStart, 22, 15);
            Trick_HoldTrick(20);
            mHandPlantTweaked++;
            if (mHandPlantTweaked > MaxHoldFrames)
            {
                Bail(LeanBailScript, DO_LIMIT);
                return;
            }
        }
        else
        {
            mHandPlantTweaked = -mHandPlantTweaked;
        }
    }

    if (mAnimFinished != 0
        || (mAnim < ReverseAnimThreshold && mFrame > LatestPlantFrame))
    {
        mManIsJumping = 0;
        mVel.vy = (40 - mHandPlantTweaked * 3) * ONE;


        StateTransition(PHYSICS_ON_GROUND, __LINE__);
        mTrickAwarded = 1;
        Trick_Land();


        mPos.vx += mUp.vx * ExitOffset;
        mPos.vy += mUp.vy * ExitOffset;
        mPos.vz += mUp.vz * ExitOffset;


        if (mAnim >= ReverseAnimThreshold)
        {
            mFlipAfter = 0;
            mRotateAfter = 0;
            mExtraFlags ^= CSuper::EXTRAFLAGS_FLIPANIM;

            mFront.vx = mRotationMatrix.m[0][2] = -mFront.vx;
            mFront.vy = mRotationMatrix.m[1][2] = -mFront.vy;
            mFront.vz = mRotationMatrix.m[2][2] = -mFront.vz;
            mRight.vx = mRotationMatrix.m[0][0] = -mRight.vx;
            mRight.vy = mRotationMatrix.m[1][0] = -mRight.vy;
            mRight.vz = mRotationMatrix.m[2][0] = -mRight.vz;

            Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
        }
    }


}

/** Points of a landing's score for one step more speed. */
enum { LandingBoostScore = 100 };

/** A crouch stands him straight when he leans less than this. */
enum { CrouchLeanLimit = 10 * ONE };

/** Frames after leaving the ground in which he can still jump. */
enum { LateJumpFrames = 20 };

/** Upward speed that a jump off a wall ride and a boneless add. */
enum { WallRideJumpSpeed = 15 * ONE, BonelessSpeed = 5 * ONE };

/** The air stat drives a jump, not the ollie stat, when his up axis points up or down less than this. */
enum { RampJumpDot = 2500 };






















/**
 * Advance the skater along the wall he is riding.  Position is integrated from
 * the time-scaled velocity plus half the time-scaled acceleration, the heading
 * is steered toward the last fall line, and the traveled segment is swept for
 * the wall face: on a hit the skater is put back on the surface and, when the
 * face is skateable, he goes back to ground physics with his front/right/up
 * axes rebuilt on it.  A second probe down the wall's own up vector then
 * decides whether the ride continues, whether a downward-facing face throws
 * the skater off, or whether he has left the surface entirely and falls.
 */
void CBruce::DoWallRidePhysics()
{
    CVector vMovement;
    CVector InplaneGravity;
    Sint32 Speed;
    Sint32 TurnAngle;
    SLineInfo line_info;
    Sint32 OnInvisible = mPhysicsState == PHYSICS_ON_INVISIBLE;
    CVector Gravity;

    Gravity.Set(0, WALL_GRAVITY, 0);

    if (mAnimFinished != 0)
    {
        if (mAnim == SKATER_ANIM_WALLRIDE_RIGHT)
            mFrame = PingPong(WallRideLoopStart, WallRideLoopEnd, WallRideLoopFPS);
        else if (mAnim == SKATER_ANIM_WALLRIDE_LEFT)
            mFrame = PingPong(WallRideLoopStart, WallRideLoopEnd, WallRideLoopFPS);
    }

    mPos += ((mVel * TimeScale) >> TimeScaleShift)
        + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);

    // The wall probe measures speed again after turning.
    vMovement = mPos - mOldPos;
    Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));
    if (Speed > SKATER_SPEED_LIMIT(this, BaseSpeedPoints))
        Speed = SKATER_SPEED_LIMIT(this, BaseSpeedPoints);

    TurnAngle = 0;
    if (mFlipNum == 0 && mTapTurn == 0)
    {
        AlignToFallLine(WallRideFallLinePull);
        TurnAngle = mFallLineAdjustment;
    }
    Mips_FixMul(TurnAngle, 3 * ONE / 4);
    RotateHeadingAndVelocity((TurnAngle * TimeScale) >> TimeScaleShift, !OnInvisible, 0);

    COPYVEC(line_info.StartCoords, mOldPos);
    COPYVEC(line_info.EndCoords, mPos);
    vMovement = mPos - mOldPos;
    if (vMovement != ZeroVector)
    {
        Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));
        if (Speed < (mInBail ? BailProbeDistance : ProbeDistance))
        {



            if (Speed < MinProbeSpeed)
                Speed = MinProbeSpeed;


            line_info.EndCoords.vx = PHYSICS_PROBE_END(
                mOldPos.vx, vMovement.vx, Speed, mInBail);
            line_info.EndCoords.vy = PHYSICS_PROBE_END(
                mOldPos.vy, vMovement.vy, Speed, mInBail);
            line_info.EndCoords.vz = PHYSICS_PROBE_END(
                mOldPos.vz, vMovement.vz, Speed, mInBail);
        }

        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        GetFaceFlags(&line_info);















        if (line_info.pItem != 0 && (Face_Visible != 0 || Face_Air == 0))
        {
            MoveOriginTo(line_info.Position.vx + mUp.vx * GROUND_OFFSET,
                line_info.Position.vy + mUp.vy * GROUND_OFFSET,
                line_info.Position.vz + mUp.vz * GROUND_OFFSET);

            if (!OnInvisible)
            {
                mLastSItem = line_info.pItem;
                mLastPSX = PSXRegion[mLastSItem->Region].pPSX;
            }
            if (line_info.Normal.vx == mNormal.vx
                && line_info.Normal.vy == mNormal.vy
                && line_info.Normal.vz == mNormal.vz)
                mSameNormal++;
            else
            {
                mSameNormal = 0;
                COPYVEC(mNormal, line_info.Normal);
            }
            OrientToNormal();

            if (Face_Skateable != 0)
            {

                StateTransition(PHYSICS_ON_GROUND, __LINE__);

                ProjectCVectorToPlane(&mFront, line_info.Normal);
                M3dUtils_NormaliseVector(&mFront);
                COPYVEC(mUp, line_info.Normal);
                gte_ldopv1(&mFront);
                gte_ldopv2(&mUp);
                gte_op12();
                gte_stlvnl(&mRight);
                RotMatrixFromFRUVectors();

                mSameNormal = 0;
                COPYVEC(mNormal, line_info.Normal);
                COPYVEC(mOldNormal, line_info.Normal);

                ProjectCVectorToPlane(&mVel, line_info.Normal);
            }
        }
    }










    FRUVectorsFromRotMatrix();




    line_info.StartCoords.vx = mPos.vx + mUp.vx * SurfaceProbeHeight;
    line_info.StartCoords.vy = mPos.vy + mUp.vy * SurfaceProbeHeight;
    line_info.StartCoords.vz = mPos.vz + mUp.vz * SurfaceProbeHeight;



    line_info.EndCoords.vx = line_info.StartCoords.vx - mUp.vx * ShortProbeDepth;
    line_info.EndCoords.vy = line_info.StartCoords.vy - mUp.vy * ShortProbeDepth;
    line_info.EndCoords.vz = line_info.StartCoords.vz - mUp.vz * ShortProbeDepth;

    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);

    if (line_info.pItem != 0)
    {

        Sint32 d = line_info.Distance;
        Sint32 CheckDist = SurfaceContactDistance;











        if (CheckDist >= d)
        {
            mIsOnTaggedPoly = M3dFace_SurfaceFlags(line_info.pFace) & FU_STICKTOTAGGED;
            MoveOriginTo(line_info.Position.vx + mUp.vx * GROUND_OFFSET,
                line_info.Position.vy + mUp.vy * GROUND_OFFSET,
                line_info.Position.vz + mUp.vz * GROUND_OFFSET);

            if (!OnInvisible)
            {
                mLastSItem = line_info.pItem;
                mLastPSX = PSXRegion[mLastSItem->Region].pPSX;
            }
            if (line_info.Normal.vx == mNormal.vx
                && line_info.Normal.vy == mNormal.vy
                && line_info.Normal.vz == mNormal.vz)
                mSameNormal++;
            else
            {
                mSameNormal = 0;
                COPYVEC(mNormal, line_info.Normal);
            }
            OrientToNormal();



            if (Face_Skateable != 0)
            {


                StateTransition(PHYSICS_ON_GROUND, __LINE__);



                ProjectCVectorToPlane(&mFront, line_info.Normal);
                M3dUtils_NormaliseVector(&mFront);
                COPYVEC(mUp, line_info.Normal);
                gte_ldopv1(&mFront);
                gte_ldopv2(&mUp);
                gte_op12();
                gte_stlvnl(&mRight);
                RotMatrixFromFRUVectors();

                mSameNormal = 0;
                COPYVEC(mNormal, line_info.Normal);
                COPYVEC(mOldNormal, line_info.Normal);

                ProjectCVectorToPlane(&mVel, line_info.Normal);
            }
            else
            {







                Sint32 TooFlat = line_info.Normal.vy >= DownwardNormalLimit;
                if (TooFlat)
                {




                    mPos = mOldPos;


                    StateTransition(PHYSICS_IN_AIR, __LINE__);
                    mManIsJumping = 1;
                    mAcc += Gravity;
                    ReflectHeadingVelocityInPlane(line_info.Normal, WALLRIDE_REFLECTION_ANGLE);
                    SFX_Grunt(this);
                }
            }
        }





        InplaneGravity = Gravity;
        ProjectCVectorToPlane(&InplaneGravity, line_info.Normal);

        mAcc += InplaneGravity;


        mLastFallLine = InplaneGravity;



        mLastPolyNormal = line_info.Normal;











        CVectorRotateToPlane(&mVel, &line_info.Normal, &mVel);
    }
    else
    {



        StateTransition(PHYSICS_IN_AIR, __LINE__);




















        Trick_TakeOff();
        mTallyAngles = 0;
        mNum180Spins = 0;

        mDoingATrick = 0;
        mManIsJumping = 1;
        mManual = 0;
        if (mInBail == 0)
        {
            if (mManIsCrouched != 0)
                Debug_RunAnim(SKATER_ANIM_CROUCHED_TO_IN_AIR_IDLE, __LINE__);
            else
                Debug_RunAnim(SKATER_ANIM_IDLE_TO_IN_AIR_IDLE, __LINE__);
        }



        mAcc += Gravity;
    }
}



#undef PHYSICS_PROBE_END

/**
 * Process jump charging and release, landing recovery, rail exits, and the
 * resulting stat-scaled launch velocity.
 */
void CBruce::HandleJump()
{
    Sint32 Speed;

    if (mInBail != 0)
    {
        return;
    }

    if (mManIsCrouched != 0)
    {
        if (mAnim == SKATER_ANIM_IDLE)
        {
            Debug_RunAnim3(SKATER_ANIM_CROUCH, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
        }
    }
    else if (mAnim == SKATER_ANIM_CROUCH)
    {
        if (mTargetFrame2 == NO_TURN_BACK)
        {
            if (mFrame == 0)
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
        }
        else
            Debug_RunAnim2(SKATER_ANIM_CROUCH, CrouchLoopStart, 0, __LINE__);
    }



    if (mAnimFinished != 0)
    {
        switch (mAnim)
        {
        case ANIM_MANUAL:
        case ANIM_NOSEBALANCE:









            Trick_TakeOff();






            if (mManual == ManualOnTail)
                Trick_Trick("MANUAL", 100, SpinLocked);
            else
                Trick_Trick("NOSE MANUAL", 100, SpinLocked);


            mAnimMode = ANIM_PINGPONG;
            mPingPongStart = 5;
            mAnimDir = -1;
            mAnimFinished = 0;
            mPingPongEnd = mFrame;
            mPingPongFrame = mFrame;
            break;


        case SKATER_ANIM_CROUCH:

            if (mFrame == 0)
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);






            break;

        case SKATER_ANIM_LAND:
        case SKATER_ANIM_LAND_TO_CROUCHED:
            if (mManIsCrouched != 0)
            {
                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
            {
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            }
            break;

        case SKATER_ANIM_CESS_SLIDE:
            mCess = 0;
            if (mManIsCrouched != 0)
            {
                Debug_RunAnim3(SKATER_ANIM_CROUCH, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
            {
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            }
            break;


        case SKATER_ANIM_OLLIE:
        case SKATER_ANIM_NOLLIE:



            if (mManIsCrouched == 0)
                Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);

            break;

        case SKATER_ANIM_IN_AIR_IDLE:
            Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
            break;


        case SKATER_ANIM_HANDPLANT:
            if (mManIsCrouched != 0)
            {

                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
                Debug_RunAnim2(SKATER_ANIM_CROUCH, CrouchLoopStart, 0, __LINE__);
            break;






        case SKATER_ANIM_IDLE:
            if (mManIsCrouched != 0)
            {

                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            break;
        }
    }










    if (mManIsJumping != 0 && mOldPhysicsState != PHYSICS_ON_GROUND
        && (mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED))
    {



        mDoingAScript = 0;

        mManIsJumping = 0;
        mStickToInvisible = 0;
        if (mInBail == 0)
        {

            switch (mTerrain)
            {
            case 2:
                SFX_PlayX(SND_LANDWOOD, NormalSoundVolume, 0);
                break;
            case 10:
            case 12:
                SFX_PlayX(SND_LANDMETAL, NormalSoundVolume, 0);

                break;
            case DirtTerrain:
            case GrassTerrain:
                SFX_PlayX(SND_LANDDIRT, NormalSoundVolume, 0);



                break;
            case WaterTerrain:
                break;
            case 1:
            case 4:
            case 7:
            case 8:
            case 9:
            case 11:
            case 13:
            case 14:
            case 15:
            default:
                SFX_PlayX(SND_LAND, NormalSoundVolume, 0);
                break;
            }
            Vibrate(2, LargeMotor, 255);
            if (mManual != 0)
            {
                if (mManual == ManualOnTail)
                    Debug_RunAnim(ANIM_MANUAL, __LINE__);
                else
                    Debug_RunAnim(ANIM_NOSEBALANCE, __LINE__);
            }
            else
            {
                if (mManIsCrouched != 0)
                {

                    Debug_RunAnim1(SKATER_ANIM_LAND_TO_CROUCHED, 3, __LINE__);
                }
                else
                {
                    Debug_RunAnim1(SKATER_ANIM_LAND, 0, __LINE__);
                }
            }

            HandleBailOnLanding(__LINE__);

            if (mInBail == 0)
            {

                Sint32 Boost = mPanelData.TotalScore() / LandingBoostScore;
                if (Boost > MaxLandingBoost)
                    Boost = MaxLandingBoost;
                mSpeedBoost += Boost;

                if (mManual == 0)
                {
                    Trick_Land();
                    mDust.Reset(mTerrain, DUST_LAND);
                }
            }
        }
        mDoingATrick = 0;
    }


    if (mPad->X.Pressed != 0 && mInBail == 0)
    {


        mJumpStrength++;
        if (FRAMES_TO_MAX_JUMP_STRENGTH(this) < mJumpStrength)
            mJumpStrength = FRAMES_TO_MAX_JUMP_STRENGTH(this);


        if ((mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED) &&
            mJumpInhibit == 0)
        {
            mJumpPending = 1;

            if (mManIsCrouched == 0)
            {





                if (Abs(mLeanAngle) < CrouchLeanLimit)
                {
                    mLeanAngle = 0;


                    if (mManual == 0)
                        Debug_RunAnim3(SKATER_ANIM_CROUCH, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
                }
            }
        }


        else if (mPhysicsState == PHYSICS_ON_RAIL && mJumpInhibit == 0)
            mJumpPending = 1;


        else if (mPhysicsState == PHYSICS_IN_WALLRIDE && mJumpInhibit == 0)

            mJumpPending = 1;



        if (mJumpInhibit == 0)
            mManIsCrouched = 1;
    }
    else
    {
        mJumpInhibit = 0;
        mManIsCrouched = 0;
        if (mAirTime > 0 && XFrames - mAirTime > LateJumpFrames)
            mJumpPending = 0;

        if (mJumpPending != 0)
        {
            if (GState == 1 && mPhysicsState != PHYSICS_ON_RAIL
                && mPhysicsState != PHYSICS_IN_WALLRIDE && mManual == 0)
            {
                mJumpPending = 0;
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            }
            else
            {
                Sint32 LastPhysics;
                Sint32 playedGrindOffSound;
                Sint32 JumpBoost;

                mJumpPending = 0;
                mManIsJumping = 1;
                mLastJumpStrength = mJumpStrength;


                mJumpSpeed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));


                if (mOnRail != 0)
                {
                    mDoingAScript = 0;
                    mDontStickTimer = NoRailFrames;
                    mSameRailTimer = JumpNoSameRailFrames;
                    mOnRail = 0;
                    mStickToRail = 0;
                    mDoingATrick = 0;
                    mFront = mRailDir;
                    AlignHeadingOnRail();
                    Speed = Mips_CVecDotProd(
                        &mRailDir,
                        &mVel);
                    mVel.vx = Mips_FixMul(mRailDir.vx, Speed);
                    mVel.vy = Mips_FixMul(mRailDir.vy, Speed);
                    mVel.vz = Mips_FixMul(mRailDir.vz, Speed);
                    Sint32 Rotate = 0;

                    if (mPad->Left.Pressed != 0)
                        Rotate = -TURN_AWAY;


                    if (mPad->Right.Pressed != 0)
                        Rotate = TURN_AWAY;

                    RotateHeadingAndVelocity(Rotate, 1, 0);
                }

                mStickToInvisible = mIsOnTaggedPoly;


                mJumpsOffWallRide = (mPhysicsState == PHYSICS_IN_WALLRIDE);

                LastPhysics = mPhysicsState;

                if (LastPhysics == PHYSICS_IN_WALLRIDE)
                {
                    CVector SurfaceNormal;

                    mJumpStrength = FRAMES_TO_MAX_JUMP_STRENGTH(this);


                    COPYVEC(SurfaceNormal, mLastPolyNormal);
                    mAcc += SurfaceNormal * 2;
                    mVel.vy -= WallRideJumpSpeed;
                }
                playedGrindOffSound = 0;




                if (mPhysicsState == PHYSICS_ON_RAIL && mpJumpTrick != 0)
                {







                    TriggerTrick(mpJumpTrick);
                    mpJumpTrick = 0;
                    HandleGrindOffSound();
                    playedGrindOffSound = 1;
                }















                if (Abs(mUp.vy) < RampJumpDot)
                {
                    JumpBoost = -PHYSICS_JUMP_BOOST(this, PHYSICS_AIR_STAT(this));
                }
                else
                {
                    JumpBoost = -PHYSICS_JUMP_BOOST(this, PHYSICS_OLLIE_STAT(this));
                }
                mVel.vy += JumpBoost;
                mJumps++;
                if (mJumpStrength < FRAMES_TO_MAX_JUMP_STRENGTH(this))
                    mWeakJumps++;


                mTallyAngles = 0;
                mNum180Spins = 0;



                if (mPhysicsState != PHYSICS_ON_INVISIBLE)
                {



                    if (mStickToInvisible != 0 && mPhysicsState == PHYSICS_ON_GROUND)
                    {
                        StateTransition(PHYSICS_IN_AIR_STICK_TO, __LINE__);
                        mInAirStickToStart = XFrames;
                    }
                    else
                    {
                        StateTransition(PHYSICS_IN_AIR, __LINE__);
                    }
                }





                if (mDoingAScript == 0)
                {
                    // A best guess. The game holds this name, but awards no such trick.
                    const char *fastplantName = "FASTPLANT";
                    Sint32 Time = UpTapFrames;


                    Sint32 LastEvent = mEventQueuePos - 1;
                    if (LastEvent < 0)
                        LastEvent = MAX_EVENT - 1;



                    Sint32 FirstEvent = NoEvent;
                    Sint32 SecondEvent = NoEvent;
                    Sint32 Event = GetPreviousPressedEvent(LastEvent, 0, UpTapFrames, LastEvent);
                    while (Event >= 0)
                    {
                        if (FirstEvent != NoEvent)
                        {
                            if (mEventQueue[Event].Button == PAD_U)
                            {
                                SecondEvent = Event;
                                break;
                            }
                        }
                        else if (mEventQueue[Event].Button == PAD_U)
                        {
                            FirstEvent = Event;
                            Time = SecondTapFrames;
                        }


                        Event = GetPreviousPressedEvent(Event, 1, Time, LastEvent);
                    }

                    if (mPad->LeftTwo.Pressed == 0 && mManual == 0 && FirstEvent != NoEvent
                        && LastPhysics != PHYSICS_IN_WALLRIDE)
                    {
                        mTallyAngles = 0;
                        mNum180Spins = 0;


                        if (SecondEvent != NoEvent)
                        {
                            Trick_TakeOff();
                            mVel.vy -= BonelessSpeed;






                            Trick_Trick("BONELESS", 250, SpinOpen);
                            Debug_RunAnim1(SKATER_ANIM_BONELESS, 5, __LINE__);

                            SFX_PlayX(SND_BONELESS, NormalSoundVolume, 0);

                            ButtonRemoveLast(PAD_U, 1);
                        }
                        else
                        {

                            Trick_TakeOff();
                            Trick_Trick("NOLLIE", 200, SpinOpen);

                            Debug_RunAnim(SKATER_ANIM_NOLLIE, __LINE__);
                        }
                        ButtonRemoveLast(PAD_U, 1);
                        mTrickAwarded = 1;
                    }
                    else
                    {
                        Trick_TakeOff();

                        Debug_RunAnim(SKATER_ANIM_OLLIE, __LINE__);
                    }
                }

                if (!playedGrindOffSound)
                {
                    SFX_PlayX(mTerrain == 12 ? SND_OLLIEMETAL : SND_OLLIE, NormalSoundVolume, 0);
                }

                mJumpFrame = XFrames;
            }
        }
        mJumpStrength = 0;
    }
}

#undef PHYSICS_JUMP_BOOST
#undef JUMPMAX
#undef JUMPMIN
#undef FRAMES_TO_MAX_JUMP_STRENGTH
#undef PHYSICS_AIR_STAT
#undef PHYSICS_OLLIE_STAT

/**
 * Kick along the ground with Square or automatic kicking, up to his kick speed.
 */
void CBruce::HandleKick()
{
    enum { KickAnimSpeed = 5 * AnimationFrameUnit / 4 };
    Sint32 Speed;
    Sint32 AutoKickEnabled;

    if (GGame != GAME_HORSE)
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex];
    else
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex ^ GHorsePlayer];
    if (mManual != 0)
        return;
    if (mAnimFinished != 0)
    {
        switch (mAnim)
        {
        case SKATER_ANIM_KICK_OFF:
            Debug_RunAnim(SKATER_ANIM_KICK_TO_IDLE, __LINE__);
            SetAnimSpeed(KickAnimSpeed);
            break;
        case SKATER_ANIM_KICK_TO_IDLE:

            Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            break;
        }
    }



    if (mPhysicsState != PHYSICS_ON_GROUND)
        return;


    if (mKickLockout > 0)
        mKickLockout--;

    Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    CVector mVel2 = mVel;
    ProjectCVectorToPlane(&mVel2, mLastPolyNormal);
    Sint32 x = Mips_CVecDotProd(&mLastFallLine, &mVel2);





    if ((mPad->Square.Pressed != 0 || AutoKickEnabled != 0) &&
        (mDoingSharpTurn == 0 || mTurning == 0))
    {
        if (mKickLockout == 0)
        {
            if ((x >= KickSlope && Speed > mMaxKickSpeed / 2) ||
                mManIsCrouched != 0)
            {


                mKickLockout = KickLockoutFrames;
            }
            else if (mPhysicsState == PHYSICS_ON_GROUND)
            {
                // A kick starts only from the rolling animations.
                switch (mAnim)
                {
                case SKATER_ANIM_IDLE:
                case SKATER_ANIM_LAND:
                case SKATER_ANIM_TURN_LEFT:
                case SKATER_ANIM_TURN_RIGHT:
                    mMaxKickSpeed = SKATER_SPEED_LIMIT(this, KickSpeedPoints);

                    mKickLockout = KickLockoutFrames;
                    mFootSound = 1;


                    Debug_RunAnim1(SKATER_ANIM_KICK_OFF, 0, __LINE__);
                    SetAnimSpeed(KickAnimSpeed);
                    break;
                }
            }
        }

        Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));


        if (mAnim == SKATER_ANIM_KICK_LOOP || mAnim == SKATER_ANIM_KICK_TO_IDLE)
        {
            Sint32 KickVal = KickPush;




            if (mFrame > KickPushStart && mFootSound != 0)
            {



                Sint32 s = SND_FOOT1;
                mFootSFX = s;


                SFX_PlayX(s, NormalSoundVolume, 0);
                mFootSound = 0;
            }



            if (mFrame > KickPushStart && mFrame < KickPushEnd)
            {

                if (mPad->Square.Pressed != 0)
                    KickVal = StrongKickPush;

                if (Speed < mMaxKickSpeed &&
                    mPhysicsState != PHYSICS_ON_INVISIBLE)
                {
                    mAcc.vx = -mFront.vx * KickVal;
                    mAcc.vy = -mFront.vy * KickVal;
                    mAcc.vz = -mFront.vz * KickVal;
                }
            }
        }
        else if (mKickLockout > KickPushStart && mKickLockout < KickPushEnd)
        {
            Sint32 KickVal = KickPush;

            if (Speed < mMaxKickSpeed &&
                mPhysicsState != PHYSICS_ON_INVISIBLE)
            {




                mAcc.vx = -mFront.vx * KickVal;
                mAcc.vy = -mFront.vy * KickVal;
                mAcc.vz = -mFront.vz * KickVal;
            }
        }
    }

    if (AutoKickEnabled == 0)
    {
        if (mPad->Square.Pressed != 0 && x >= KickSlope && mManIsCrouched == 0)
        {
            if (mPhysicsState == PHYSICS_ON_GROUND)
            {
                switch (mAnim)
                {
                case SKATER_ANIM_IDLE:
                case SKATER_ANIM_LAND:
                case SKATER_ANIM_TURN_LEFT:
                case SKATER_ANIM_TURN_RIGHT:

                    mMaxKickSpeed = SKATER_SPEED_LIMIT(this, FastKickSpeedPoints);
                    mKickLockout = KickLockoutFrames;



                    Debug_RunAnim1(SKATER_ANIM_KICK_OFF, 0, __LINE__);
                    SetAnimSpeed(KickAnimSpeed);
                    mFootSound = 1;
                    break;
                }
            }
        }


        Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));


        if (mAnim == SKATER_ANIM_KICK_LOOP || mAnim == SKATER_ANIM_KICK_TO_IDLE)
        {
            Sint32 KickVal = KickPush;


            if (mFrame > KickPushStart && mFrame < KickPushEnd)
            {
                if (mPad->Square.Pressed != 0)
                    KickVal = StrongKickPush;


                if (Speed < mMaxKickSpeed && mPhysicsState != PHYSICS_ON_INVISIBLE)
                {
                    mAcc.vx = -mFront.vx * KickVal;
                    mAcc.vy = -mFront.vy * KickVal;
                    mAcc.vz = -mFront.vz * KickVal;
                }
            }
        }

    }
}

/**
 * Rotate the skater heading and optionally rotate the current velocity, which
 * keeps its speed.  Does nothing while bailing.
 *
 * @param TurnAngle Heading rotation in PSX angle units.
 * @param RotateVelocity Whether the velocity should follow the new heading.
 * @param SlipAngle Part of the turn, in angle units, the velocity does not
 *                  follow.
 */
void CBruce::RotateHeadingAndVelocity(
    Sint32 TurnAngle, Sint32 RotateVelocity, Sint32 SlipAngle)
{
    Sint32 OldMag;
    Sint32 NewMag;
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;

    if (TurnAngle == 0)
        return;
    if (mInBail != 0)
        return;









    RotAngle.vx = RotAngle.vz = 0;
    RotAngle.vy = TurnAngle & AngleMask;
    RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
    MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);


    FRUVectorsFromRotMatrix();


    if (RotateVelocity != 0)
    {








        OldMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));


        MATRIX m;
        MATRIX m2;
        CVector mv;
        CVector NewVel1;

        TransposeMatrix(&mOldRotationMatrix, &m2);
        RotAngle.vx = RotAngle.vz = 0;
        RotAngle.vy = (TurnAngle - SlipAngle) & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&m2, &SurfaceRotMatrix);

        m = mOldRotationMatrix;
        MulMatrix(&m, &m2);



        mv.vx = m.m[0][0];
        mv.vy = m.m[0][1];
        mv.vz = m.m[0][2];
        NewVel1.vx = Mips_CVecDotProd(&mv, &mVel);

        mv.vx = m.m[1][0];
        mv.vy = m.m[1][1];
        mv.vz = m.m[1][2];
        NewVel1.vy = Mips_CVecDotProd(&mv, &mVel);

        mv.vx = m.m[2][0];
        mv.vy = m.m[2][1];
        mv.vz = m.m[2][2];
        NewVel1.vz = Mips_CVecDotProd(&mv, &mVel);

        mVel = NewVel1;


        NewMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
        OldMag >>= 8;
        NewMag >>= 8;
        mVel = (mVel * OldMag) / NewMag;
    }
}

/**
 * Stop the skater moving into a plane, with a small push out of it. When he
 * faces the plane, turn him to run along it, angled a little away from it, and
 * rebuild his front, right and up axes.
 *
 * @param Normal  Plane normal used for the reflection.
 * @param Angle  How far, in angle units, the new heading turns away from the
 *               plane; 0 means 25.
 */
void CBruce::ReflectHeadingVelocityInPlane(SVECTOR Normal, Sint32 Angle)
{
    CVector TmpCV;
    Sint32 dot;
    MATRIX SurfaceRotMatrix;

    if (Angle == 0)
        Angle = ANGLE_FROM_WALL;






    COPYVEC(TmpCV, Normal);
    dot = Mips_CVecDotProd(&mVel, &TmpCV);







    if (dot < 0)
    {









        mVel.vx -= Mips_FixMul(Normal.vx, dot);
        mVel.vy -= Mips_FixMul(Normal.vy, dot);
        mVel.vz -= Mips_FixMul(Normal.vz, dot);



        mVel.vx += Mips_FixMul(Normal.vx, REFLECTION_PUSH_SPEED);
        mVel.vy += Mips_FixMul(Normal.vy, REFLECTION_PUSH_SPEED);
        mVel.vz += Mips_FixMul(Normal.vz, REFLECTION_PUSH_SPEED);
    }












    setVector(&TmpCV, -Normal.vx, -Normal.vy, -Normal.vz);


    dot = Mips_CVecDotProd(&mFront, &TmpCV);
    if (dot < 0)
    {




















        Sint32 sin = M3dMaths_SquareRoot0(ONE * ONE - dot * dot);
        Sint32 cos = dot;
        Sint16 *pShort = &SurfaceRotMatrix.m[0][0];



        dot = Mips_CVecDotProd(&mRight, &TmpCV);



        if (dot > 0)
            sin = -sin;



        pShort[0] = cos;
        pShort[1] = 0;
        pShort[2] = -sin;
        pShort[3] = 0;
        pShort[4] = ONE;
        pShort[5] = 0;
        pShort[6] = sin;
        pShort[7] = 0;
        pShort[8] = cos;
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);

        SVECTOR RotAngle;
        RotAngle.vx = RotAngle.vz = 0;
        if (dot > 0)
            RotAngle.vy = (Angle - QuarterTurn) & AngleMask;
        else
            RotAngle.vy = (QuarterTurn - Angle) & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        FRUVectorsFromRotMatrix();





        M3dUtils_NormaliseVector(&mFront);
        M3dUtils_NormaliseVector(&mUp);

        gte_ldopv1(&mFront);
        gte_ldopv2(&mUp);
        gte_op12();
        gte_stlvnl(&mRight);

        M3dUtils_NormaliseVector(&mRight);

        gte_ldopv1(&mUp);
        gte_ldopv2(&mRight);
        gte_op12();
        gte_stlvnl(&mFront);




        RotMatrixFromFRUVectors();
    }
}



/**
 * Work out how far to steer the skater toward the fall line of the last surface.
 * The turn grows with the slope and shrinks with speed. It keeps its side until he
 * faces the line or was not turned for 10 frames.
 *
 * @param Amount  Base steering strength, added to what he lacks to his base speed
 *                limit before the slope scales the turn.
 */
void CBruce::AlignToFallLine(Sint32 Amount)
{
    Sint32 Speed;
    Sint32 dot;
    mFallLineAdjustment = 0;





    if (mInBail != 0)
        return;







    Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));



    Sint32 PolyTilt = FIXED_SQRT(Mips_CVecDotProd(&mLastFallLine, &mLastFallLine));




    Sint32 angle = PolyTilt / FallLinePerStep;
    angle = (angle * PolyTilt) / FullFallLine;

    if (SKATER_SPEED_LIMIT(this, BaseSpeedPoints) < Speed)
        Speed = SKATER_SPEED_LIMIT(this, BaseSpeedPoints);
    angle = (angle *
        ((Amount << FRACBITS) + SKATER_SPEED_LIMIT(this, BaseSpeedPoints) - Speed)) /
        SKATER_SPEED_LIMIT(this, BaseSpeedPoints);
    if (angle == 0)
        return;

    CVector FallLinePerp;











    if (mLastXFrames + TurnMemoryFrames < XFrames)
        mLastTurnDirection = NotTurned;
    mLastXFrames = XFrames;



    CVector FallLineUnit;
    FallLineUnit = mLastFallLine;
    M3dUtils_NormaliseVector(&FallLineUnit);

    VECTOR mLPN;
    COPYVEC(mLPN, mLastPolyNormal);
    gte_ldopv1(&mLPN);
    gte_ldopv2(&FallLineUnit);
    gte_op12();
    gte_stlvnl(&FallLinePerp);


    CVector FrontInPlane;
    FrontInPlane = mFront;
    ProjectCVectorToPlane(&FrontInPlane, mLastPolyNormal);

    dot = Mips_CVecDotProd(&FrontInPlane, &FallLineUnit);

    dot = Mips_CVecDotProd(&mFront, &FallLinePerp);
    if (dot > LevelDot)
    {

        if (mLastTurnDirection != TurnedRight)
        {
            mFallLineAdjustment = -angle;
            mLastTurnDirection = TurnedLeft;
        }
    }
    else if (dot < -LevelDot)
    {

        if (mLastTurnDirection != TurnedLeft)
        {
            mFallLineAdjustment = angle;
            mLastTurnDirection = TurnedRight;
        }
    }
    else
    {




        mLastTurnDirection = NotTurned;
    }
}

/**
 * Roll the skater a little toward upright each frame. The cross product of his
 * front and the world's up, compared with his own up, tells to which side he
 * leans; he is turned back 11 angle units and his axes are rebuilt.
 */
void CBruce::UprightSideways()
{
    CVector TmpCV;
    Sint32 dot;
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;
    VECTOR v;




















    gte_ldopv1(&mFront);
    gte_ldopv2(&WorldUp);
    gte_op12();
    gte_stlvnl(&v);

    COPYVEC(TmpCV, v);
    dot = Mips_CVecDotProd(&mUp, &TmpCV);

    if (dot > LevelDot)
    {
        RotAngle.vx = RotAngle.vy = 0;
        RotAngle.vz = UprightStep;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);

        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
    }
    else if (dot < -LevelDot)
    {


        RotAngle.vx = RotAngle.vy = 0;
        RotAngle.vz = -UprightStep & AngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
    }
    else
    {


        // Nothing uses this product.
        Mips_CVecDotProd(&mUp, &WorldUp);
    }







    FRUVectorsFromRotMatrix();
}


/**
 * Take the skater's front, right and up axes from the columns of his rotation
 * matrix.
 */
void CBruce::FRUVectorsFromRotMatrix()
{
    mFront.Set(mRotationMatrix.m[0][2], mRotationMatrix.m[1][2], mRotationMatrix.m[2][2]);
    mRight.Set(mRotationMatrix.m[0][0], mRotationMatrix.m[1][0], mRotationMatrix.m[2][0]);
    mUp.Set(mRotationMatrix.m[0][1], mRotationMatrix.m[1][1], mRotationMatrix.m[2][1]);
}


/**
 * Build the skater's rotation matrix from his right, up and front axes.
 */
void CBruce::RotMatrixFromFRUVectors()
{
    mRotationMatrix.m[0][0] = mRight.vx;
    mRotationMatrix.m[1][0] = mRight.vy;
    mRotationMatrix.m[2][0] = mRight.vz;
    mRotationMatrix.m[0][1] = mUp.vx;
    mRotationMatrix.m[1][1] = mUp.vy;
    mRotationMatrix.m[2][1] = mUp.vz;
    mRotationMatrix.m[0][2] = mFront.vx;
    mRotationMatrix.m[1][2] = mFront.vy;
    mRotationMatrix.m[2][2] = mFront.vz;
}

/**
 * Store the Euler angles of the skater's current orientation in mAngles.  The
 * up column of the rotation matrix is negated for the conversion and restored
 * afterward.
 */
void CBruce::SetAnglesFromHeading()
{
    SVECTOR temp;
    mRotationMatrix.m[0][1] = -mRotationMatrix.m[0][1];
    mRotationMatrix.m[1][1] = -mRotationMatrix.m[1][1];
    mRotationMatrix.m[2][1] = -mRotationMatrix.m[2][1];
    M3dUtils_AnglesFromMatrix(&temp, &mRotationMatrix);

    mRotationMatrix.m[0][1] = -mRotationMatrix.m[0][1];
    mRotationMatrix.m[1][1] = -mRotationMatrix.m[1][1];
    mRotationMatrix.m[2][1] = -mRotationMatrix.m[2][1];
    COPYVEC(mAngles, temp);
}




/**
 * Keep up the looping sound of a wall ride, a grind, the ground or, in the air, the
 * spinning wheels. The ground sounds like its terrain and gets louder and higher with
 * speed. The wheels start by the speed he takes off with, and fade out.
 */
void CBruce::HandleContinuousSounds()
{
    enum {
        HandplantSoundSpeed = 300000,
        MinWheelPitch = 400,
        MinGroundPitch = 700,
        MaxSoundPitch = 1023
    };

    if (mPhysicsState == PHYSICS_IN_WALLRIDE)
    {
        if (mSFXWallride == 0)
        {
            mSFXWallride = SFX_PlayX(SND_WALLRIDE2, NormalSoundVolume, 0);
        }
    }
    else if (mSFXWallride != 0)
    {
        SFX_Stop(mSFXWallride);
        mSFXWallride = 0;
    }

    if (mPhysicsState == PHYSICS_ON_RAIL)
    {
        if (mSFXGrind == 0)
        {

            switch (mRailType)
            {
            case 0:
                if (mRailSparks != 0)
                    mSFXGrind = SFX_PlayX(SND_GRINDING_CONCRETE, NormalSoundVolume, 0);
                else
                    mSFXGrind = SFX_PlayX(SND_SLIDING_CONCRETE, NormalSoundVolume, 0);
                break;
            case 1:
                if (mRailSparks != 0)
                    mSFXGrind = SFX_PlayX(SND_GRINDING_METAL, NormalSoundVolume, 0);
                else
                    mSFXGrind = SFX_PlayX(SND_SLIDING_METAL, NormalSoundVolume, 0);
                break;
            case 2:
                if (mRailSparks != 0)
                    mSFXGrind = SFX_PlayX(SND_GRINDING_WOOD, NormalSoundVolume, 0);
                else
                    mSFXGrind = SFX_PlayX(SND_SLIDING_WOOD, NormalSoundVolume, 0);
                break;
            case 3:
                if (mRailSparks != 0)
                    mSFXGrind = SFX_PlayX(SND_GRINDING_COPING, NormalSoundVolume, 0);
                else
                    mSFXGrind = SFX_PlayX(SND_SLIDING_COPING, NormalSoundVolume, 0);


























                break;
            }
        }
    }
    else if (mSFXGrind != 0)
    {
        SFX_Stop(mSFXGrind);
        mSFXGrind = 0;
    }


    if (mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED)
    {


        if (mSFXGround != 0)
        {
            if (mTerrainSFX != mTerrain || mInBail != 0)
            {
                SFX_Stop(mSFXGround);
                mSFXGround = 0;
            }
        }

        if (mSFXGround == 0 && mInBail == 0)
        {
            mGroundVol = 100;
            mGroundPitch = 100;
            mTerrainSFX = mTerrain;

            switch (mTerrain)
            {
            case 2:
                mSFXGround = SFX_PlayX(SND_WOOD, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;
                break;
            case GrassTerrain:
                mSFXGround = SFX_PlayX(SND_ROLLGRASS, NormalSoundVolume, 0);
                break;
            case DirtTerrain:
                mSFXGround = SFX_PlayX(SND_DIRT, NormalSoundVolume, 0);
                break;
            case 13:
                mSFXGround = SFX_PlayX(SND_ROLLROUGH1, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;
                break;
            case 4:
                mSFXGround = SFX_PlayX(GLevel != 7 ? SND_ROLLROUGH1 : SND_ASPHALT, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;







                break;
            case WaterTerrain:
                mSFXGround = SFX_PlayX(SND_WATERROLL2, NormalSoundVolume, 0);
                break;
            case 8:
                mSFXGround = SFX_PlayX(SND_BRICKROLL1, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;
                break;
            case 11:
                mSFXGround = SFX_PlayX(SND_CONCRETE, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;

                break;
            case 1:
                if (GLevel == RoswellLevel)
                {
                    mSFXGround = SFX_PlayX(SND_ROLL_TERRAIN1_ROSWELL, NormalSoundVolume, 0);
                    mGroundVol = 100;
                    mGroundPitch = 100;
                }
                else
                {
                    mSFXGround = SFX_PlayX(SND_TILEROLL1, NormalSoundVolume, 0);
                }
                break;
            case 12:
                mSFXGround = SFX_PlayX(
                    GLevel != RoswellLevel ? SND_ROLLMETAL2 : SND_ROLL_TERRAIN12_ROSWELL,
                    NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;







                break;
            case 10:
                mSFXGround = SFX_PlayX(SND_ROLL_TERRAIN10, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;

                break;
            case 14:
                mSFXGround = SFX_PlayX(SND_GRAVEL2, NormalSoundVolume, 0);
                break;
            case 15:
                mSFXGround = SFX_PlayX(SND_ROLLSIDEWALK, NormalSoundVolume, 0);
                mGroundVol = 100;
                mGroundPitch = 100;
                break;
            default:

                mSFXGround = SFX_PlayX(SND_CONCRETE, NormalSoundVolume, 0);
                mGroundVol = 100;

                break;
            }
        }
    }
    else if (mSFXGround != 0)
    {
        SFX_Stop(mSFXGround);
        mSFXGround = 0;
    }


    if (mPhysicsState == PHYSICS_IN_AIR
        || mPhysicsState == PHYSICS_ON_INVISIBLE
        || mPhysicsState == PHYSICS_IN_HANDPLANT)
    {

        if (mSFXAir == 0)
        {


            Sint32 Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

            if (mPhysicsState == PHYSICS_IN_HANDPLANT)
                Spd = HandplantSoundSpeed;

            Uint16 NewVol = (Spd * 200) / (SKATER_SPEED_LIMIT(this, FinalSpeedPoints) / 16);
            mSFXAir = SFX_PlayX(SND_WHEELSPIN, (NewVol * 2) / 3, 0);

            Uint16 NewPitch = (Spd * 2048) / SKATER_SPEED_LIMIT(this, FinalSpeedPoints);
            if (NewPitch <= MinWheelPitch)
                NewPitch = MinWheelPitch;
            if (NewPitch > MaxSoundPitch)
                NewPitch = MaxSoundPitch;

            mSFXPitch = NewPitch;
            mSFXVol = NewVol;

            SFX_SetVoicePitch(mSFXAir, NewPitch);
        }
        else if (mSFXVol != 0)
        {
            mSFXVol -= mSFXVol >> 5;











            SFX_ModifyVol(mSFXAir, mSFXVol, mSFXVol);
        }
    }
    else if (mSFXAir != 0)
    {
        SFX_Stop(mSFXAir);
        mSFXAir = 0;
    }





    if (mSFXGround != 0)
    {

        Sint32 Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

        Sint32 NewPitch = (Spd * 2048) / SKATER_SPEED_LIMIT(this, FinalSpeedPoints);


        Sint32 NewVol = (Spd * 2024) / (SKATER_SPEED_LIMIT(this, FinalSpeedPoints) / 16);

        SFX_ModifyVol(mSFXGround, NewVol, NewVol);




        if (NewPitch <= MinGroundPitch)
            NewPitch = MinGroundPitch;
        if (NewPitch > MaxSoundPitch)
            NewPitch = MaxSoundPitch;

        NewPitch = (NewPitch * mGroundPitch) / 100;
        SFX_SetVoicePitch(mSFXGround, NewPitch);
        mSFXPitch = NewPitch;
        mSFXVol = NewVol;
    }
}

/** Two skaters this near run into each other. */
enum { PlayerContactDistance = 60 };

/** Speeds below which the skater slows down, and stops, and then the speed along one axis that is none. */
enum { SlowingSpeed = 16 * ONE, StoppingSpeed = 2 * ONE, StandingSpeed = 16 };

/** Frames that a jump off a tagged face stays in the state that sticks to invisible faces. */
enum { StickToStateFrames = 25 };






/**
 * Ease the skater's up axis a quarter of the way from the previous normal to
 * the current ground normal (taking it outright once the same normal has been
 * seen 24 times), then rebuild his orthogonal front/right/up basis around it.
 * Nothing changes once the normal has been the same for 25 frames.
 */
void CBruce::OrientToNormal()
{
    VECTOR z1;
    CVector normal;
    CVector x1;

    if (mSameNormal >= SettledNormalFrames)
        return;












    if (mSameNormal == SettledNormalFrames - 1)
    {
        COPYVEC(normal, mNormal);
    }
    else
    {
        normal.vx = mOldNormal.vx + ((mNormal.vx - mOldNormal.vx) >> 2);
        normal.vy = mOldNormal.vy + ((mNormal.vy - mOldNormal.vy) >> 2);
        normal.vz = mOldNormal.vz + ((mNormal.vz - mOldNormal.vz) >> 2);
    }

    M3dUtils_NormaliseVector(&normal);

    mFront.Set(mRotationMatrix.m[0][2], mRotationMatrix.m[1][2], mRotationMatrix.m[2][2]);





    gte_ldopv1(&mFront);
    gte_ldopv2(&normal);
    gte_op12();
    gte_stlvnl(&x1);
    M3dUtils_NormaliseVector(&x1);


    gte_ldopv1(&normal);
    gte_ldopv2(&x1);
    gte_op12();
    gte_stlvnl(&z1);


    mRight.vx = mRotationMatrix.m[0][0] = x1.vx;
    mRight.vy = mRotationMatrix.m[1][0] = x1.vy;
    mRight.vz = mRotationMatrix.m[2][0] = x1.vz;

    mUp.vx = mRotationMatrix.m[0][1] = normal.vx;
    mUp.vy = mRotationMatrix.m[1][1] = normal.vy;
    mUp.vz = mRotationMatrix.m[2][1] = normal.vz;

    mFront.vx = mRotationMatrix.m[0][2] = z1.vx;
    mFront.vy = mRotationMatrix.m[1][2] = z1.vy;
    mFront.vz = mRotationMatrix.m[2][2] = z1.vz;

    COPYVEC(mOldNormal, normal);
}




/**
 * Two-player collision: when neither skater is bailing and they are within
 * 60 units of each other, compares both velocities with the direction from this
 * skater to the other.  The skater run into from behind bails; in a head-on
 * collision the slower one bails; skaters moving apart are left alone.
 */
void CBruce::HandlePlayerCollisions()
{
    if (!mInBail && !mpOtherPlayer->mInBail)
    {


        CVector BetweenPlayers = mpOtherPlayer->mPos - mPos;



        if (BetweenPlayers.Length() < PlayerContactDistance)
        {







            BetweenPlayers = mpOtherPlayer->mPos - mOldPos;


            BetweenPlayers.Normalize();




            Sint32 Direction1 = Mips_CVecDotProd(&mVel, &BetweenPlayers);
            Sint32 Direction2 = Mips_CVecDotProd(&mpOtherPlayer->mVel, &BetweenPlayers);



            if (Direction1 > 0)
            {
















                if (Direction2 > 0)
                    mpOtherPlayer->Bail(DefaultBailScript, DO_LIMIT);
                else if (mpOtherPlayer->mVel.Length() > mVel.Length())
                    Bail(DefaultBailScript, DO_LIMIT);
                else
                    mpOtherPlayer->Bail(DefaultBailScript, DO_LIMIT);
            }
            else if (Direction2 <= 0)
            {








                Bail(DefaultBailScript, DO_LIMIT);
            }
        }
    }
}













/**
 * Cap the skater's velocity at his top speed, which comes from his speed stat
 * with all its bonuses.  When auto-kick is switched off for the player,
 * low speeds also bleed away and a near-stationary skater is brought to rest.
 */
void CBruce::LimitFinalSpeed()
{
    Sint32 Spd;
    Sint32 AutoKickEnabled;

    Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    if (Spd > SKATER_SPEED_LIMIT(this, FinalSpeedPoints))
    {
        mVel.vx = mVel.vx * (SKATER_SPEED_LIMIT(this, FinalSpeedPoints) >> FRACBITS) / (Spd >> FRACBITS);
        mVel.vy = mVel.vy * (SKATER_SPEED_LIMIT(this, FinalSpeedPoints) >> FRACBITS) / (Spd >> FRACBITS);
        mVel.vz = mVel.vz * (SKATER_SPEED_LIMIT(this, FinalSpeedPoints) >> FRACBITS) / (Spd >> FRACBITS);
        Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
    }


    if (GGame != GAME_HORSE)
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex];
    else
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex ^ GHorsePlayer];

    if (AutoKickEnabled == 0)
    {
        // Below walking pace the skater loses speed; below a crawl he stops.
        if (Abs(Spd) < SlowingSpeed)
        {
            mVel.vx -= mVel.vx / 32;
            mVel.vy -= mVel.vy / 32;
            mVel.vz -= mVel.vz / 32;
        }

        if (Abs(Spd) < StoppingSpeed)
        {
            mVel.vx -= mVel.vx / 4;
            if (Abs(mVel.vx) < StandingSpeed)
                mVel.vx = 0;

            mVel.vy -= mVel.vy / 4;
            if (Abs(mVel.vy) < StandingSpeed)
                mVel.vy = 0;

            mVel.vz -= mVel.vz / 4;
            if (Abs(mVel.vz) < StandingSpeed)
                mVel.vz = 0;
        }
    }
}




/**
 * Probe the skater's movement segment, from just behind last frame's position,
 * for trigger zones, with this skater as pCurrentPlayer.  His command-point
 * collision flags are reset before the probe and executed flags after it.
 */
void CBruce::CheckForTriggers()
{
    static CVector last_valid;

    CVector check = mPos - mOldPos;

    if ((check.vx | check.vy | check.vz) != 0)
    {
        SLineInfo LInfo;
        CVector unit;

        last_valid = check;


        Utils_CalcUnit(unit, last_valid);
        CVector old = mOldPos - unit * 16;


        COPYVEC(LInfo.StartCoords, old);
        COPYVEC(LInfo.EndCoords, mPos);
        M3dColij_InitLineInfo(&LInfo);

        LInfo.RecordTriggerZoneHits = 1;



        Trig_ResetCPCollisionFlags(mIndex + 1);
        pCurrentPlayer = this;
        M3dZone_LineToItemNotSCached(&LInfo, 1);
        Trig_ResetCPExecutedFlags(mIndex + 1);
        pCurrentPlayer = 0;
    }
}

/**
 * Limit the movement of a skater who is bailing. He neither pushes nor jumps, a
 * limited bail or an invisible face keeps him from rising, and the friction set
 * by the bail script slows him down.
 */
void CBruce::HandleBailStates()
{
    if (!mInBail)
        return;

    mAcc.vx = 0;
    mAcc.vz = 0;
    mJumpPending = 0;
    mManIsJumping = 0;









    if (mLimitBailVel == DO_LIMIT || mPhysicsState == PHYSICS_ON_INVISIBLE)
    {
        if (mVel.vy < 0)
            mVel.vy = 0;
    }

    if (mHeavyFriction != 0)
    {
        mVel.vx -= ((mVel.vx / mHeavyFriction) * TimeScale) >> TimeScaleShift;
        mVel.vy -= ((mVel.vy / mHeavyFriction) * TimeScale) >> TimeScaleShift;
        mVel.vz -= ((mVel.vz / mHeavyFriction) * TimeScale) >> TimeScaleShift;
    }
    return;





























    // Some 200 lines below this return never run. What they held is a best guess:
    // the steps from one bail animation to the next, which bail scripts replaced.
    switch (mBailState)
    {
    case BAILSTATE_FACE_FALL:
        if (mFrame >= 15 && !mHeadHit && mPhysicsState == PHYSICS_ON_GROUND)
        {
            Vibrate(4, LargeMotor, 255);
            SFX_PlayX(SND_LANDWOOD2, NormalSoundVolume, 0);
            BloodSplat(SKATER_HEAD_BLOOD_HOOK, DefaultBloodSplatLimit);
            mHeadHit = 1;
            mVel.vx -= ((mVel.vx >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 2) * TimeScale) >> TimeScaleShift;
        }
        if (mFrame >= 16 && mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx -= ((mVel.vx >> 5) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 5) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 5) * TimeScale) >> TimeScaleShift;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
        {
            if (mAnim == SKATER_ANIM_FALLBACK)
                mBailState = BAILSTATE_GETUP;
            else
                mBailState = BAILSTATE_FACE_SLIDE;
        }
        break;

    case BAILSTATE_FACE_FALL_NO_ROLL:
        if (mFrame >= 15 && !mHeadHit && mPhysicsState == PHYSICS_ON_GROUND)
        {
            Vibrate(4, LargeMotor, 255);
            SFX_PlayX(SND_LANDWOOD2, NormalSoundVolume, 0);
            BloodSplat(SKATER_HEAD_BLOOD_HOOK, DefaultBloodSplatLimit);
            mHeadHit = 1;
            mVel.vx -= ((mVel.vx >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 2) * TimeScale) >> TimeScaleShift;
        }
        if (mFrame >= 16 && mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx -= ((mVel.vx >> 5) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 5) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 5) * TimeScale) >> TimeScaleShift;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
        {
            if (mAnim == SKATER_ANIM_FALLBACK)
                mBailState = BAILSTATE_GETUP;
            else
            {
                Debug_RunAnim(SKATER_ANIM_GETUP, __LINE__);
                mBailState = BAILSTATE_SLIDE_TRANSITION;
            }
        }
        break;

    case BAILSTATE_SLIDE_TRANSITION:
        if (mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx = 0;
            mVel.vy = 0;
            mVel.vz = 0;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
        {
            Debug_RunAnim1(SKATER_ANIM_FACESMASH, 99, __LINE__);
            mBailState = BAILSTATE_GETUP;
        }
        break;

    case BAILSTATE_FACE_SLIDE:
        if (mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx -= ((mVel.vx >> 5) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 5) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 5) * TimeScale) >> TimeScaleShift;
        }
        Debug_RunAnim1(SKATER_ANIM_FACESMASH, 30, __LINE__);
        mBailState = BAILSTATE_FACE_ROLL;
        break;

    case BAILSTATE_BACK_ROLL:
        if (mFrame >= 26 && mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx -= ((mVel.vx >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 2) * TimeScale) >> TimeScaleShift;
        }
        else if (mFrame >= 34 && mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx = 0;
            mVel.vy = 0;
            mVel.vz = 0;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
            mBailState = BAILSTATE_GETUP;
        break;

    case BAILSTATE_FACE_ROLL:
        if (mFrame >= 51 && mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx -= ((mVel.vx >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 2) * TimeScale) >> TimeScaleShift;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
            mBailState = BAILSTATE_GETUP;
        break;

    case BAILSTATE_NUTTING:
        if (mFrame < 18)
        {
            mVel.vx -= ((mVel.vx >> 4) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 4) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 4) * TimeScale) >> TimeScaleShift;
            mAcc.vy = 0;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
        {
            Debug_RunAnim1(SKATER_ANIM_FACESMASH, 76, __LINE__);
            mBailState = BAILSTATE_GETUP;
        }
        break;

    case BAILSTATE_SPLAT:
        if (mFrame >= 29 && mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx -= ((mVel.vx >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 2) * TimeScale) >> TimeScaleShift;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
        {
            Debug_RunAnim1(SKATER_ANIM_FALLBACK, 36, __LINE__);
            mBailState = BAILSTATE_GETUP;
        }
        break;

    case BAILSTATE_GETUP:
        if (mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx = 0;
            mVel.vy = 0;
            mVel.vz = 0;
        }
        if (mFrame >= BailSlideBoardFrame)
            BoardOn();
        if (mAnimFinished)
        {
            mBrakeMode = BRAKE_END;
            if (mManIsCrouched && mPad->Down.Pressed)
                Debug_RunAnim3(SKATER_ANIM_CROUCH, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            else
            {
                mManIsCrouched = 0;
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            }
            mInBail = 0;
            mVel.vz = 0;
            mVel.vy = 0;
            mVel.vx = 0;
            BoardOn();
        }
        break;
    }
}

/**
 * Probe both sides of the skater (at a wider distance while bailing) and
 * restore the starting position when walls on both sides push him.
 */
void CBruce::CheckSideCollisions()
{
    CVector Debounce = mPos;

    Sint32 SideCol = mInBail ? BailSideReach : SideReach;




    if (CheckSide(-1, SideCol, 1))
    {
        if (CheckSide(1, SideCol, 1))
        {
            mPos = Debounce;
        }
    }
    else if (CheckSide(1, SideCol, 1))
    {
        if (CheckSide(-1, SideCol, 1))
        {
            mPos = Debounce;
        }
    }
}

































/**
 * Run the update for the physics state the skater is in. On the ground he can
 * also start a slide with R2, and on a rail he is given the gap that waits for a grind.
 */
void CBruce::HandlePhysicsStates()
{
    switch (mPhysicsState)
    {
    case PHYSICS_ON_GROUND:




        mGrindLean = 0;
        mGrindLeanDir = 0;
        mGrindLeanAcc = 0;
        mGrindTime = 0;
        mNumGrinds = 0;

        mDontStickRail = 0;


        mGaps = 0;
        mpGrindGapTrick = 0;




        if (mBrakeMode == BRAKE_NOT && mInBail == 0
            && mManual == 0 && mAnim != SKATER_ANIM_CESS_SLIDE
            && mPad->RightTwo.Triggered != 0)
        {
            mPad->RightTwo.Triggered = 0;




            Sint32 Random = Rnd(128);
            if (Random >= 64)
                SFX_PlayX(SND_180A, NormalSoundVolume, 0);
            else
                SFX_PlayX(SND_180B, NormalSoundVolume, 0);

            Debug_RunAnim(SKATER_ANIM_CESS_SLIDE, __LINE__);
            mCess = 1;
        }

        DoOnGroundPhysics();
        DoManualPhysics();
        CheckSideCollisions();
        break;
    case PHYSICS_STOPPED:


        DoOnGroundPhysics();
        DoManualPhysics();
        mPos = mOldPos;
        CheckSideCollisions();
        break;
    case PHYSICS_ON_RAIL:




        if (mpGrindGapTrick != 0)
        {
            Trick_Trick(mpGrindGapTrick->Name, -mpGrindGapTrick->Score, SpinNone);
            SFX_PlayX(SND_GAP, NormalSoundVolume, 0);
            mpGrindGapTrick = 0;
        }







        for (Sint32 i = 0; i < CBruce::MAXGAP; i++)
        {

            if (mGapType[i] < SGapTrick::FirstKeptOnRail)
                mGapChecksum[i] = LostGapChecksum;

        }


        DoOnRailPhysics();
        break;
    case PHYSICS_IN_HANDPLANT:

        DoHandPlantPhysics();
        break;
    case PHYSICS_IN_FOOTPLANT:


        DoFootPlantPhysics();
        // Fall through to the airborne update in the same frame.
    case PHYSICS_IN_AIR:


        DoInAirPhysics();
        break;
    case PHYSICS_IN_WALLRIDE:

        mDontStickRail = 0;
        DoWallRidePhysics();

        break;
    case PHYSICS_IN_AIR_STICK_TO:

        DoInAirPhysics();
        if (mPhysicsState == PHYSICS_IN_AIR_STICK_TO)
        {
            if (XFrames - mInAirStickToStart > StickToStateFrames)
                StateTransition(PHYSICS_IN_AIR, __LINE__);
        }
        break;
    case PHYSICS_ON_INVISIBLE:

        DoOnGroundPhysics();
        break;
    }
}

/**
 * Brake while only Down is held on the ground. The skater slows down to a speed
 * that rises with the slope, then stops until Down is let go, unless the ground
 * is too steep to stand on.
 */
void CBruce::HandleBraking()
{
    enum {
        MinimumBrakeSpeed = 10 * ONE,
        SlowBrakeLimit = 48 * ONE,
        MinimumUpDot = 768,
        BrakeLockoutFrames = 2
    };
    Sint32 DownOnly;
    Sint32 BrakeVal;
    Sint32 Speed;
    Sint32 Angle;
    // A powerslide, manual or bail releases the skater from the stopped state.
    if (mCess != 0 || mManual != 0 || mInBail != 0 ||
        (mPhysicsState != PHYSICS_STOPPED && mPhysicsState != PHYSICS_ON_GROUND))
    {
        if (mPhysicsState == PHYSICS_STOPPED)
        {
            StateTransition(PHYSICS_ON_GROUND, __LINE__);
        }
        mBrakeMode = BRAKE_NOT;
        return;
    }



    DownOnly = 0;
    if ((mPad->Down.Pressed != 0 && mPad->Left.Pressed == 0 &&
         mPad->Right.Pressed == 0) ||
        (mAY > 0 && mAX == 0))
    {
        DownOnly = 1;
    }

    if (mPhysicsState == PHYSICS_STOPPED && !DownOnly)
    {
        StateTransition(PHYSICS_ON_GROUND, __LINE__);
    }







    /* The brake threshold rises with the slope of the surface underfoot. */
    Angle = -(mLastPolyNormal.vy * ONE) >> FRACBITS;










    if (Angle < MinimumUpDot)
        Angle = MinimumUpDot;
    BrakeVal = ONE - Angle;
    BrakeVal = (BrakeVal * (ONE + ONE / 2)) / 208;
    if (BrakeVal < MinimumBrakeSpeed)
        BrakeVal = MinimumBrakeSpeed;

    Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));



    if (mPhysicsState == PHYSICS_ON_GROUND && DownOnly)
    {
        if (BrakeVal < Speed)
        {
            Angle = mAY >> 4;
            if (mAY > 0)
            {
                mVel.vx -= (((mVel.vx * Angle) / 128) * TimeScale) >> TimeScaleShift;
                mVel.vy -= (((mVel.vy * Angle) / 128) * TimeScale) >> TimeScaleShift;
                mVel.vz -= (((mVel.vz * Angle) / 128) * TimeScale) >> TimeScaleShift;
            }
            else
            {
                mVel.vx -= ((mVel.vx >> 4) * TimeScale) >> TimeScaleShift;
                mVel.vy -= ((mVel.vy >> 4) * TimeScale) >> TimeScaleShift;

                mVel.vz -= ((mVel.vz >> 4) * TimeScale) >> TimeScaleShift;
            }
        }
        else if (BrakeVal <= MinimumBrakeSpeed)
        {
            StateTransition(PHYSICS_STOPPED, __LINE__);
            mVel.Set(0, 0, 0);
        }
    }

    // The animation is a slow brake or, from a higher speed or a crouch, a slide.
    // It runs backward when he is slow enough or Down is let go, and then he rolls
    // or crouches. Down has to be let go before the next one starts.
    switch (mBrakeMode)
    {
    case BRAKE_NOT:
        if (!DownOnly)
        {
            return;
        }
        if (BrakeVal < Speed)
        {
            if (mManIsCrouched == 0 && Speed < SlowBrakeLimit)
            {
                Debug_RunAnim(SKATER_ANIM_BRAKE_OLD, __LINE__);
                mBrakeMode = BRAKE_FOOTDOWN;
            }
            else
            {
                Debug_RunAnim(SKATER_ANIM_BRAKE_SLIDE, __LINE__);
                mBrakeMode = BRAKE_START;
            }
        }
        else
        {
            mBrakeMode = BRAKE_NOT;
        }
        mKickLockout = BrakeLockoutFrames;


        return;



    case BRAKE_START:
        if (!DownOnly || Speed < BrakeVal + mFrame * ONE)
        {
            mAnimFinished = 0;
            mAnimDir = -1;
            Sint32 temp = mStartFrame;
            mStartFrame = mTargetFrame;
            mTargetFrame = temp;
            mBrakeMode = BRAKE_RETURN;
            if (DownOnly)
            {
                Sint32 Random = Rnd(128);
                if (Random >= 64)
                    SFX_PlayX(SND_BRAKEA, NormalSoundVolume, 0);
                else
                    SFX_PlayX(SND_BRAKEB, NormalSoundVolume, 0);







                mDust.Reset(mTerrain, DUST_BRAKE);
            }
        }
        mKickLockout = BrakeLockoutFrames;
        return;



    case BRAKE_FOOTDOWN:
        if (!DownOnly || Speed < BrakeVal + mFrame * ONE)
        {
            mAnimFinished = 0;
            mAnimDir = -1;
            Sint32 temp = mStartFrame;
            mStartFrame = mTargetFrame;
            mTargetFrame = temp;
            mBrakeMode = BRAKE_FOOTBACK;
            if (DownOnly && mFrame > 4)
            {
                SFX_PlayX(SND_FOOTSLIDE, NormalSoundVolume, 0);
            }
        }
        mKickLockout = BrakeLockoutFrames;

        return;





    case BRAKE_RETURN:
        if (mAnimFinished != 0)
        {
            if (mManIsCrouched == 0)
                Debug_RunAnim2(SKATER_ANIM_CROUCH, CrouchLoopStart, 0, __LINE__);
            else
                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            mBrakeMode = BRAKE_END;
        }
        mKickLockout = BrakeLockoutFrames;
        return;


    case BRAKE_FOOTBACK:
        if (mAnimFinished != 0)
        {
            Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            mBrakeMode = BRAKE_END;
        }
        mKickLockout = BrakeLockoutFrames;
        return;


    case BRAKE_END:
        if (!DownOnly)
        {
            mBrakeMode = BRAKE_NOT;
        }
        return;

    default:
        return;
    }
}

/**
 * Advance the flip angle and consume one requested rotation whenever the
 * angle crosses a full-turn boundary; after the last one the angle and flip
 * speed are cleared.
 */
void CBruce::HandleFlips()
{
    if (mFlipNum != 0)
    {

        Sint32 old = mFlipAngle;
        mFlipAngle += (mFlipSpeed * TimeScale) >> TimeScaleShift;
        if (((mFlipAngle ^ old) & FullTurn) != 0)
        {

            if (--mFlipNum == 0)
            {
                mFlipAngle = 0;
                mFlipSpeed = 0;
            }
        }
    }
}

/**
 * End the game when the skater's play time runs out.  Free skate has no
 * timer; in auto-test the run quits after 100 frames, and a career
 * competition plays its end sound before Game_Over is called.  Only acts while
 * GState is zero.
 */
void CBruce::HandleTimer()
{
    if (GGame != GAME_PRACTICE)
    {
        Sint32 ticks;

        if (GAutoTest)
            ticks = AutoTestFrames - XFrames;
        else
            ticks = mPlayTime - XFrames;

        if (ticks < 0 && GState == 0)
        {
            if (GAutoTest != 0)
            {
                EndCode = ENDCODE_PLAYERQUIT;
            }
            else
            {
                if (GGame == GAME_CAREER && Levels[GLevel].isCompetition != 0)
                    SFX_PlayX(SND_BUZZER, NormalSoundVolume, 0);
                Game_Over();
            }
        }
    }
}



/**
 * Run one frame of the skater: timers, input, tricks and braking, then the state
 * he is in, collisions, a safe move to his new position, and his next velocity.
 */
void CBruce::DoPhysics()
{
    mDust.Update(this);
    mBlood.Update(this);

    WorldUp.Set(0, -ONE, 0);
    mAirGravity.Set(0, mTrickGravity * AIR_GRAVITY_PER_POINT, 0);


    // Three countdowns that stop at zero.
    if (mWasAir != 0)
    {
        mWasAir -= AirReachStep;
        if (mWasAir < 0)
            mWasAir = 0;
    }

    if (mMagicPoints != 0)
    {
        mMagicPoints -= 2;

        if (mMagicPoints <= 0)
            mMagicPoints = 0;
    }


    if (mMagicTime != 0)
    {
        mMagicTime -= 2;

        if (mMagicTime <= 0)
            mMagicTime = 0;
    }

    /* mJustUp holds the frame on which Up (or the stick pushed up) started
       being held on its own, and is cleared when it is let go. */
    if ((mPad->Up.Pressed != 0 || mAY < -ANALOGTRICKZONE) &&
        mPad->Left.Pressed == 0 && mPad->Right.Pressed == 0 && mAX == 0)
    {
        if (mJustUp == 0)
            mJustUp = XFrames;
    }
    else
        mJustUp = 0;

    mLastVel = mVel;


    BaddyCollisionCheck = 1;
    BulletCollisionCheck = 0;

    Trick_PlayerInit(0);

    HandleTimer();
    HandleFlips();
    FRUVectorsFromRotMatrix();
    HandleSpin();


    if (mPhysicsState != PHYSICS_IN_AIR)
        mIgnoreCar = 0;



    mAcc.vx = mAcc.vy = mAcc.vz = 0;

    HandleKick();
    HandleJump();

    if (mPhysicsState != PHYSICS_IN_WALLRIDE && mAnimFinished != 0)
    {

        switch (mAnim)
        {
        case SKATER_ANIM_WALLRIDE_LEFT:
        case SKATER_ANIM_WALLRIDE_RIGHT:
            if (mPhysicsState == PHYSICS_ON_GROUND)
                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            else
                Debug_RunAnim(SKATER_ANIM_IN_AIR_IDLE, __LINE__);
            break;
        }
    }



    HandleTricksNew();

    HandleBraking();


    if (mAnimFinished != 0)
    {
        switch (mAnim)
        {
        case 11:
        case SKATER_ANIM_FLAIL_HIT_BACK:


            if (mManIsCrouched != 0)
                Debug_RunAnim3(SKATER_ANIM_CROUCH, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            else


                Debug_RunAnim(SKATER_ANIM_IDLE, __LINE__);
            break;
        }
    }
















    /* Remember last frame's state, rotation and positions before this frame
       changes them. */
    mOldPhysicsState = mPhysicsState;
    mOldRotationMatrix = mRotationMatrix;
    mOldPos2 = mOldPos;
    mOldPos = mPos;


    HandleContinuousSounds();








    // Crouching raises the kick speed limit. Upright it falls by only 1/4096 of a unit in each frame.
    if (mManIsCrouched != 0)
    {
        mMaxKickSpeed = SKATER_SPEED_LIMIT(this, FastKickSpeedPoints);
    }
    else if (mMaxKickSpeed > SKATER_SPEED_LIMIT(this, KickSpeedPoints))
    {
        --mMaxKickSpeed;
    }

    if (mSpeedBoost != 0)
    {
        Sint32 NewMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel)) >> FRACBITS;
        mSpeedBoost--;
        mAcc.vx += mVel.vx / NewMag;
        mAcc.vy += mVel.vy / NewMag;
        mAcc.vz += mVel.vz / NewMag;
    }


    /* Make sure there is ground under the skater's current position, falling
       back to his safe position if there is not. */
    UberFrig(this, mPos, "restart at start of main physics loop");

    mSafePos = mPos;




    if (mInBail == 0)
        BoardOn();

    if (mPhysicsState != PHYSICS_IN_HANDPLANT)
        HandleStickToRail();


    if (mInBail != 0 && mAnim == SKATER_ANIM_FALLBACK && mFrame == HeadBloodAtFrame[mSkaterType])
    {
        BloodSplat(SKATER_HEAD_BLOOD_HOOK, DefaultBloodSplatLimit);
        mDust.Reset(mTerrain, DUST_BAIL);
    }


    mGrindTime++;

    if (mFrozen == 0)
    {
        HandlePhysicsStates();

        HandleBailStates();
    }





    if (mPhysicsState != PHYSICS_ON_GROUND)
    {
        mManual = 0;
    }
    else if (mManual == 0)
    {
        mManualTime = 0;
        mManualLeanDir = 0;
        mManualLeanAcc = 0;
        mManualLean = 0;
        mManualCheese = 0;
    }


    HandlePlayerCollisions();









    if (mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED)
    {
        Sint32 OldBul = BulletCollisionCheck;

        BulletCollisionCheck = 1;
        if (mUp.vx != 0 || mUp.vz != 0)
        {
            SLineInfo line_info;


            line_info.StartCoords.vx = mPos.vx;
            line_info.StartCoords.vy = mPos.vy;
            line_info.StartCoords.vz = mPos.vz;


            line_info.EndCoords.vx = line_info.StartCoords.vx + mUp.vx * HeadProbeHeight;
            line_info.EndCoords.vy = line_info.StartCoords.vy + mUp.vy * HeadProbeHeight;
            line_info.EndCoords.vz = line_info.StartCoords.vz + mUp.vz * HeadProbeHeight;

            M3dColij_InitLineInfo(&line_info);
            M3dZone_LineToItem(&line_info, 1);

            if (line_info.pItem != 0)
            {




                mUp.vx = 0;
                mUp.vy = -ONE;
                mUp.vz = 0;


                M3dUtils_NormaliseVector(&mFront);
                M3dUtils_NormaliseVector(&mUp);

                gte_ldopv1(&mFront);
                gte_ldopv2(&mUp);
                gte_op12();
                gte_stlvnl(&mRight);

                M3dUtils_NormaliseVector(&mRight);

                gte_ldopv1(&mUp);
                gte_ldopv2(&mRight);
                gte_op12();
                gte_stlvnl(&mFront);




                RotMatrixFromFRUVectors();

                ReflectHeadingVelocityInPlane(line_info.Normal, EighthTurn);

                mSameNormal = 0;
            }
        }







        if (mAnimLeanAngle != 0)
        {
            Sint32 MaxFrame = 0;

            switch (mAnim)
            {
            case SKATER_ANIM_CROUCH_TURN_LEFT:
            case SKATER_ANIM_CROUCH_TURN_RIGHT:
                MaxFrame = CrouchedPositiveLeanFrames;
                if (mAnimLeanAngle < 0)
                    MaxFrame = -CrouchedPositiveLeanFrames;
                break;
            case SKATER_ANIM_TURN_LEFT:
            case SKATER_ANIM_TURN_RIGHT:
                MaxFrame = StandingLeanFrames;
                if (mAnimLeanAngle < 0)
                    MaxFrame = -StandingLeanFrames;
                break;
            }

            if (MaxFrame != 0)
            {

                Sint32 reach = (mFrame * MAX_LEAN_DIST) / MaxFrame;
                SLineInfo line_info;

                line_info.StartCoords.vx = mPos.vx + mUp.vx * LeanProbeHeight;
                line_info.StartCoords.vy = mPos.vy + mUp.vy * LeanProbeHeight;
                line_info.StartCoords.vz = mPos.vz + mUp.vz * LeanProbeHeight;
                line_info.EndCoords = line_info.StartCoords;
                line_info.EndCoords.vx += mRight.vx * -reach;
                line_info.EndCoords.vy += mRight.vy * -reach;
                line_info.EndCoords.vz += mRight.vz * -reach;

                M3dColij_InitLineInfo(&line_info);
                M3dZone_LineToItemNotSCached(&line_info, 1);

                if (line_info.pItem != 0)
                {

                    mFrame = Abs((line_info.Distance * MaxFrame) / MAX_LEAN_DIST);

                    if (line_info.Distance < LeanContactDistance)
                    {
                        mPos.vx += line_info.Normal.vx * 2;
                        mPos.vy += line_info.Normal.vy * 2;
                        mPos.vz += line_info.Normal.vz * 2;
                    }
                }
            }
        }

        BulletCollisionCheck = OldBul;
    }


    if (mOnRail == 0)
    {
        Sint32 x = mPos.vx;
        Sint32 y = mPos.vy;
        Sint32 z = mPos.vz;
        mPos = mOldPos;
        MoveOriginTo(x, y, z);
    }



    CheckForTriggers();

    switch (mPhysicsState)
    {
    case PHYSICS_IN_AIR:
    case PHYSICS_ON_INVISIBLE:
    case PHYSICS_IN_AIR_STICK_TO:
        if (mAirTime == 0)
            mAirTime = XFrames;
        break;
    default:
        mAirTime = 0;
        mTrickGravity = DefaultTrickGravity;
        break;
    }



    if (mFrozen == 0)
    {
        mVel += ((mAcc * TimeScale) >> TimeScaleShift);
        LimitFinalSpeed();
    }
    else
    {
        mAcc.vx = mAcc.vy = mAcc.vz = 0;
    }
}
