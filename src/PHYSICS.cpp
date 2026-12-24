// PHYSICS.cpp -- Skater physics: ground, air, rail, wall-ride, manual and plant
// movement, collisions and bails, button input and trick scripts, trick
// scoring, and the skater's rolling, grind and wind sounds.
//
// The calls to Debug_RunAnim and its siblings pass __LINE__, and the demo holds
// the numbers of the original file, so each call stands on its original line.
// Blank runs stand where that file had lines that left no code.  An edit here
// has to leave every call on its line.




















#include "TYPES.h"
#include "globals.h"
#include "PHYSICS.h"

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
#include "SKATERRATINGS.h"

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

// Per-skater head-blood frame table, used by DoPhysics.
#include "HEADBLOODATFRAME.h"

// Functions defined below.
void GetFaceFlags(SLineInfo *line_info);
Sint32 PingPong(Sint32 a, Sint32 b, Sint32 fps);
void ProjectCVectorToPlane(CVector *vec, SVECTOR normal);
void CVectorRotateToPlane(CVector *InVector, SVECTOR *Normal, CVector *OutVector);
void UberFrig(CBruce *pSkater, CVector Pos, char *text);
Sint16 *Trick_Skip(Sint16 *pTrick);
void ExtraAnims_Reset(void);
void ExtraAnims_Add(Sint16 Anim);
void ExtraAnims_AddTrick(Sint16 *pTrick);
void ExtraAnims_AddTrickTable(Sint16 *pKeys);
Sint32 InterpolateFrame(Sint32 current, Sint32 target);

/** Return the low word of the magnitude. INT_MIN keeps its sign bit. */
static inline Sint32 PhysicsAbsolute(Sint32 value)
{
    const Uint32 sign = value >> 31;
    return (value ^ sign) - sign;
}

/** Return the magnitude of a signed 16-bit script operand. */
static inline Sint32 PhysicsShortAbsolute(Uint16 value)
{
    Sint32 sign = (Sint16)value >> 31;
    return (Sint16)((value ^ sign) - sign);
}

// Globals
/** Animation phases used by mBrakeMode. */
static const Sint32 BrakeIdle = 0;
static const Sint32 BrakeSliding = 1;
static const Sint32 BrakeReversingSlide = 3;
static const Sint32 BrakeWaitForRelease = 4;
static const Sint32 BrakeSlow = 5;
static const Sint32 BrakeReversingSlow = 6;

/** Initial sound volume for impacts and continuous loops. */
enum { SkaterSoundVolume = 8192 };

/**
 * Skater animations that the physics code selects by number, named after
 * how it uses them. Trick scripts play the others.
 */
enum {
    /** Rolling upright, and pushing off. */
    RollAnim = 0,
    KickAnim = 1,
    KickFinishAnim = 3,
    /** Take-off and landing. */
    OllieAnim = 4,
    LandAnim = 5,
    /** Leaning into a turn; the sign is that of mAnimLeanAngle before mirroring. */
    StandingNegativeLeanAnim = 6,
    StandingPositiveLeanAnim = 7,
    CrouchAnim = 8,
    CrouchedNegativeLeanAnim = 9,
    CrouchedPositiveLeanAnim = 10,
    /** Turning away after riding straight into a wall. */
    WallBounceAnim = 12,
    NollieAnim = 13,
    /** In the air after a jump, and after rolling off the ground or a wall. */
    JumpAirAnim = 14,
    CrouchedLandAnim = 25,
    CrouchedAirAnim = 26,
    StandingAirAnim = 27,
    /** Handplants. The second one reverses the skater on exit. */
    HandPlantAnim = 34,
    ReverseHandPlantAnim = 63,
    /** Wall rides, by the wall's side before mirroring. */
    WallOnLeftAnim = 35,
    WallOnRightAnim = 36,
    ManualAnim = 40,
    NoseManualAnim = 41,
    /** The bail in which the head hits the ground. */
    HeadBailAnim = 46,
    /** Braking: standing at low speed, otherwise sliding. */
    SlowBrakeAnim = 49,
    /** The first game's sliding and rolling bails. */
    BailSlideAnim = 54,
    BailRollAnim = 55,
    BrakeSlideAnim = 131,
    /** Sliding half turn on the ground. */
    CessSlideAnim = 130,
    BonelessAnim = 145
};

/** The crouch holds by playing back and forth between these two frames. */
enum { CrouchLoopStart = 19, CrouchLoopEnd = 26 };

/** Default animation IDs followed by the writable extra-animation workspace. */
Sint16 DefaultAnimations[362] = {
    RollAnim, KickAnim, 2, KickFinishAnim, OllieAnim, LandAnim,
    StandingNegativeLeanAnim, StandingPositiveLeanAnim, CrouchAnim,
    CrouchedNegativeLeanAnim, CrouchedPositiveLeanAnim, 11, WallBounceAnim,
    NollieAnim, JumpAirAnim, 16, 17, CrouchedLandAnim, CrouchedAirAnim,
    StandingAirAnim, 33, HandPlantAnim, WallOnLeftAnim, WallOnRightAnim, 37,
    38, 39, ManualAnim, NoseManualAnim, 42, 44, 45, HeadBailAnim, 47, 48,
    SlowBrakeAnim, BailSlideAnim, BailRollAnim, 56, 57, 58, 65, 66, 67, 68, 69, 70, 71, 72, 99,
    100, 101, 102, 103, 104, 123, 124, 125, 126, 128, 129, 132, 133,
    CessSlideAnim, BrakeSlideAnim, 135, 136, 137, 69, BonelessAnim, -1, -1,
};

/** Frame time and its square both carry eight fractional bits. */
enum { TimeScaleShift = 8 };

/** Ground steering and the lean animation use the same base angle. */
enum { GroundLeanLimit = 45 * ONE };

/** The skater's vertical acceleration depends on the riding state. */
enum {
    DefaultTrickGravity = 100,
    AirGravityPerPoint = 130,
    GroundGravity = 6500,
    WallRideGravity = 9000,
    RailGravity = 13000
};

/** Frames for the looping wall-ride stance on either side. */
static const Sint32 WallRideLoopStart = 7;
static const Sint32 WallRideLoopEnd = 9;
static const Sint32 WallRideLoopFPS = 15;

/** Heading deflections are in 1/4096 turns. Push speed uses 20.12 units. */
static const Sint32 DefaultReflectionAngle = 25;
static const Sint32 WallRideReflectionAngle = 200;
static const Sint32 ReflectionPushSpeed = 205;

/** Physics stat override, shared up axis, and active control scheme. */
Sint32 Cheat_StatsOverride = 0;
CVector WorldUp;
Sint32 SelectedControlScheme = 1;

/** Downward acceleration applied to gravity-driven gameplay objects. */
CVector WorldGravity(0, 8 * ONE, 0);

/** Current physics surface normal. */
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

/** Collision masks from the most recent face check. */
Sint32 Face_Air;
Sint32 Face_Skateable;
Sint32 Face_WallRide;
Sint32 Face_Visible;
Sint32 Face_Terrain;

/** Number of extra animations appended to the default table. */
Sint32 NumExtraAnims;

// Functions

/** The upper half of the fourth face word contains collision and terrain flags. */
static inline Uint32 PhysicsFaceFlags(const Uint32 *face)
{
    return face[3] >> 16;
}

/** Preserve the tag bit as a mask for mStickToInvisible. */
static inline Sint32 PhysicsFaceTag(const Uint32 *face)
{
    return PhysicsFaceFlags(face) & 0x20;
}

/** The skater stays 30 units off the surface. Keep offsets in one unsigned word. */
static const Uint32 SurfaceClearance = 30;

/** Measure ground and wall contacts from 70 units above the skater. */
static const Uint32 SurfaceProbeHeight = 70;
static const Uint32 ShortProbeDepth = 128;
static const Uint32 GroundProbeDepth = 256;
enum { SurfaceContactDistance = 116 };

/** Probe opposite the skater's up vector. Unsigned distances keep offsets in 32 bits. */
static inline void PhysicsSetSurfaceProbe(SLineInfo &line, const CBruce *bruce,
                                          Uint32 depth)
{
    line.StartCoords.vx = bruce->mPos.vx + bruce->mUp.vx * SurfaceProbeHeight;
    line.StartCoords.vy = bruce->mPos.vy + bruce->mUp.vy * SurfaceProbeHeight;
    line.StartCoords.vz = bruce->mPos.vz + bruce->mUp.vz * SurfaceProbeHeight;
    line.EndCoords.vx = line.StartCoords.vx - bruce->mUp.vx * depth;
    line.EndCoords.vy = line.StartCoords.vy - bruce->mUp.vy * depth;
    line.EndCoords.vz = line.StartCoords.vz - bruce->mUp.vz * depth;
}

/** Set the skater at the same clearance from every ground or wall contact. */
static inline void PhysicsMoveToSurface(CBruce *skater, const SLineInfo &line)
{
    skater->MoveOriginTo(
        line.Position.vx + line.Normal.vx * SurfaceClearance,
        line.Position.vy + line.Normal.vy * SurfaceClearance,
        line.Position.vz + line.Normal.vz * SurfaceClearance);
}

/**
 * Set the packed contact normal. A new contact also initializes its full-width
 * history. Following a surface preserves the previous normal.
 */
static inline void PhysicsSetContactNormal(CBruce *bruce, const SVECTOR &normal,
                                           bool remember = true)
{
    Sint32 _x = normal.vx;
    Sint32 _y = normal.vy;
    Sint32 _z = normal.vz;
    setVector(&bruce->mNormal, _x, _y, _z);
    if (remember)
    {
        setVector(&bruce->mOldNormal, _x, _y, _z);
    }
}

/** Track how long the normal stays the same before aligning the skater. */
static inline void PhysicsOrientToSurface(CBruce *bruce, const SLineInfo &line)
{
    if (line.Normal.vx == bruce->mNormal.vx
        && line.Normal.vy == bruce->mNormal.vy
        && line.Normal.vz == bruce->mNormal.vz)
    {
        bruce->mSameNormal++;
    }
    else
    {
        bruce->mSameNormal = 0;
        PhysicsSetContactNormal(bruce, line.Normal, false);
    }
    bruce->OrientToNormal();
}

/** Scale a turn by frame time. Restore the sign before shifting by eight bits. */
static inline Sint32 PhysicsScaledTurn(Sint32 angle, Uint32 timeScale)
{
    return Sint32(angle * timeScale) >> TimeScaleShift;
}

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
        const Uint32 *face = line_info->pFace;
        const Uint32 flags = PhysicsFaceFlags(face);
        Face_Air = flags & 0x40;
        Face_Skateable = (flags & 0x100) == 0;
        Face_WallRide = (flags & 0x80) == 0;
        const Uint32 renderFlags = face[0];
        Face_Terrain = (flags & 0x1E00) >> 9;
        Face_Visible = renderFlags & 0x80;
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
    Sint32 period = 60 / fps;
    Sint32 x = XFrames;
    Sint32 cycle = x / period;
    Sint32 dif = b - a;
    Sint32 doubleRange = dif << 1;
    Sint32 pos = cycle % doubleRange;
    if (dif < pos)
    {
        pos = doubleRange - pos;
    }
    return a + pos;
}

/** One full turn occupies the low twelve bits of a PlayStation angle. */
enum {
    PhysicsFullTurn = 4096,
    PhysicsHalfTurn = PhysicsFullTurn / 2,
    PhysicsQuarterTurn = PhysicsFullTurn / 4,
    PhysicsAngleMask = PhysicsFullTurn - 1
};

/** Height of the skater's rotation pivot in 20.12 coordinates. */
enum { SpinPivotHeight = 70 << 12 };

/**
 * Keep the rotation pivot fixed in world space. The transformed offset
 * changes with the orientation, so move the origin by the opposite delta.
 * The PS1 keeps the low 32 bits of each coordinate.
 */
static inline void PhysicsKeepPivot(CBruce *skater, const VECTOR &before,
                                    const VECTOR &after)
{
    const Uint32 x = skater->mPos.vx;
    const Uint32 y = skater->mPos.vy;
    const Uint32 z = skater->mPos.vz;
    skater->mPos.vx = x + before.vx - after.vx;
    skater->mPos.vy = y + before.vy - after.vy;
    skater->mPos.vz = z + before.vz - after.vz;
}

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

        zero.vz = 0;
        zero.vy = 0;
        zero.vx = 0;
        TransMatrix(&mRotationMatrix, &zero);
        TransMatrix(&SurfaceRotMatrix, &zero);

        v.vx = 0;
        v.vy = SpinPivotHeight;
        v.vz = 0;
        ApplyMatrixLV(&mRotationMatrix, &v, &v2);

        RotAngle.vz = 0;
        RotAngle.vy = 0;
        RotAngle.vx = 0;
        if (mRotateCount[0])
            RotAngle.vx = mRotateTotal[0] & PhysicsAngleMask;
        if (mRotateCount[2])
            RotAngle.vz = mRotateTotal[2] & PhysicsAngleMask;
        if (mFlipNum)
            RotAngle.vx = mFlipAngle & PhysicsAngleMask;

        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        ApplyMatrixLV(&mRotationMatrix, &v, &v3);

        PhysicsKeepPivot(this, v2, v3);
    }

    if (mManualLean)
    {
        MATRIX Rail_RotMatrix;
        SVECTOR RotAngle;

        RotAngle.vy = 0;
        RotAngle.vz = 0;
        RotAngle.vx = (mManualLean / 10) & PhysicsAngleMask;
        RotMatrixYXZ(&RotAngle, &Rail_RotMatrix);
        MulMatrix(&mRotationMatrix, &Rail_RotMatrix);
        this->FRUVectorsFromRotMatrix();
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
 * landing and no-trick flags, marks the take-off, resets the tap-turn buffer
 * (unless on an invisible face) and the spin locks, and tells the panel; in
 * game mode 2 the trick history is also cleared.  Does nothing while wall
 * riding or when the skater has no play time.
 */
void CBruce::Trick_TakeOff()
{
    Sint32 state = mPhysicsState;
    if (state == 5)
        return;
    Sint32 playTime = mPlayTime;
    if (playTime == 0)
        return;
    mPerfectLanding = 0;
    mSloppyLanding = 0;
    mTrickTookOff = 1;
    mNoTrick = 0;
    mAutoTurn = 15;
    if (state != 2)
    {
        this->ResetTrickBuffers();
    }
    mNoSpin = 0;
    mNoSpinScore = 0;
    Panel_TakeOff(this);
    if (GGame == 2)
    {
        this->History_Reset();
    }
}

/**
 * Records a trick with the panel.  A negative score is recorded as positive
 * with repeat-score depreciation turned off.  Ignored unless the skater has
 * taken off; in HORSE (game mode 7) it also ends the skater's play time.
 *
 * @param pName  Trick name.
 * @param Points  Trick score; a negative value exempts the trick from
 *                repeat-score depreciation.
 * @param Lock  Panel spin lock: 0 leaves the spins to the next trick, 1 takes
 *              the skater's spins now, 2 records the trick with no spins.
 */
void CBruce::Trick_Trick(char *pName, Sint32 Points, Sint32 Lock)
{
    if (mTrickTookOff == 0)
        return;


    if (GGame == GAME_HORSE)
        mPlayTime = 0;







    Sint32 flip;
    if (Points >= 0)
    {
        flip = 1;
    }
    else
    {
        Points = -Points;
        flip = 0;
    }
    mPanelData.Trick(pName, Points, Lock, flip);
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
    if (!mManual && !mNoSpinScore && PhysicsAbsolute(mTallyAngles) > 1500)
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



    if (mNum180Spins == 1 && mOldPhysicsState == PHYSICS_ON_INVISIBLE)

        mNum180Spins = 0;



    if (mNum180Spins == 0)
    {
        mPerfectLanding = 0;
        mSloppyLanding = 0;
    }


    if (mPerfectLanding)
        SFX_PlayX(188, SkaterSoundVolume, 0);

    if (mSloppyLanding)
        SFX_PlayX(189, SkaterSoundVolume, 0);


    mPanelData.TrickMessageRefresh();





    Sint32 trick_count = mPanelData.mTQStack;
    if ((trick_count == 0
         || (trick_count > 0
             && mPanelData.mTQ[trick_count - 1].locked != 0))
        && mNum180Spins != 0
        && (mOldPhysicsState != PHYSICS_ON_INVISIBLE || mNum180Spins > 1))
    {
        this->Trick_Trick(
            "OLLIE", mNum180Spins * -50, 0);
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
            if (mMagicPoints >= 3000)
            {
                mMagicPoints = 0;
                mMagicTime = 750;
            }
        }
        else
        {
            mMagicTime += mPanelData.mLandedTotal / 5;
            if (mMagicTime >= 751)
                mMagicTime = 750;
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
 * vibrates the pad.  In HORSE (game mode 7) it also ends the play time.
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
    {

        Crowd_Ahh(Score);
    }
    else
    {

        Crowd_Oww(Speed >> 12);
    }


    mBlood.Reset();







    Panel_Bail(this);
    mTrickAwarded = 0;
    mDoingWhatTrick = 0;
    this->Vibrate(8, 1, 150);
}

/**
 * Switch on a vibration motor in this skater's controller.  Nothing happens
 * when vibration is disabled for the player in the options or while a replay
 * is playing back; in HORSE (game mode 7) the pad index follows GHorsePlayer.
 *
 * @param time  Vibration duration.
 * @param motor  Controller actuator index.
 * @param value  Vibration intensity.
 */
void CBruce::Vibrate(Sint32 time, Sint32 motor, Sint32 value)
{
    Sint32 game = GGame;
    Sint32 index = mIndex;
    if (game == GAME_HORSE)
    {
        index ^= GHorsePlayer;
    }
    Sint32 padPtr = GCareer.Options.VibrationEnabled[index];
    if (padPtr != 0)
    {
        if (*(Sint32 *)&GVInfo1 != 2 && *(Sint32 *)&GVInfo2 != 2)
        {
            Pad_ActuatorOn(index & 0xFF, time & 0xFFFF, motor & 0xFF, value & 0xFF);
        }
    }
}

















/**
 * Moves the skater into a new physics state.  Entering the air or an
 * invisible face from anything but the other counts one more air; entering an
 * invisible face records the fall line from the front vector; leaving a
 * wallride for the air awards WALL RIDE and swaps the right and up axes back.
 * The rotation matrix is then rebuilt from the axes.
 *
 * @param NewState  Destination physics state.
 * @param line  Debug source line supplied by the caller and unused in this build.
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
        const Sint32 FallLineScale = 13000;
        mLastFallLine = mFront;
        mLastFallLine.vx = -Mips_FixMul(mLastFallLine.vx, FallLineScale);
        mLastFallLine.vy = Mips_FixMul(mLastFallLine.vy, FallLineScale);
        mLastFallLine.vz = -Mips_FixMul(mLastFallLine.vz, FallLineScale);
    }

    if (mPhysicsState == PHYSICS_IN_WALLRIDE && NewState == PHYSICS_IN_AIR)
    {
        Trick_Trick("WALL RIDE", 500, 1);

        if (mAnim == WallOnLeftAnim)
        {
            if ((mExtraFlags & CSuper::Mirrored) != 0)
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
            if ((mExtraFlags & CSuper::Mirrored) != 0)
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
 * animation.  Animation 0x82 played to frame 16 (which also clears mCess) or a
 * pending mFlipAfter toggles the model mirror flag. A pending mRotateAfter
 * turns the skater around by negating his front and right axes.
 */
void CBruce::MaybeFlipAnimationTransition()
{
    if (mAnim == CessSlideAnim
        && mFrame >= 16)
    {
        mCess = 0;
        mExtraFlags ^= CSuper::Mirrored;
    }
    if (mFlipAfter != 0)
    {

        mFlipAfter = 0;
        mExtraFlags ^= CSuper::Mirrored;
    }


    if (mRotateAfter != 0)
    {


        mRotateAfter = 0;
        mFront.vx = mRotationMatrix.m[0][2] =
            -mFront.vx;
        mFront.vy = mRotationMatrix.m[1][2] =
            -mFront.vy;
        mFront.vz = mRotationMatrix.m[2][2] =
            -mFront.vz;
        mRight.vx = mRotationMatrix.m[0][0] =
            -mRight.vx;
        mRight.vy = mRotationMatrix.m[1][0] =
            -mRight.vy;
        mRight.vz = mRotationMatrix.m[2][0] =
            -mRight.vz;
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
    RunAnim(x, 0, -1, -1);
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
    RunAnim(x, y, -1, -1);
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
    RunAnim(x, y, z, -1);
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









/** Bail and grind lists store signed byte offsets into the trick word stream. */
static const Sint32 TrickWordBytes = sizeof(*GTricks);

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
    StateTransition(PHYSICS_IN_AIR, 1041);


    if (BailNumber == DefaultBailScript)
    {
        Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

        if (Speed < 45 * ONE)
        {
            BailNumber = SlowBailScript;
        }
    }

    Sint32 Offset = GBailsList[BailNumber];

    TriggerTrick(GTricks + Offset / TrickWordBytes);
    UpdateScript();
    mDoingATrick = 0;
    return;



























    // The first game chose the bail here. The script now does this work.
    BoardOff();
    Debug_RunAnim2(BailSlideAnim, 0, 29, __LINE__);
    if (FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel)) > 45 * ONE)
        mBailState = BAIL_SLIDE;
    else
        mBailState = BAIL_SLOW;
    FlipToVelocity();

    if (Stats[mSkaterType].ComboID == SteamerComboID
        || Stats[mSkaterType].ComboID == UnassignedComboID)
    {
        SFX_PlayX(8, SkaterSoundVolume, 0);
        SFX_PlayX(2, SkaterSoundVolume, 0);
    }
    else if (Rnd(2))
        SFX_PlayX(9, SkaterSoundVolume, 0);
    else
        SFX_PlayX(10, SkaterSoundVolume, 0);
    mDoingATrick = 0;
}






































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



    copyVector(&N, &Normal);
    dot = Mips_CVecDotProd(V, &N);
    V->vx -= Mips_FixMul(dot, Normal.vx);
    V->vy -= Mips_FixMul(dot, Normal.vy);
    V->vz -= Mips_FixMul(dot, Normal.vz);
}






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
 * @param text  Unused collision message.
 */
void UberFrig(CBruce *pSkater, CVector Pos, char *text)
{
    // This collision trace format survives in the demo without a print call.
    const char *const collisionFormat = "%d: Collision (%d,%d,%d)\n";

    if (pSkater->mOnRail != 0)
        return;

    SLineInfo LInfo;

    // First look for ground below the proposed position.
    LInfo.StartCoords.vx = Pos.vx;
    LInfo.StartCoords.vy = Pos.vy;
    LInfo.StartCoords.vz = Pos.vz;
    LInfo.EndCoords = LInfo.StartCoords;
    LInfo.EndCoords.vy += 8000 * ONE;
    M3dColij_InitLineInfo(&LInfo);
    M3dZone_LineToItem(&LInfo, 1);
    if (LInfo.pItem != 0)
    {
        pSkater->CalculateDynamicLighting(
            LInfo.pFace, LInfo.pItem);
        return;
    }

    // Retry from above the position, leaving clearance over a hit.
    enum { RecoveryProbeLength = 400 * ONE };
    LInfo.StartCoords.vx = Pos.vx;
    LInfo.StartCoords.vy = Pos.vy;
    LInfo.StartCoords.vz = Pos.vz;
    LInfo.StartCoords.vy -= 300 * ONE;
    LInfo.EndCoords = LInfo.StartCoords;
    LInfo.EndCoords.vy += RecoveryProbeLength;
    M3dColij_InitLineInfo(&LInfo);
    M3dZone_LineToItem(&LInfo, 1);
    if (LInfo.pItem != 0)
    {
        pSkater->mPos.vx = LInfo.Position.vx;
        pSkater->mPos.vy = LInfo.Position.vy;
        pSkater->mPos.vz = LInfo.Position.vz;
        pSkater->mPos.vy -= 30 * ONE;
        pSkater->mOldPos = pSkater->mPos;
        return;
    }

    // Try the safe X coordinate while keeping the current Z.
    Sint32 safeX = pSkater->mSafePos.vx;
    LInfo.StartCoords.vx = safeX;
    LInfo.StartCoords.vy = pSkater->mPos.vy;
    LInfo.StartCoords.vz = pSkater->mPos.vz;
    LInfo.EndCoords = LInfo.StartCoords;
    Sint32 OldX = pSkater->mPos.vx;
    Sint32 OldOldX = pSkater->mOldPos.vx;
    pSkater->mPos.vx = safeX;
    pSkater->mOldPos.vx = safeX;
    LInfo.EndCoords.vy += RecoveryProbeLength;
    M3dColij_InitLineInfo(&LInfo);
    M3dZone_LineToItem(&LInfo, 1);
    if (LInfo.pItem != 0)
        return;





    // Try the safe Z coordinate with the original X coordinate.
    Sint32 safeZ = pSkater->mSafePos.vz;



    LInfo.StartCoords.vx = OldX;
    LInfo.StartCoords.vy = pSkater->mPos.vy;
    LInfo.StartCoords.vz = safeZ;
    LInfo.EndCoords = LInfo.StartCoords;
    pSkater->mPos.vx = OldX;
    pSkater->mOldPos.vx = OldOldX;
    pSkater->mPos.vz = safeZ;
    pSkater->mOldPos.vz = safeZ;
    LInfo.EndCoords.vy += RecoveryProbeLength;
    M3dColij_InitLineInfo(&LInfo);
    M3dZone_LineToItem(&LInfo, 1);
    if (LInfo.pItem != 0)
        return;



    // With no ground under either axis, restore the entire safe position.
    pSkater->mPos = pSkater->mSafePos;
    pSkater->mOldPos = pSkater->mPos;

    pSkater->mVel.vx = -pSkater->mVel.vz / 2;
    pSkater->mVel.vz = pSkater->mVel.vx / 2;











}

/**
 * Report the current trick score for the skater's last contact item.
 * The demo's trick object handler returns without using the report.
 */
void CBruce::FrigDarkenObject()
{
    // The first game validated a handle here. The demo checks the PSX pointer.
    if (mLastSItem && mLastPSX)
    {





        Sint32 Score = mPanelData.TotalScore();
        if (Score > 0)
            TrickOb_TrickedOnItem(mLastSItem, this, Score);
    }
}



/**
 * Record the trick object attached to the rail the skater has just reached.
 * The demo returns at once. The code after the return is the first game's, and
 * expects every rail start to carry two links. Some rails here have only one.
 */
void CBruce::TrickObRail()
{
    return;

    if (*OffsetList[mCurrentRailStart] == AssignedRailNode)
    {
        Uint16 *pLinks = Trig_GetLinksPointer(mCurrentRailStart);
        Sint16 *pTrickOb;

        // Either link can lead to the trick object. The other is the next rail.
        Sint16 *pNode = OffsetList[pLinks[1]];
        if (*pNode == AlternateTrickObjectNode || *pNode == TrickObjectNode)
        {
            pTrickOb = pNode;
        }
        else
        {
            pNode = OffsetList[pLinks[2]];
            if (*pNode == AlternateTrickObjectNode || *pNode == TrickObjectNode)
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

    Trick_Trick("Handplant", 1000, 1);
    Debug_RunAnim1(HandPlantAnim, 8, __LINE__);
    mDoingWhatTrick |= BailIfCircleHeld;
    StateTransition(PHYSICS_IN_HANDPLANT, 1416);
    SFX_PlayX(231, SkaterSoundVolume / 2, 0);

    mPos = mRailPos;
    // The entry offset is 30 raw fixed-point steps, also used in the first game.
    mPos.vy -= 30;

    TrickObRail();

    mDontStickRail = mCurrentRailStart;
    mVel.vx = 0;
    mVel.vy = 0 - mVel.vy;
    mVel.vz = 0;

}

#define PHYSICS_BALANCE_POINTS(skater) \
    PHYSICS_STAT_POINTS(skater, Cheat_StatsOverride, Balance, balance)
#define PHYSICS_BALANCE_STAT(skater) Sint32(PHYSICS_BALANCE_POINTS(skater))

/** Grinds and manuals share a steering step and a limit on total lean. */
enum { BalanceStep = 20, BalanceLimit = 4000 };

/** Starting lean is 30 units per balance point before damping. */
#define PHYSICS_MANUAL_LEAN(skater) (PHYSICS_BALANCE_POINTS(skater) * 30)

/** More balance reduces the drift away from the centre of the meter. */
#define PHYSICS_BALANCE_RESISTANCE(skater) \
    Sint32(PHYSICS_BALANCE_POINTS(skater) * 3 + 28)

/**
 * Scale a balance change by the duration of the trick. Divide the signed
 * low word toward zero. Lean and timer updates wrap at 32 bits.
 */
#define PHYSICS_TIMED_LEAN(lean, duration) \
    (Sint32((lean) * (duration)) / 80)

/**
 * Read the inputs for starting a grind or manual. The trick name selects
 * the matching lean and timer fields on CBruce.
 */
#define PHYSICS_READ_BALANCE(trick, lean, overrideValue, elapsed) \
    do {                                                          \
        (lean) = m##trick##LeanDir;                               \
        (overrideValue) = Cheat_StatsOverride;                    \
        (elapsed) = m##trick##Time;                               \
    } while (0)

/**
 * Damp the starting lean for a grind or manual, then scale it by elapsed time.
 * The first division rounds toward zero before the time adjustment.
 */
static inline Sint32 PhysicsDampedLean(const CBruce *skater, const Sint32 &direction,
                                    Sint32 overrideValue, Sint32 elapsed)
{
    const Uint32 lean = direction;
    return PHYSICS_TIMED_LEAN(
        Sint32(lean * (100 - PHYSICS_STAT_POINTS(
            skater, overrideValue, Balance, balance) * 15)) / 100,
        elapsed + 60);
}

static const Uint32 FastKickSpeedRating = 22;
static const Uint32 BaseSpeedRating = 39;
static const Uint32 FinalSpeedRating = 50;

/** Read the stat contribution to movement speed. */
static inline Uint32 PhysicsSkaterSpeed(const CBruce *bruce)
{
    return Stats[bruce->mSkaterType].Speed;
}

/** Read the board contribution to movement speed. */
static inline Uint8 PhysicsBoardSpeed(const CBruce *bruce)
{
    return bruce->mpBoardStats->speed;
}

/** Limit measured speed using the skater's current rating. */
static inline Sint32 PhysicsCappedSpeed(const CBruce *skater, Sint32 speed)
{
    if (speed > PHYSICS_SPEED_LIMIT(skater, BaseSpeedRating))
        return PHYSICS_SPEED_LIMIT(skater, BaseSpeedRating);
    return speed;
}

/** Use unsigned multiplication to wrap signed displacements in 20.12 format. */
static const Uint32 MovementUnit = ONE;

/** The skater rides 25 units above the rail. Sparks start at rail height. */
static const Uint32 RailHeightOffset = 25 * MovementUnit;

/** Minimum dot product of adjacent unit directions for a continuous grind. */
static const Sint32 RailJointMinDot = 2633;

/**
 * Play the grind start or end sound selected by the rail's spark setting.
 * Some materials share a sound across both settings.
 */
static inline void PlayGrindTransitionSound(
    bool sparks, Sint32 withSparks, Sint32 withoutSparks)
{
    if (sparks)
        SFX_PlayX(withSparks, SkaterSoundVolume, 0);
    else
        SFX_PlayX(withoutSparks, SkaterSoundVolume, 0);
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
    mPos.vy -= RailHeightOffset;
    mStickToRail = 0;
    mOnRail = 1;
    mGrindPos = mPos;
    mGrindStartPos = mPos;

    /* Switching rails clears the lean and takes 30 frames off the timer,
       down to zero. Repeating a rail adds 40 frames before damping. */
    if (mCurrentRailStart != mLastRailStart)
    {
        mGrindTime -= 30;
        if (mGrindTime < 0)
            mGrindTime = 0;
        mLastRailStart = mCurrentRailStart;
        mGrindLeanDir = 0;
    }
    else
    {
        mGrindTime += 40;
    }

    {
        Sint32 lean, overrideValue, elapsed;
        PHYSICS_READ_BALANCE(Grind, lean, overrideValue, elapsed);
        mGrindLeanDir = PhysicsDampedLean(this, lean, overrideValue, elapsed);
    }

    mNumGrinds = mNumGrinds + 1;

    switch (mRailType)
    {
    case 0:
        PlayGrindTransitionSound(mRailSparks != 0, 5, 5);
        break;
    case 1:
        PlayGrindTransitionSound(mRailSparks != 0, 213, 214);
        break;
    case 2:
        PlayGrindTransitionSound(mRailSparks != 0, 200, 200);
        break;
    case 3:
        PlayGrindTransitionSound(mRailSparks != 0, 215, 214);
        break;
    }

    StateTransition(PHYSICS_ON_RAIL, 1502);
    mDoingATrick = 1;
    mComboCounter = mComboCounter + 1;
    mRails = mRails + 1;
    TrickObRail();

    /* The approach from the last ground position to the rail, flattened and
       turned a quarter turn; its dot with the rail direction tells which side
       of the rail the skater came from. */
    CVector mSideVel =
        mRailPos - mLastGroundPos;
    mSideVel.vy = 0;
    Sint32 temp = mSideVel.vx;
    mSideVel.vx = mSideVel.vz;
    mSideVel.vz = 0 - temp;

    Sint32 FrontDot = Mips_CVecDotProd(
        &mRailDir, &mFront);
    Sint32 RightDot = Mips_CVecDotProd(
        &mRailDir, &mRight);
    Sint32 VelDot = Mips_CVecDotProd(
        &mRailDir, &mSideVel);

    if (mDontStickRail != mCurrentRailStart)
    {
        mRail_RightOfRail = 0;
        mRail_FrontSide = 0;
        if (VelDot > 0)
            mRail_RightOfRail = 1;
        mRail_SkaterFlipped = 0;
        if ((mExtraFlags & CSuper::Mirrored) != 0)
            mRail_SkaterFlipped = 1;
        if (mRail_RightOfRail != mRail_SkaterFlipped)
            mRail_FrontSide = 1;
    }

    mRail_Backwards = 0;
    mRail_Parallel = 0;
    if (PhysicsAbsolute(RightDot) < 2867)
    {
        mRail_Parallel = 1;
        if (FrontDot > 0)
            mRail_Backwards = 1;
    }
    else
    {
        if ((mExtraFlags & CSuper::Mirrored) != 0)
            RightDot = 0 - RightDot;
        if (RightDot < 0)
            mRail_Backwards = 1;
    }
    mDontStickRail = mCurrentRailStart;

    /* Scan the last 60 frames for two presses of the held cardinal direction.
       Other buttons may be pressed between the two taps. */
    const Sint32 DoubleTapFrames = 60;
    const Sint32 RailQueueFrames = 30;
    Sint32 Direction = this->GetDirection();
    if (Direction >= 1 && Direction <= 4)
    {
        Sint32 LastEvent = mEventQueuePos - 1;
        Sint32 FoundFirst = 0;
        if (LastEvent < 0)
            LastEvent = ButtonEventCount - 1;

        Sint32 Event = GetPreviousPressedEvent(
            LastEvent, 0, DoubleTapFrames, LastEvent);
        while (Event >= 0)
        {
            if (mEventQueue[Event].Button == Direction)
            {
                if (FoundFirst)
                {
                    Direction += 8;
                    break;
                }
                FoundFirst = 1;
            }
            Event = GetPreviousPressedEvent(
                Event, 1, DoubleTapFrames, LastEvent);
        }
    }

    mRail_BadLedge = 0;
    if (mRail_LedgeType != 0)
    {
        mRail_BadLedge =
            (Uint32)(mRail_LedgeType >> 1) ^
            mRail_RightOfRail ^
            (Uint32)((mRail_Direction + 1) >> 1);
    }

    Sint32 RailTrick =
        mRail_RightOfRail
        + mRail_Parallel * 2
        + mRail_Backwards * 4
        + mRail_SkaterFlipped * 8
        + Direction * 16;
    CVector Vel = mRailDir;

    Vel *= PHYSICS_STAT_POINTS(
        this, Cheat_StatsOverride, Speed, speed) + 5;
    mVel += Vel;
    mRailFlip = 1;
    mRailSparks = 0;

    if (mpRailTrickQueued != 0 &&
        XFrames - mRailTrickTime < RailQueueFrames)
    {
        this->TriggerTrick(mpRailTrickQueued);
        mpRailTrickQueued = 0;
    }
    else
    {
        this->TriggerTrick(RailTrick);
    }
    this->UpdateScript();
}

/** Allow the same unfinished rotation on a rail or on the ground. */
enum { FlipLandingTolerance = 300 };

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

    if (mDontStickTimer <= 0)
        goto try_stick;
    --mDontStickTimer;
    mOnRail = 0;

cleanup:
    mStickToRail = 0;
    return;

try_stick:
    if (!mPad->Triangle.Pressed || mInBail ||
        (mPhysicsState == PHYSICS_ON_INVISIBLE && mVel.vy > 0) ||
        mRailInhibit)
        goto cleanup;
    if (mStickToRail == 0)
        return;
    if (mOnRail != 0)
        goto cleanup;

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
            if ((mFlipAngle & PhysicsAngleMask) < PhysicsFullTurn - FlipLandingTolerance)
                Bailing = 1;
        }
        else if ((mFlipAngle & PhysicsAngleMask) > FlipLandingTolerance)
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














    if (mVel.vy < 0 && PhysicsAbsolute(mUp.vy) < 3000 &&
        PhysicsAbsolute(mNormal.vy) < 1500 && PhysicsAbsolute(mRight.vy) < 1500 &&
        mPad->Up.Pressed)
    {

        StartHandPlant();
        return;
    }




    if (mTrickTookOff != 0)
    {






        StartGrind();
        return;
    }
    goto cleanup;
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
                if ((mFlipAngle & PhysicsAngleMask) < PhysicsFullTurn - FlipLandingTolerance)
                    Bailing = 1;
            }


            else if ((mFlipAngle & PhysicsAngleMask) > FlipLandingTolerance)
            {
                Bailing = 1;
            }
        }

        if (Bailing != 0)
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
        PerfectLandingDot = 4034,
        SloppyLandingDot = 2896,
        PerpendicularBailDot = 1638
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
        CVector InplaneFront;

        PlaneUnitVector = InplaneVel;
        M3dUtils_NormaliseVector(&PlaneUnitVector);

        InplaneFront = mFront;
        ProjectCVectorToPlane(&InplaneFront, Normal);
        M3dUtils_NormaliseVector(&InplaneFront);

        // A backwards landing counts as aligned, too.
        Dot = PhysicsAbsolute(Mips_CVecDotProd(&PlaneUnitVector, &InplaneFront));
        if (Dot >= PerfectLandingDot)
            mPerfectLanding = 1;

        if (Dot < SloppyLandingDot)

            mSloppyLanding = 1;









        if (Dot < PerpendicularBailDot)
        {
            Sint32 RightDot;
            VECTOR v;
            CVector vv;

            this->FlipToVelocity();





            RightDot = Mips_CVecDotProd(&InplaneVel, &mRight);






            vv = mOldPos - mOldPos2;
            copyVector(&v, &vv);


            Sint32 xyMagnitude = PhysicsAbsolute(vv.vx) + PhysicsAbsolute(vv.vy);
            if (xyMagnitude + PhysicsAbsolute(vv.vz) > 8 * ONE)
            {
                setVector(&v, vv.vx >> 4, vv.vy >> 4, vv.vz >> 4);
            }


            VectorNormal(&v, &v);

            setVector(&mFront, -v.vx, -v.vy, -v.vz);

            copyVector(&mUp, &Normal);

            gte_ldopv1(&mFront);
            gte_ldopv2(&mUp);
            gte_op12();
            gte_stlvnl(&mRight);
            gte_ldopv1(&mUp);
            gte_ldopv2(&mRight);
            gte_op12();
            gte_stlvnl(&mFront);

            this->RotMatrixFromFRUVectors();



            if (mExtraFlags & CSuper::Mirrored)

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
    TriggerTrick(GTricks + Offset / TrickWordBytes);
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



    if (++mEventQueuePos == ButtonEventCount)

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
        Event = ButtonEventCount - 1;
    while (Event != mEventQueuePos)
    {
        if (mEventQueue[Event].Button == Button && mEventQueue[Event].Pressed == Pressed)
        {
            mEventQueue[Event].Button = 0;
            return;
        }
        Event--;
        if (Event < 0)
            Event = ButtonEventCount - 1;
    }
}

/** Stick positions from -40 through 40 count as neutral for direction input. */
enum { StickDeadZone = 40 };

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
        0, 1, 2, 2,
        3, 5, 7, 7,
        4, 6, 8, 8,
        4, 6, 8, 8,
    };

    Sint32 Direction = mPad->Up.Pressed + mPad->Down.Pressed * 2 + mPad->Left.Pressed * 4 +
                    mPad->Right.Pressed * 8;
    if (mAY < -StickDeadZone)
        Direction |= 1;
    if (mAY > StickDeadZone)
        Direction |= 2;
    if (mAX < -StickDeadZone)
        Direction |= 4;
    if (mAX > StickDeadZone)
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
    ButtonRecord(1, Direction == 1);
    ButtonRecord(2, Direction == 2);
    ButtonRecord(3, Direction == 3);
    ButtonRecord(4, Direction == 4);
    ButtonRecord(5, Direction == 5);
    ButtonRecord(6, Direction == 6);
    ButtonRecord(7, Direction == 7);
    ButtonRecord(8, Direction == 8);

    ButtonRecord(9, mPad->Circle.Pressed);
    ButtonRecord(10, mPad->Square.Pressed);
    ButtonRecord(11, mPad->X.Pressed);
    ButtonRecord(12, mPad->Triangle.Pressed);
    ButtonRecord(14, mPad->LeftTwo.Pressed);
    ButtonRecord(16, mPad->RightTwo.Pressed);
}

/**
 * Adds a trick request to the skater's ten-entry pending trick queue, ignoring
 * it when the queue is full.  A Triangle trick is instead kept as the pending
 * rail trick.
 *
 * @param pTrick Trick script to queue.
 * @param Button Event button number that completed the trick (12 is Triangle).
 * @param EventTime Time of the triggering button event.
 */
void CBruce::QueueTrick(Sint16 *pTrick, Sint32 Button, Sint32 EventTime)
{
    if (mTricksQueued == TrickQueueSize)
        return;
    if (Button == 12)
    {
        mpRailTrickQueued = pTrick;
        mRailTrickTime = EventTime;
        return;
    }
    {
        Sint32 Head = (mTrickQueueTail + mTricksQueued) % TrickQueueSize;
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
 * less than 180 frames ago.
 */
void CBruce::UpdateQueue()
{
    if (mDoingATrick != 0)
        return;
    if (mInBail != 0)
        return;
    if (mTricksQueued == 0)
        return;

    if (mPhysicsState != PHYSICS_IN_AIR && mPhysicsState != PHYSICS_ON_INVISIBLE)
    {
        mTricksQueued = 0;
    }
    else
    {
        if (XFrames - mTrickQueue[mTrickQueueTail].Time < 180)
        {
            mActionButton = mTrickQueue[mTrickQueueTail].Button;
            mActionButtonEventTime = mTrickQueue[mTrickQueueTail].EventTime;
            this->TriggerTrick(mTrickQueue[mTrickQueueTail].pTrick);
        }
        mTrickQueueTail = (mTrickQueueTail + 1) % TrickQueueSize;
        mTricksQueued--;
    }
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
        Event = ButtonEventCount - 1;
    while (Event != mEventQueuePos)
    {
        if (mEventQueue[Event].Button == mActionButton && !mEventQueue[Event].Pressed &&
            mEventQueue[Event].Time > mActionButtonEventTime)
        {
            return 0;
        }
        Event--;
        if (Event < 0)
            Event = ButtonEventCount - 1;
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
 * @return The matching queue position, or -1 if none is found.
 */
Sint32 CBruce::GetPreviousPressedEvent(Sint32 Event, Sint32 Skip, Sint32 Time, Sint32 Top)
{
    Event -= Skip;
    if (Event < 0)
        Event += ButtonEventCount;
    for (;;)
    {
        if (mEventQueue[Event].Button)
        {
            if (Time < XFrames - mEventQueue[Event].Time)
                return -1;
            if (mEventQueue[Event].Pressed)
                return Event;
        }
        Event--;
        if (Event < 0)
            Event = ButtonEventCount - 1;
        if (Event == Top)
            return -1;
    }
}

/** The trick file stores byte offsets to signed 16-bit script entries. */
#define TRICK_AT_BYTE_OFFSET(offset) \
    (Sint16 *)((Uint8 *)GTricks + (offset))

/** The timing word packs a special-trick flag above a 12-bit input window. */
static const Sint32 TrickNeedsMagic = 1 << 15;
static const Sint32 TrickTimeMask = (1 << 12) - 1;

/**
 * Match the recent button-event history against the current skater's trick
 * key table and queue the tricks whose button sequences are complete.  Only
 * runs in the air, on an invisible face or in stick-to air, and not while
 * bailing; special tricks also need magic time.
 */
void CBruce::MaybeTriggerTrick()
{
    Sint16 *pKeys;

    if (mInBail == 0)
    {
        pKeys = TRICK_AT_BYTE_OFFSET(GTricksKeys[mSkaterType]);
        if (mPhysicsState >= PHYSICS_IN_AIR
            && mPhysicsState <= PHYSICS_IN_AIR_STICK_TO)
        {
            while (*pKeys != 0)
            {
                Sint16 NumButtons;
                Sint16 *pTrick;
                Sint16 Time;
                Sint32 Special;
                Sint16 *pKey;
                Sint16 ActionButton;
                Sint16 Button1;
                Sint32 LastEvent;
                Uint32 ActionButtonEventTime;

                NumButtons = *pKeys++;
                pKeys += NumButtons;
                pTrick = TRICK_AT_BYTE_OFFSET(*pKeys++);
                Time = *pKeys++;
                Special = Time & TrickNeedsMagic;
                Time &= TrickTimeMask;
                ActionButton = pKeys[-3];
                pKey = pKeys - 5;
                Button1 = pKeys[-4];
                LastEvent = mEventQueuePos - 1;
                if (LastEvent < 0)
                    LastEvent = ButtonEventCount - 1;

                if (Special == 0 || mMagicTime != 0)
                {
                    if (NumButtons == 2 && Button1 > 0 && Button1 < 9)
                    {
                        Sint32 Event2;
                        Sint32 Direction;
                        Sint32 Event1;

                        Event1 = GetPreviousPressedEvent(
                            LastEvent, 0, Time, LastEvent);
                        if (Event1 == -1)
                            continue;

                        Event2 = GetPreviousPressedEvent(
                            Event1, 1, Time, LastEvent);
                        Direction = GetDirection();
                        if (Direction == 0 && Event2 == -1)
                            continue;

                        if (Event2 != -1)
                        {
                            if (mEventQueue[Event1].Button == Button1 &&
                                mEventQueue[Event2].Button == ActionButton)
                            {
                                ActionButtonEventTime =
                                    mEventQueue[Event2].Time;
                                ButtonRemoveLast(Button1, 1);
                            }
                            else if (mEventQueue[Event2].Button == Button1 &&
                                     mEventQueue[Event1].Button == ActionButton)
                            {
                                ButtonRemoveLast(Button1, 1);
                                ActionButtonEventTime =
                                    mEventQueue[Event1].Time;
                            }
                            else if (Direction == Button1)
                            {
                                if (mEventQueue[Event1].Button == ActionButton)
                                {
                                    ActionButtonEventTime =
                                        mEventQueue[Event1].Time;
                                }
                                else if (mEventQueue[Event2].Button == ActionButton)
                                {
                                    ActionButtonEventTime =
                                        mEventQueue[Event2].Time;
                                }
                                else
                                {
                                    continue;
                                }
                            }
                            else
                            {
                                continue;
                            }
                        }
                        else
                        {
                            if (Direction != Button1 ||
                                mEventQueue[Event1].Button != ActionButton)
                                continue;
                            ActionButtonEventTime =
                                mEventQueue[Event1].Time;
                        }

                        ButtonRemoveLast(ActionButton, 1);
                        QueueTrick(pTrick, ActionButton, ActionButtonEventTime);
                        continue;
                    }
                    else
                    {
                        Sint32 Event1;
                        Sint32 Event2;
                        Sint32 OtherButton[10];
                        Sint32 OtherButtonIndex;

                        Event1 = GetPreviousPressedEvent(
                            LastEvent, 0, Time, LastEvent);
                        if (Event1 == -1)
                            return;
                        Event2 = GetPreviousPressedEvent(
                            Event1, 1, Time, LastEvent);
                        OtherButtonIndex = 0;
                        if (Event2 != -1)
                        {
                            if ((mEventQueue[Event1].Button == Button1 &&
                                 mEventQueue[Event2].Button == ActionButton) ||
                                (mEventQueue[Event2].Button == Button1 &&
                                 mEventQueue[Event1].Button == ActionButton))
                            {
                                if (mEventQueue[Event1].Button == ActionButton)
                                    ActionButtonEventTime = mEventQueue[Event1].Time;
                                else
                                    ActionButtonEventTime = mEventQueue[Event2].Time;

                                Sint32 ButtonsLeft;
                                Sint32 EventX;

                                ButtonsLeft = NumButtons - 2;
                                EventX = Event2;
                                while (ButtonsLeft != 0)
                                {
                                    const Sint16 WantButton = *pKey--;
                                    EventX = GetPreviousPressedEvent(
                                        EventX, 1, Time, LastEvent);
                                    if (EventX == -1 ||
                                        mEventQueue[EventX].Button != WantButton)
                                        break;
                                    if (OtherButtonIndex < 10)
                                    {
                                        OtherButton[OtherButtonIndex++] =
                                            mEventQueue[EventX].Button;
                                    }
                                    --ButtonsLeft;
                                }

                                if (ButtonsLeft == 0)
                                {
                                    ButtonRemoveLast(Button1, 1);
                                    ButtonRemoveLast(ActionButton, 1);
                                    Sint32 i;
                                    for (i = 0; i < OtherButtonIndex; ++i)
                                        ButtonRemoveLast(OtherButton[i], 1);
                                    QueueTrick(
                                        pTrick, ActionButton, ActionButtonEventTime);
                                    return;
                                }
                            }
                        }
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

    if (Frame == 10001)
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
 * This demo uses 16-bit commands and operands in tricks.bin. Names include
 * a terminating zero. Each command starts on a halfword boundary.
 * The animation scan must skip exactly the operands the skater reads,
 * including the single point value for ScriptHoldTrick.
 */
enum TrickScriptCommand {
    ScriptNoOp = 0x00,
    ScriptSetAnim = 0x01,
    ScriptRunAnim = 0x02,
    ScriptReverseAnim = 0x03,
    ScriptEnd = 0x07,
    ScriptAdvanceFrames = 0x09,
    ScriptSetPoints = 0x0A,
    ScriptSetName = 0x0B,
    ScriptAwardTrick = 0x0C,
    ScriptWaitForFrame = 0x0D,
    ScriptSetFrozen = 0x0E,
    ScriptSetVelocity = 0x0F,
    ScriptWaitWhileHeld = 0x10,
    ScriptHoldWhilePressed = 0x11,
    ScriptBranchIfHeld = 0x12,
    ScriptPauseAnim = 0x13,
    ScriptClampAnim = 0x14,
    ScriptBranch = 0x15,
    ScriptWaitOneFrame = 0x16,
    ScriptHoldTrick = 0x17,
    ScriptPingPong = 0x18,
    ScriptSetOffTrick = 0x19,
    ScriptWaitForRailExit = 0x1A,
    ScriptSetRailFlip = 0x1B,
    ScriptBounceAnim = 0x1C,
    ScriptSetFrameRate = 0x1D,
    ScriptBail = 0x1E,
    ScriptSetDebug = 0x1F,
    ScriptClearTrick = 0x20,
    ScriptRotateY = 0x21,
    ScriptFlipSkater = 0x22,
    ScriptSetGrindTweak = 0x23,
    ScriptBranchIfParallel = 0x24,
    ScriptBranchIfBackwards = 0x25,
    ScriptBranchIfRightOfRail = 0x26,
    ScriptBranchIfFrontSide = 0x27,
    ScriptBranchIfRailFlipped = 0x28,
    ScriptSetRailSparks = 0x29,
    ScriptSetJumpTrick = 0x2A,
    ScriptStartRotation = 0x2B,
    ScriptWaitForRotation = 0x2C,
    ScriptSetRailSlack = 0x2D,
    ScriptSetHeavyFriction = 0x2E,
    ScriptBranchIfAirborne = 0x2F,
    ScriptBloodSplat = 0x30,
    ScriptRecoverFromBail = 0x31,
    ScriptBoardOn = 0x32,
    ScriptBoardOff = 0x33,
    ScriptBranchIfBadLedge = 0x34,
    ScriptFlipAfter = 0x35,
    ScriptPlaySound = 0x36,
    ScriptPlaySoundAtVolume = 0x37,
    ScriptPlaySoundAtPitch = 0x38,
    ScriptRandomBranch = 0x39,
    ScriptBranchIfSwitch = 0x3A,
    ScriptDisableSpin = 0x3B,
    ScriptEnableSpin = 0x3C,
    ScriptCall = 0x3D,
    ScriptReturn = 0x3E,
    ScriptSetRailBailNumber = 0x3F,
    ScriptSetBailNumber = 0x40,
    ScriptBranchIfLedge = 0x41,
    ScriptMoveSideways = 0x42,
    ScriptBranchIfFlipped = 0x43,
    ScriptSetGravity = 0x44,
    ScriptVibrate = 0x45,
    ScriptResetDust = 0x46,
    ScriptBranchIfFaster = 0x47,
    ScriptBranchIfFrameReached = 0x48
};

/**
 * Advance the active skater-animation script until an opcode requests a wait.
 *
 * Script commands update animation frames, velocity, trick state, sounds, and
 * several gameplay flags.  Branch commands store byte offsets into
 * the loaded GTricks image. ScriptCall saves a single return cursor for
 * ScriptReturn.
 */
void CBruce::UpdateScript()
{
    Sint32 Done = 0;

    while (!Done)
    {
        switch (*mpTrick)
        {
        case ScriptSetAnim:
            mpTrick++;
            mAnim = *mpTrick++;
            mFrame = 0;
            break;

        case ScriptSetPoints:
            mpTrick++;
            mTrickPoints = *mpTrick++;
            break;

        case ScriptSetName:
        {
            mpTrick++;
            mpTrickName = (char *)mpTrick;
            char *pSkip = mpTrickName;
            while (*pSkip != '\0')
                ++pSkip;
            // Advance past the terminator and align to the next halfword.
            pSkip = (char *)(((Uint32)pSkip + sizeof(Sint16)) & ~1);
            mpTrick = (Sint16 *)pSkip;
            break;
        }

        case ScriptRunAnim:
            mpTrick++;
            Debug_RunAnim(mAnim, __LINE__);
            break;


        case ScriptReverseAnim:
        {
            mpTrick++;
            Sint32 temp = mStartFrame;
            mAnimFinished = 0;
            mAnimDir = -mAnimDir;
            mStartFrame = mTargetFrame;
            mTargetFrame = temp;




            break;
        }

        case ScriptAdvanceFrames:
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


        case ScriptAwardTrick:
            mpTrick++;
            if (mPhysicsState == PHYSICS_ON_RAIL)
            {
                Trick_Trick(mpTrickName, mTrickPoints, 1);
            }
            else
            {
                Trick_Trick(mpTrickName, mTrickPoints, 0);
            }
            mTrickAwarded = 1;
            break;

        case ScriptWaitForFrame:
        {
            Sint32 targetFrame = GetScriptFrame(mpTrick[1]);
            if (mFrame * mAnimDir >= targetFrame * mAnimDir
                || mAnimFinished != 0)
            {
                mpTrick += 2;
                break;
            }
            Done = 1;

            break;
        }


        case ScriptEnd:
            mpTrick++;
            mDoingATrick = 0;
            mDoingAScript = 0;
            mCanStartNextTrick = 1;
            Done = 1;




            break;

        case ScriptSetFrozen:
            mpTrick++;
            mFrozen = *mpTrick++;




            break;

        case ScriptSetVelocity:
            mpTrick++;
            mVel.vx = *mpTrick++ * ONE;
            mVel.vy = *mpTrick++ * ONE;
            mVel.vz = *mpTrick++ * ONE;




            break;


        case ScriptWaitWhileHeld:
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

        case ScriptHoldTrick:
            mpTrick++;
            Trick_HoldTrick(*mpTrick++);


            break;



        case ScriptHoldWhilePressed:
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


        case ScriptBranchIfHeld:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (ActionButtonHeld() != 0)
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);





            break;
        }

        case ScriptPauseAnim:
            mpTrick++;
            mAnimMode = AnimHold;



            break;

        case ScriptClampAnim:
            mpTrick++;
            mAnimMode = AnimRunToTarget;




            break;

        case ScriptWaitOneFrame:
            mpTrick++;
            Done = 1;




            break;

        case ScriptBranch:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            mpTrick = TRICK_AT_BYTE_OFFSET(Offset);





            break;
        }


        case ScriptPingPong:
            mpTrick++;
            mPingPongEnd = GetScriptFrame(*mpTrick++);
            mPingPongStart = mFrame;

            mPingPongFrame = XFrames;
            mAnimMode = AnimPingPong;




            break;


        case ScriptSetOffTrick:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            mpOffTrick = TRICK_AT_BYTE_OFFSET(Offset);





            break;
        }

        case ScriptSetJumpTrick:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            mpJumpTrick = TRICK_AT_BYTE_OFFSET(Offset);





            break;
        }

        case ScriptWaitForRailExit:
            if (mOnRail == 0)
            {
                mpTrick++;
                break;
            }
            Done = 1;










            break;


        case ScriptSetRailFlip:
            mpTrick++;
            mRailFlip = *mpTrick++;






            break;

        case ScriptBounceAnim:
            mpTrick++;
            mAnimMode = AnimBounce;




            break;

        case ScriptSetFrameRate:
        {
            mpTrick++;
            Sint32 fps = *mpTrick++;
            SetAnimSpeed((fps * (2 * AnimationFrameUnit)) / 60);





            break;
        }

        case ScriptBail:
            mpTrick++;




            Bail(DefaultBailScript, DO_LIMIT);
            break;

        case ScriptSetDebug:
            mpTrick++;
            mDebugScript = *mpTrick++;



            break;

        case ScriptClearTrick:
            mpTrick++;
            mDoingATrick = 0;




            break;

        case ScriptRotateY:
        {
            SVECTOR RotAngle;
            MATRIX RotMatrix;
            mpTrick++;
            Sint16 rotationY = *mpTrick++;
            RotAngle.vx = RotAngle.vz = 0;
            RotAngle.vy = rotationY & PhysicsAngleMask;
            RotMatrixYXZ(&RotAngle, &RotMatrix);
            MulMatrix(&mRotationMatrix, &RotMatrix);
            FRUVectorsFromRotMatrix();





            break;
        }


        case ScriptFlipSkater:
            mpTrick++;
            mExtraFlags ^= CSuper::Mirrored;




            break;




        case ScriptBoardOn:
            mpTrick++;
            BoardOn();




            break;



        case ScriptBoardOff:
            mpTrick++;
            BoardOff();




            break;






        case ScriptSetGrindTweak:
            mpTrick++;
            mGrindTweak = *mpTrick++;





            break;



        case ScriptSetRailSlack:
            mpTrick++;
            mRailSlack = PhysicsAbsolute(*mpTrick++);





            break;



        case ScriptBranchIfParallel:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_Parallel != 0)
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);





            break;
        }

        case ScriptBranchIfBackwards:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_Backwards != 0)
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);




            break;
        }

        case ScriptBranchIfRightOfRail:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_RightOfRail != 0)
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);




            break;
        }

        case ScriptBranchIfFrontSide:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_FrontSide != 0)
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);




            break;
        }

        case ScriptBranchIfRailFlipped:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_SkaterFlipped != 0)
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);




            break;
        }

        case ScriptBranchIfSwitch:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            Sint32 Flipped = (mExtraFlags & CSuper::Mirrored) != 0;
            if (Flipped != (Stats[mSkaterType].Ability[SkaterStanceSlot] == 0))

                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);





            break;
        }


        case ScriptSetRailSparks:
            mpTrick++;
            mRailSparks = *mpTrick++;





            break;

        case ScriptStartRotation:
        {
            mpTrick++;
            Sint16 slot = *mpTrick++;
            mRotateCount[slot] = *mpTrick++;
            mRotateSpeed[slot] = *mpTrick++;
            mRotateTotal[slot] = 0;





            break;
        }

        case ScriptWaitForRotation:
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

        case ScriptNoOp:
            mpTrick++;
            break;




        case ScriptSetHeavyFriction:
            mpTrick++;
            mHeavyFriction = *mpTrick++;





            break;

        case ScriptBranchIfAirborne:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mPhysicsState == PHYSICS_IN_AIR
                || mPhysicsState == PHYSICS_ON_INVISIBLE)
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);




            break;
        }

        case ScriptBloodSplat:
            mpTrick++;
            BloodSplat(SkaterHeadHook, DefaultBloodSplatLimit);






            break;



        case ScriptResetDust:
            mpTrick++;

            mDust.Reset(mTerrain, 1);





            break;

        case ScriptVibrate:
        {
            mpTrick++;
            Uint16 time = *mpTrick++;
            Sint32 motor = *mpTrick++;
            Sint32 value = *mpTrick++;


            Vibrate(PhysicsShortAbsolute(time), motor, value);




            break;
        }

        case ScriptRecoverFromBail:
            mpTrick++;
            mInBail = 0;
            mHeavyFriction = 0;
            mKickLockout = 4;
            if (mManIsCrouched != 0
                && mPad->Square.Pressed != 0)
            {
                Debug_RunAnim3(CrouchAnim, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
            {
                mManIsCrouched = 0;
                Debug_RunAnim(RollAnim, __LINE__);
            }
            mInBail = 0;
            mVel.vx = mVel.vy = mVel.vz = 0;
            BoardOn();







            break;


        case ScriptBranchIfBadLedge:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_BadLedge != 0)
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);
            mRail_BadLedge = 0;





            break;
        }


        case ScriptFlipAfter:
            mpTrick++;
            mFlipAfter = 1;




            break;


        case ScriptPlaySound:
        {
            mpTrick++;
            Sint32 sfx = *mpTrick++;
            SFX_PlayX(sfx, SkaterSoundVolume, 0);





            break;
        }

        case ScriptPlaySoundAtVolume:
        {
            mpTrick++;
            Sint32 sfx = *mpTrick++;
            Sint32 vol = *mpTrick++;
            SFX_PlayX(sfx, vol, 0);





            break;
        }

        case ScriptPlaySoundAtPitch:
        {
            mpTrick++;
            Sint32 sfx = *mpTrick++;
            Sint32 vol = *mpTrick++;
            Sint32 pitch = *mpTrick++;
            SFX_PlayX(sfx, vol, pitch);





            break;
        }

        case ScriptRandomBranch:
        {
            mpTrick++;
            Sint32 narg = *mpTrick++;
            // This command consumes two random draws and uses the second.
            Rnd(narg);
            Sint32 Offset = mpTrick[Rnd(narg)];
            mpTrick = TRICK_AT_BYTE_OFFSET(Offset);



            break;
        }


        case ScriptDisableSpin:
            mpTrick++;
            mNoSpin = 1;




            break;



        case ScriptEnableSpin:
            mpTrick++;
            mNoSpin = 0;




            break;


        case ScriptCall:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;

            mpReturn = mpTrick;
            mpTrick = TRICK_AT_BYTE_OFFSET(Offset);





            break;
        }

        case ScriptReturn:
        {
            mpTrick = mpReturn;
            mpReturn = 0;





            break;
        }

        case ScriptBranchIfLedge:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if (mRail_LedgeType != 0)
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);




            break;
        }

        case ScriptSetRailBailNumber:
            mpTrick++;
            mRailBailNumber = *mpTrick++;





            break;


        case ScriptSetBailNumber:
            mpTrick++;
            mBailNumber = *mpTrick++;





            break;

        case ScriptMoveSideways:
        {
            mpTrick++;
            Sint32 side = *mpTrick++;
            CVector sidevec = mRight;
            sidevec.vy = 0;
            M3dUtils_NormaliseVector(&sidevec);
            mPos = mPos + sidevec * side;





            break;
        }

        case ScriptBranchIfFlipped:
        {
            mpTrick++;
            Sint32 Offset = *mpTrick++;
            if ((mExtraFlags & CSuper::Mirrored) != 0)
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);




            break;
        }

        case ScriptSetGravity:
            mpTrick++;
            mTrickGravity = *mpTrick++;
            break;

        case ScriptBranchIfFaster:
        {
            mpTrick++;
            Sint32 Value = *mpTrick++;
            Sint32 Offset = *mpTrick++;
            Sint32 Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
            if (Value < (Spd >> 12))
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);
            break;
        }

        case ScriptBranchIfFrameReached:
        {
            Sint32 targetFrame = GetScriptFrame(mpTrick[1]);
            mpTrick += 2;
            Sint32 Offset = *mpTrick++;
            if (mFrame * mAnimDir >= targetFrame * mAnimDir
                || mAnimFinished != 0)
            {
                mpTrick = TRICK_AT_BYTE_OFFSET(Offset);
            }
            break;
        }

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
    case ScriptSetAnim:
    case ScriptAdvanceFrames:
    case ScriptSetPoints:
    case ScriptWaitForFrame:
    case ScriptSetFrozen:
    case ScriptWaitWhileHeld:
    case ScriptHoldWhilePressed:
    case ScriptBranchIfHeld:
    case ScriptBranch:
    case ScriptHoldTrick:
    case ScriptPingPong:
    case ScriptSetOffTrick:
    case ScriptSetRailFlip:
    case ScriptSetFrameRate:
    case ScriptSetDebug:
    case ScriptRotateY:
    case ScriptSetGrindTweak:
    case ScriptBranchIfParallel:
    case ScriptBranchIfBackwards:
    case ScriptBranchIfRightOfRail:
    case ScriptBranchIfFrontSide:
    case ScriptBranchIfRailFlipped:
    case ScriptSetRailSparks:
    case ScriptSetJumpTrick:
    case ScriptSetRailSlack:
    case ScriptSetHeavyFriction:
    case ScriptBranchIfAirborne:
    case ScriptBranchIfBadLedge:
    case ScriptPlaySound:
    case ScriptBranchIfSwitch:
    case ScriptCall:
    case ScriptSetRailBailNumber:
    case ScriptSetBailNumber:
    case ScriptBranchIfLedge:
    case ScriptMoveSideways:
    case ScriptBranchIfFlipped:
    case ScriptSetGravity:
        pTrick += 2;
        break;
    case ScriptPlaySoundAtVolume:
    case ScriptBranchIfFaster:
    case ScriptBranchIfFrameReached:
        pTrick += 3;
        break;
    case ScriptSetVelocity:
    case ScriptStartRotation:
    case ScriptPlaySoundAtPitch:
    case ScriptVibrate:
        pTrick += 4;
        break;
    case ScriptSetName:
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
    case ScriptRandomBranch:
    {
        pTrick++;
        Sint32 narg = *pTrick++;
        pTrick += narg;
        break;
    }
    case ScriptNoOp:
    case ScriptRunAnim:
    case ScriptReverseAnim:
    case ScriptEnd:
    case ScriptAwardTrick:
    case ScriptPauseAnim:
    case ScriptClampAnim:
    case ScriptWaitOneFrame:
    case ScriptWaitForRailExit:
    case ScriptBounceAnim:
    case ScriptBail:
    case ScriptClearTrick:
    case ScriptFlipSkater:
    case ScriptWaitForRotation:
    case ScriptBloodSplat:
    case ScriptRecoverFromBail:
    case ScriptBoardOn:
    case ScriptBoardOff:
    case ScriptFlipAfter:
    case ScriptDisableSpin:
    case ScriptEnableSpin:
    case ScriptReturn:
    case ScriptResetDust:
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
        GTricksKeys = TRICK_AT_BYTE_OFFSET(GTricks[0]);
        GGrindTricksList = TRICK_AT_BYTE_OFFSET(GTricks[1]);
        GBailsList = TRICK_AT_BYTE_OFFSET(GTricks[2]);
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
    while (*pExtraAnim != -1)
    {
        pExtraAnim++;
    }
    pExtraAnim++;
    *pExtraAnim = -1;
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
    *pExtraAnim = -1;
}

/**
 * Adds every animation a trick script plays to the extra-animation list.
 *
 * @param pTrick  Trick script to scan up to its end command (7); each
 *                animation command (1) adds its animation.
 */
void ExtraAnims_AddTrick(Sint16 *pTrick)
{
    while (*pTrick != ScriptEnd)
    {
        if (*pTrick == ScriptSetAnim)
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
        const Sint32 NumButtons = *pKeys++;
        pKeys += NumButtons;
        ExtraAnims_AddTrick(TRICK_AT_BYTE_OFFSET(*pKeys++));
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

    ExtraAnims_AddTrickTable(TRICK_AT_BYTE_OFFSET(GTricksKeys[SelectedSkater]));

    if (GNumberOfPlayers == 2)
    {
        ExtraAnims_AddTrickTable(TRICK_AT_BYTE_OFFSET(GTricksKeys[SelectedSkater2]));
    }

    if (Loaded != 0)
    {
        UnloadGTricks();
    }
}

#undef TRICK_AT_BYTE_OFFSET

/**
 * Runs one frame of trick input: records the buttons, matches trick sequences,
 * starts a queued trick and advances any running trick script.
 */
void CBruce::HandleTricksNew()
{
    UpdateButtons();
    MaybeTriggerTrick();
    UpdateQueue();
    Sint32 scriptState = mDoingAScript;
    if (scriptState)
    {
        UpdateScript();
    }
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

    Diff = PhysicsAbsolute(Diff);

    if (Diff >= 13)
    {
        return Current + Sign * 5;
    }

    Sint32 small = (Diff < 4);

    if (small == 0)
    {
        Sint32 step2 = Sign * 2;
        step2 = step2 + Sign;
        return Current + step2;
    }

    return Current + Sign;
}

/**
 * Selects and interpolates the regular and crouched lean animation frames,
 * including truck-squeak triggers at the animation limits.  With no lean, a
 * lean animation returns to animation 0 (upright) or 8 (crouched).
 */
void CBruce::CalcAnimLeanFrame()
{
    Sint32 MaxLeanAngle;
    Sint32 mode;

    MaxLeanAngle = GroundLeanLimit;
    if (!(mAY < 31 && mPad->Down.Pressed == 0))
        MaxLeanAngle = 2 * GroundLeanLimit;

    // Standing: lean into the turn.
    if (mAnimLeanAngle != 0 && mManIsCrouched == 0)
    {
        mode = mAnim;
        switch (mode)
        {
        case 0:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        {
            Sint32 Frame;

            if (mExtraFlags & CSuper::Mirrored)
            {
                if (mAnimLeanAngle < 0)
                {
                    Frame = -22 * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame >= 23)
                        Frame = 22;
                    if (mode != StandingPositiveLeanAnim)
                        mFrame = 0;
                    mFrame =
                        InterpolateFrame(mFrame, Frame);
                    this->Debug_RunAnim2(StandingPositiveLeanAnim, mFrame, mFrame, __LINE__);
                }
                else
                {
                    Frame = 22 * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame >= 23) Frame = 22;
                    if (mode != StandingNegativeLeanAnim)
                        mFrame = 0;
                    if (mFrame < Frame) mFrame = mFrame + 1;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    this->Debug_RunAnim2(StandingNegativeLeanAnim, mFrame, mFrame, __LINE__);
                }
            }
            else
            {
                if (mAnimLeanAngle < 0)
                {
                    Frame = -22 * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame >= 23) Frame = 22;
                    if (mode != StandingNegativeLeanAnim)
                        mFrame = 0;
                    mFrame =
                        InterpolateFrame(mFrame, Frame);
                    this->Debug_RunAnim2(StandingNegativeLeanAnim, mFrame, mFrame, __LINE__);
                }
                else
                {
                    Frame = 22 * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame >= 23) Frame = 22;
                    if (mode != StandingPositiveLeanAnim)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    this->Debug_RunAnim2(StandingPositiveLeanAnim, mFrame, mFrame, __LINE__);
                }
            }
        }
        }
    }

    // Crouched: lean into the turn.
    if (mAnimLeanAngle != 0 && mManIsCrouched != 0)
    {
        mode = mAnim;
        switch (mode)
        {
        case 0:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        {
            Sint32 Frame;

            if (mExtraFlags & CSuper::Mirrored)
            {
                if (mAnimLeanAngle < 0)
                {
                    Frame = -12 * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame >= 13) Frame = 12;
                    if (mode == 7)
                    {
                        mAnim = CrouchedPositiveLeanAnim;
                        mFrame = Frame;
                    }
                    if (mAnim != CrouchedPositiveLeanAnim)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    this->Debug_RunAnim2(CrouchedPositiveLeanAnim, mFrame, mFrame, __LINE__);
                    if (mFrame == 12)
                        this->HandleTruckSqueakSound();
                }
                else
                {
                    Frame = 15 * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame >= 16) Frame = 15;
                    if (mode == 6)
                    {
                        mAnim = CrouchedNegativeLeanAnim;
                        mFrame = Frame;
                    }
                    if (mAnim != CrouchedNegativeLeanAnim)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    this->Debug_RunAnim2(CrouchedNegativeLeanAnim, mFrame, mFrame, __LINE__);
                    if (mFrame == 15)
                        this->HandleTruckSqueakSound();
                }
            }
            else
            {
                if (mAnimLeanAngle < 0)
                {
                    Frame = -15 * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame >= 16)
                        Frame = 15;
                    if (mode == 6)
                    {
                        mAnim = CrouchedNegativeLeanAnim;
                        mFrame = Frame;
                    }
                    if (mAnim != CrouchedNegativeLeanAnim)
                        mFrame = 0;
                    mFrame =
                        InterpolateFrame(mFrame, Frame);
                    this->Debug_RunAnim2(CrouchedNegativeLeanAnim, mFrame, mFrame, __LINE__);
                    if (mFrame == 15)
                        this->HandleTruckSqueakSound();
                }
                else
                {
                    Frame = 12 * mAnimLeanAngle / MaxLeanAngle;
                    if (Frame >= 13) Frame = 12;
                    if (mode == 7)
                    {
                        mAnim = CrouchedPositiveLeanAnim;
                        mFrame = Frame;
                    }
                    if (mAnim != CrouchedPositiveLeanAnim)
                        mFrame = 0;
                    mFrame = InterpolateFrame(mFrame, Frame);
                    this->Debug_RunAnim2(CrouchedPositiveLeanAnim, mFrame, mFrame, __LINE__);
                    if (mFrame == 12)
                        this->HandleTruckSqueakSound();
                }
            }
        }
        }
    }
    // Upright again: back to rolling or to the crouch.
    if (mAnimLeanAngle == 0)
    {
        switch (mAnim)
        {
        case 6:
        case 7:
            this->Debug_RunAnim(RollAnim, __LINE__);
            break;
        case 9:
        case 10:


            Debug_RunAnim3(CrouchAnim, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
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
    enum { TapTurnRate = 150, AirPitchRate = 20 };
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
                Sint32 Speed =
                    (PhysicsAbsolute(mRotateSpeed[i]) * TimeScale)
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

        zero.vz = 0;
        zero.vy = 0;
        zero.vx = 0;
        TransMatrix(&mRotationMatrix, &zero);
        TransMatrix(&SurfaceRotMatrix, &zero);

        v.vx = 0;
        v.vy = SpinPivotHeight;
        v.vz = 0;
        ApplyMatrixLV(&mRotationMatrix, &v, &v2);

        RotAngle.vx = 0;
        RotAngle.vz = 0;
        RotAngle.vy = ActualRot[1] & PhysicsAngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        ApplyMatrixLV(&mRotationMatrix, &v, &v3);

        PhysicsKeepPivot(this, v2, v3);
    }

    /* Queued 180-degree tap turns while airborne or on an invisible face. */
    if (mPhysicsState == PHYSICS_IN_AIR || mPhysicsState == PHYSICS_ON_INVISIBLE)
    {








        if (mTapTurn > 0)
        {
            this->RotateHeadingAndVelocity(
                (TimeScale * TapTurnRate) >> TimeScaleShift, 0, 0);

            mTallyAngles += (TimeScale * TapTurnRate) >> TimeScaleShift;
            if (mTallyAngles >= PhysicsHalfTurn)
            {
                mTallyAngles -= PhysicsHalfTurn;
                mTapTurn--;
                if (mNoSpinScore == 0)
                    mNum180Spins++;
            }
        }

        if (mTapTurn < 0)
        {
            this->RotateHeadingAndVelocity(
                -((TimeScale * TapTurnRate) >> TimeScaleShift), 0, 0);
            mTallyAngles -= (TimeScale * TapTurnRate) >> TimeScaleShift;
            if (mTallyAngles <= -PhysicsHalfTurn)
            {
                mTallyAngles += PhysicsHalfTurn;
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
        Sint32 RawDelta;
        if (mpBoardStats->turning != 1)
        {
            if (mpBoardStats->turning == 3)
                RawDelta = TimeScale * (31 * ONE / 8);
            else
                RawDelta = TimeScale * (15 * ONE / 2);
        }
        else
        {
            RawDelta = TimeScale * (5 * ONE / 2);
        }
        DeltaAngle = RawDelta >> TimeScaleShift;

        MaxLeanAngle = GroundLeanLimit;
        LeftPressed =
            mPad->Left.Pressed;
        RightPressed =
            mPad->Right.Pressed;
        mFirstLeftRightPressed = 0;
        if (LeftPressed == 0 && RightPressed == 0)
            mTruckSqueak = 0;

        if (mAY >= 31 ||
            mPad->Down.Pressed != 0)
        {
            mDoingSharpTurn = 1;
            Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel)) >> 12;
            DeltaAngle *= 2;
            MaxLeanAngle *= 2;
            mAcc.vx -= mVel.vx / Speed;
            mAcc.vy -= mVel.vy / Speed;
            mAcc.vz -= mVel.vz / Speed;
        }
    }
    else
    {
        Sint32 RawDelta;
        if (Pad[0].LeftOne.Pressed != 0 || Pad[0].RightOne.Pressed != 0)
            RawDelta = TimeScale * FastAirLeanRate;
        else
            RawDelta = TimeScale * AirLeanRate;
        DeltaAngle = RawDelta >> TimeScaleShift;
        MaxLeanAngle = AirLeanLimit;

        LeftPressed = 0;
        if (mPad->Left.Pressed != 0 ||
            mPad->LeftOne.Pressed != 0)
            LeftPressed = 1;
        RightPressed = 0;
        if (mPad->Right.Pressed != 0 ||
            mPad->RightOne.Pressed != 0)
            RightPressed = 1;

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
            Sint32 Diff =
                DeltaAngle
                + (DeltaAngle * ((TargetAngle - mLeanAngle) >> 12))
                      / ((MaxLeanAngle >> 12) / 2);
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
            Sint32 Diff =
                DeltaAngle
                + (DeltaAngle * ((mLeanAngle - TargetAngle) >> 12))
                      / ((MaxLeanAngle >> 12) / 2);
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
        Sint32 LeanBack;
        if (mDoingSharpTurn != 0)
            mLeanAngle -= mLeanAngle >> 1;
        else
            mLeanAngle -= mLeanAngle >> 2;
        if ((mLeanAngle + ONE / 2) >> 12 == 0)
            mLeanAngle = 0;

        LeanBack = mAnimLeanAngle >> 4;
        if (LeanBack < 0)
        {
            if (LeanBack >= -0x3FF)
                LeanBack = -1024;
        }
        if (LeanBack > 0 && LeanBack < 1024)
            LeanBack = 1024;
        mAnimLeanAngle -= LeanBack;
        if ((mAnimLeanAngle + ONE / 2) >> 12 == 0)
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
                mAY < -StickDeadZone)
                mPitchAngle = -((TimeScale * AirPitchRate) >> TimeScaleShift);
            if (mPad->Down.Pressed != 0 ||
                mAY > StickDeadZone)
                mPitchAngle = (TimeScale * AirPitchRate) >> TimeScaleShift;
        }
    }
}

/**
 * Stands the skater upright along his heading on a rail: with world up as the
 * reference, rebuilds the right axis as the normalised cross product of front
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

    this->RotMatrixFromFRUVectors();
}

/**
 * Throw a burst of nine grind sparks off the skater while he grinds a sparking
 * rail.  The spark trajectory is aimed along his heading; nothing is spawned
 * once 200 or more bits are active.
 */
void CBruce::CreateRailSparks()
{

    if (BitCount < 200)
    {
        SetAnglesFromHeading();
        Bit_SetSparkTrajectory(mAngles);
        CSVector cone(450, 900, 0);
        Bit_SetSparkTrajectoryCone(cone);
        UseCacheForBits = 0;
        CVector SparkPos;
        SparkPos.vx = SparkPos.vz = 0;
        SparkPos.vy = RailHeightOffset;
        for (Sint32 i = 0; i < 9; ++i)
        {

            new CGrindSpark(this, SparkPos, -40, ONE, 5);
        }
        UseCacheForBits = 1;
    }
}

/**
 * Award grind points as the skater travels along a rail.  Each time he has
 * moved at least 31 units since the last award, the script-set grind tweak
 * value is added to the held trick and the award position is reset.
 */
void CBruce::TweakRailScore()
{
    CVector RailMove =
        mPos -
        mGrindPos;
    Sint32 len = RailMove.Length();
    if (len >= 31)
    {
        this->Trick_HoldTrick(
            mGrindTweak);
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
        PlayGrindTransitionSound(mRailSparks != 0, 6, 6);
        break;
    case 1:
        PlayGrindTransitionSound(mRailSparks != 0, 16, -1);
        break;
    case 2:
        PlayGrindTransitionSound(mRailSparks != 0, 198, 198);
        break;
    case 3:



        SFX_PlayX(16, SkaterSoundVolume, 0);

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
    StateTransition(PHYSICS_IN_AIR, 4434);
    mDontStickTimer = 5;
    mSameRailTimer = 15;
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
        Debug_RunAnim(JumpAirAnim, __LINE__);
        mDoingAScript = 0;
    }
}

/** Start a collision probe along the skater's movement this frame. */
static inline void PhysicsSetMovementLine(const CBruce *bruce, SLineInfo &line)
{
    line.StartCoords.Set(bruce->mOldPos.vx, bruce->mOldPos.vy, bruce->mOldPos.vz);
    line.EndCoords.Set(bruce->mPos.vx, bruce->mPos.vy, bruce->mPos.vz);
}

/**
 * Short movements still sweep 30 units, or 100 during a bail. Speed is
 * in 20.12 units. Use at least half a unit when dividing by it.
 */
static const Uint32 ProbeReach = 30;
static const Uint32 BailProbeReach = 100;
static const Sint32 ProbeDistance = ProbeReach * MovementUnit;
static const Sint32 BailProbeDistance = BailProbeReach * MovementUnit;
static const Sint32 MinProbeSpeed = ONE / 2;

/**
 * Multiply by the unsigned reach so the product wraps. Divide the signed
 * low word by speed, then convert back to a wrapping 20.12 coordinate.
 */
#define PHYSICS_PROBE_END(origin, delta, speed, inBail)                      \
    ((origin) + (Sint32((delta) * ((inBail) ? BailProbeReach : ProbeReach)) \
                 / (speed)) * MovementUnit)

/**
 * Advance the skater along the rail he is grinding.  Each pass round the loop
 * rebuilds the current segment's unit direction, re-projects velocity and
 * acceleration onto it and works out where along the segment the requested
 * movement lands.  Running off either end walks to the neighbouring node when
 * the joint is close enough to parallel.  A sharper bend ends the grind.
 * A nonzero remainder starts another pass, which projects the velocity
 * onto the new segment to determine the next speed.  Once the
 * position has settled the grind direction, the balance meter and the
 * rail-lean rotation are updated, and the segment just travelled is probed for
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
    Sint32 FirstTimeThroughLoop;
    CVector Gravity;

    mManualLean = 0;
    this->Vibrate(2, 0, 1);
    FirstTimeThroughLoop = 1;
    if (mRailSparks != 0)
        this->CreateRailSparks();

    mAcc.Set(0, 0, 0);

    Gravity.vx = 0;
    Gravity.vy = RailGravity;
    Gravity.vz = 0;

    this->TweakRailScore();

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
                Speed = 1000;

            /* Below 60000, push the grind along: a sloped segment gains 2000
               towards its lower end, a level one a quarter more speed. */
            if (PhysicsAbsolute(Speed) < 60000)
            {
                if (SegDir.vy != 0)
                {
                    if (SegDir.vy < 0)
                        Speed -= 2000;
                    else
                        Speed += 2000;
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
        if (PhysicsAbsolute(SegDir.vy) > PhysicsAbsolute(SegDir.vx))
        {
            MajorAxis = 1;
            if (PhysicsAbsolute(SegDir.vy) < PhysicsAbsolute(SegDir.vz))
            {
                MajorAxis = 2;
            }
        }
        else if (PhysicsAbsolute(SegDir.vx) < PhysicsAbsolute(SegDir.vz))
        {
            MajorAxis = 2;
        }

        switch (MajorAxis)
        {
        case 0:
            Length = ((SegEnd.vx - SegStart.vx) / SegDir.vx) * MovementUnit;
            t = ((mPos.vx - SegStart.vx) / SegDir.vx) * MovementUnit;
            break;
        case 1:
            Length = ((SegEnd.vy - SegStart.vy) / SegDir.vy) * MovementUnit;
            t = ((mPos.vy - SegStart.vy) / SegDir.vy) * MovementUnit;
            break;
        case 2:
        default:
            Length = ((SegEnd.vz - SegStart.vz) / SegDir.vz) * MovementUnit;
            t = ((mPos.vz - SegStart.vz) / SegDir.vz) * MovementUnit;
            break;
        }

        LastSpeed = Speed;
        t += Speed;

        if (t >= 0 && t <= Length)
        {
            CVector Old = mPos;
            mPos +=
                ((mVel * TimeScale) >> TimeScaleShift)
                + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);
            RemainingSpeed = 0;
        }
        else if (t < 0)
        {
            /* Off the near end: step back a node if the joint is shallow. */
            Sint32 PreviousSegment = Rail_PrevNode(mCurrentRailSegment);
            if (PreviousSegment != 0)
            {
                CVector SegStart2;
                CVector SegEnd2;
                CVector SegDir2;

                Trig_GetPosition(SegStart2, PreviousSegment);
                Trig_GetPosition(
                    SegEnd2, mCurrentRailSegment);
                SegDir2 = SegEnd2 - SegStart2;
                M3dUtils_NormaliseVector(&SegDir2);
                if (Mips_CVecDotProd(&SegDir, &SegDir2) >= RailJointMinDot)
                {
                    RemainingSpeed = t;
                    mCurrentRailSegment = PreviousSegment;
                    mPos = SegStart;
                    mPos.vy -= RailHeightOffset;
                    continue;
                }
            }
            this->LeaveRail();
            RemainingSpeed = 0;
        }
        else
        {
            /* Off the far end: step forward a node if the joint is shallow. */
            Sint32 NextSegment2 = Rail_NextNode(NextSegment);
            if (NextSegment2 == 0)
            {
                this->LeaveRail();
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
                if (Mips_CVecDotProd(&SegDir, &SegDir2) < RailJointMinDot)
                {
                    this->LeaveRail();
                    RemainingSpeed = 0;
                }
                else
                {
                    RemainingSpeed = t - Length;
                    mCurrentRailSegment = NextSegment;
                    mPos = SegEnd;
                    mPos.vy -= RailHeightOffset;
                }
            }
        }
    } while ((Speed = RemainingSpeed) != 0);

    /* The grind direction always opposes the signed travel along the rail. */
    if (LastSpeed >= 0)
    {
        mRailDir = -SegDir;
    }
    else
    {
        mRailDir = SegDir;
    }

    mFront =
        mRailDir * mRailFlip;
















    this->AlignHeadingOnRail();





    /* Apply the drift from the current lean, then the change in direction.
       Both contributions grow with time on the rail. */
    mGrindLean += PHYSICS_TIMED_LEAN(
        mGrindLean / PHYSICS_BALANCE_RESISTANCE(this), mGrindTime + 60);
    mGrindLean += PHYSICS_TIMED_LEAN(
        mGrindLeanDir, mGrindTime + 60);

    mGrindLeanDir +=
        (Rnd(PhysicsAbsolute(mGrindLeanDir))
         - PhysicsAbsolute(mGrindLeanDir) / 2) / 10;

    if (Cheat_L2KillsBaddies != 0)
    {
        mGrindLean = 0;
    }

    if (mPad->Left.Pressed == 0
        && mAX >= -StickDeadZone
        && mPad->Right.Pressed == 0
        && mAX <= StickDeadZone)
    {
        mGrindReleasedLR = 1;
    }
    if ((mPad->Left.Pressed != 0
         || mAX < -StickDeadZone)
        && mGrindReleasedLR != 0)
    {
        mGrindLeanDir -= BalanceStep;
    }
    else if ((mPad->Right.Pressed != 0
              || mAX > StickDeadZone)
             && mGrindReleasedLR != 0)
    {
        mGrindLeanDir += BalanceStep;
    }
    else if (PhysicsAbsolute(mGrindLeanDir)
             < 20 - PHYSICS_BALANCE_STAT(this))
    {
        /*
         * Pick a random lean direction centred on zero; its range narrows as
         * the effective balance increases.
         */
        mGrindLeanDir =
            Rnd(80 - PHYSICS_BALANCE_STAT(this) * 3)
            - (80 - PHYSICS_BALANCE_STAT(this) * 3) / 2;
    }

    if (PhysicsAbsolute(mGrindLean) > BalanceLimit)
    {
        Bail(mRailBailNumber, DO_LIMIT);
        mRailBailNumber = DefaultBailScript;
        mRailBails = mRailBails + 1;
    }

    if (mInBail == 0 && PhysicsAbsolute(LastSpeed) < 7000)
    {
        Bail(mRailBailNumber, DO_LIMIT);
        mRailBailNumber = DefaultBailScript;
    }

    {
        MATRIX Rail_RotMatrix;
        SVECTOR RotAngle;

        RotAngle.vy = 0;
        RotAngle.vx = 0;
        RotAngle.vz = (mGrindLean / 10) & PhysicsAngleMask;
        RotMatrixYXZ(&RotAngle, &Rail_RotMatrix);
        MulMatrix(&mRotationMatrix, &Rail_RotMatrix);
        this->FRUVectorsFromRotMatrix();

        /* Probe the segment just travelled for geometry that blocks the grind. */
        if (mOnRail != 0 && mGrindTime >= 3)
        {
            SLineInfo line_info;

            PhysicsSetMovementLine(this, line_info);
            line_info.StartCoords.vy -= RailHeightOffset;
            line_info.EndCoords.vy -= RailHeightOffset;

            CVector vMovement =
                mPos - mOldPos;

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
                    this->LeaveRail();
                }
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
        StateTransition(PHYSICS_IN_AIR, 4832);
        return;
    }
    StateTransition(PHYSICS_IN_AIR, 4838);


    this->Trick_TakeOff();
    Sint32 bailOnLand = mInBail;
    mTallyAngles = 0;
    mNum180Spins = 0;
    mDoingATrick = 0;
    mManIsJumping = 1;
    mManual = 0;
    mCess = 0;

    if (bailOnLand != 0)
        return;
    if (mManIsCrouched != 0)
        this->Debug_RunAnim(CrouchedAirAnim, __LINE__);
    else
        this->Debug_RunAnim(StandingAirAnim, __LINE__);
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

    line_info.StartCoords.vx = mPos.vx + mUp.vx * 30;
    line_info.EndCoords.vx =
        line_info.StartCoords.vx + Side * mRight.vx * SideCol;
    line_info.StartCoords.vy = mPos.vy + mUp.vy * 30;
    line_info.EndCoords.vy =
        line_info.StartCoords.vy + Side * mRight.vy * SideCol;
    line_info.StartCoords.vz = mPos.vz + mUp.vz * 30;
    line_info.EndCoords.vz =
        line_info.StartCoords.vz + Side * mRight.vz * SideCol;

    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);

    if (line_info.pItem != 0)
    {
        CVector WallFloorNormal;
        WallFloorNormal.vx = line_info.Normal.vx;
        WallFloorNormal.vy = line_info.Normal.vy;
        WallFloorNormal.vz = line_info.Normal.vz;
        Sint32 UpDot = Mips_CVecDotProd(&WallFloorNormal, &mUp);
        if (UpDot >= -0x3FF && UpDot <= 0x3FF)
        {
            Sint32 TurnAway = 0;
            mPos = mOldPos;

            CVector OldVel = mVel;

            if (BounceOff != 0)
            {
                if (mAnim != WallBounceAnim
                    && OldVel.Length() > 6
                    && mInBail == 0
                    && mDoingWhatTrick == 0)
                {
                    CVector WallFloorNormal;
                    WallFloorNormal.vx = line_info.Normal.vx;
                    WallFloorNormal.vy = line_info.Normal.vy;
                    WallFloorNormal.vz = line_info.Normal.vz;
                    if (Mips_CVecDotProd(&WallFloorNormal, &mFront) > 2896)
                    {
                        this->EndManual();
                        this->Debug_RunAnim(WallBounceAnim, __LINE__);
                        TurnAway = 200;
                        SFX_Grunt(this);
                    }
                }
                this->ReflectHeadingVelocityInPlane(
                    line_info.Normal, TurnAway);
            }


            line_info.StartCoords.vx = mPos.vx;
            line_info.StartCoords.vy = mPos.vy;
            line_info.StartCoords.vz = mPos.vz;
            line_info.EndCoords.vx =
                line_info.StartCoords.vx + line_info.Normal.vx * SideCol;
            line_info.EndCoords.vy =
                line_info.StartCoords.vy + line_info.Normal.vy * SideCol;
            line_info.EndCoords.vz =
                line_info.StartCoords.vz + line_info.Normal.vz * SideCol;
            M3dColij_InitLineInfo(&line_info);
            M3dZone_LineToItem(&line_info, 1);
            GetFaceFlags(&line_info);
            if (line_info.pItem != 0)
                return 0;
            mPos.vx = line_info.EndCoords.vx;
            mPos.vy = line_info.EndCoords.vy;
            mPos.vz = line_info.EndCoords.vz;
            return 1;
        }
    }
    return 0;
}

/**
 * Terrain feedback while skating.  On terrain types 3, 5 and 6, moving faster
 * than 16 units throws six terrain-coloured sparks off the skater (while fewer
 * than 200 bits are live and memory allows) and vibrates the pad with a
 * strength set by the terrain that falls as speed rises.
 */
void CBruce::DoTerrainEffects()
{
    enum { TerrainFeedbackSpeed = 16 * ONE };
    Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    if ((mTerrain == 5 || mTerrain == 6 || mTerrain == 3)
        && BitCount < 200)
    {


        SetAnglesFromHeading();
        Bit_SetSparkTrajectory(mAngles);
        CSVector cone;
        cone.Set(PhysicsFullTurn / 8, PhysicsFullTurn, 0);
        Bit_SetSparkTrajectoryCone(cone);
        Bit_SetSparkSize(1);
        if (Speed <= TerrainFeedbackSpeed)
            return;

        switch (mTerrain)
        {
        case 5:
            Bit_SetSparkRGB(2, 160, 32);
            break;
        case 6:
            Bit_SetSparkRGB(160, 160, 160);
            break;
        case 3:
            Bit_SetSparkRGB(128, 64, 32);
            break;
        }
        Bit_SetSparkFadeRGB(0, 0, 0);

        UseCacheForBits = 0;
        for (Sint32 i = 0; i < 6; i++)
        {

            if (Mem_GetFree(1) > 10000)
            {
                CSpark *pSpark = new CSpark(mPos, 20, Speed >> 16, 20);
                pSpark->mVel += mVel;
            }
        }
        UseCacheForBits = 1;
    }





    if (Speed > TerrainFeedbackSpeed)
    {
        Speed >>= 12;
        if (Speed > 64)
            Speed = 64;
        switch (mTerrain)
        {
        case 0:
        case 1:
        case 2:
        case 4:
            return;
        case 5:
            Vibrate(8, 1, 9600 / Speed);
            break;
        case 6:
            Vibrate(8, 1, 4480 / Speed);

            break;
        case 3:
            Vibrate(8, 1, 16320 / Speed);
            break;
        default:
            return;
        }
    }
}

/**
 * Run the balance meter while the skater holds a manual.  Each frame scores
 * the held trick and lets the lean drift further off centre, faster for low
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
        mManualCheese -= 200;
        if (mManualCheese < 0)
        {
            mManualCheese = 0;
        }
    }

    this->Trick_HoldTrick(1);

    mManualTime += 1;

    /* Both drift and steering use the updated timer plus 30 frames.
       The on-rail calculation uses the grind timer plus 60 frames. */
    mManualLean += PHYSICS_TIMED_LEAN(
        mManualLean / PHYSICS_BALANCE_RESISTANCE(this), mManualTime + 30);
    mManualLean += PHYSICS_TIMED_LEAN(
        mManualLeanDir, mManualTime + 30);
    if (Cheat_L2KillsBaddies != 0)
    {
        mManualLean = 0;
    }

    if (mPad->Up.Pressed == 0)
    {
        if (mAY >= -StickDeadZone &&
            mPad->Down.Pressed == 0 &&
            mAY <= StickDeadZone)
        {
            mManualReleasedLR = 1;
        }
    }

    if ((mPad->Up.Pressed != 0 ||
         mAY < -StickDeadZone) &&
        mManualReleasedLR != 0)
    {
        mManualLeanDir -= BalanceStep;
    }
    else if ((mPad->Down.Pressed != 0 ||
              mAY > StickDeadZone) &&
             mManualReleasedLR != 0)
    {
        mManualLeanDir += BalanceStep;
    }
    else if (PhysicsAbsolute(mManualLeanDir) <
             20 - PHYSICS_BALANCE_STAT(this))
    {
        mManualLeanDir =
            Rnd(80 - PHYSICS_BALANCE_STAT(this) * 3) -
            (80 - PHYSICS_BALANCE_STAT(this) * 3) / 2;
    }
    else
    {
        mManualLeanDir += Rnd(4) - 2;
    }

    if (PhysicsAbsolute(mManualLean) > BalanceLimit)
    {
        if (mManual == 1 && mManualLean > 0)
        {
            mManualLean = 0;
            Bail(ManualBailScript, DO_LIMIT);
        }
        else if (mManual == 2 && mManualLean < 0)
        {
            mManualLean = 0;
            Bail(DefaultBailScript, DO_LIMIT);
        }
        else
        {
            mManualLean = 0;
            this->EndManual();
            this->Debug_RunAnim(LandAnim, __LINE__);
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
    SLineInfo line_info;
    Sint32 OldBul = BulletCollisionCheck;
    BulletCollisionCheck = 1;

    // Iter 1: Full 3D move (XYZ)
    line_info.EndCoords.vx = x;
    line_info.EndCoords.vy = y;
    line_info.StartCoords.vx = mPos.vx;
    line_info.StartCoords.vy = mPos.vy;
    line_info.StartCoords.vz = mPos.vz;
    line_info.EndCoords.vz = z;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);


    if (line_info.pItem == 0) goto done;

    // Iter 2: YZ only (reset X to current)
    line_info.EndCoords.vx = mPos.vx;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    if (line_info.pItem == 0) goto done;

    // Iter 3: XY only (restore X, reset Z to current)
    line_info.EndCoords.vx = x;
    line_info.EndCoords.vz = mPos.vz;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    if (line_info.pItem == 0) goto done;

    // Iter 4: XZ (reset Y to current, restore Z to new)
    line_info.EndCoords.vz = z;
    line_info.EndCoords.vy = mPos.vy;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    if (line_info.pItem == 0) goto done;

    // Iter 5: X only (reset Y and Z to current)
    line_info.EndCoords.vx = x;
    line_info.EndCoords.vy = mPos.vy;
    line_info.EndCoords.vz = mPos.vz;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    if (line_info.pItem == 0) goto done;

    // Iter 6: Z only (reset X to current, keep Y current, restore Z to new)
    line_info.EndCoords.vx = mPos.vx;
    line_info.EndCoords.vy = mPos.vy;
    line_info.EndCoords.vz = z;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    if (line_info.pItem == 0) goto done;

    // Iter 7: Y only (keep X current, set Y to new, reset Z to current)
    line_info.EndCoords.vx = mPos.vx;
    line_info.EndCoords.vy = y;
    line_info.EndCoords.vz = mPos.vz;
    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    if (line_info.pItem == 0) goto done;

    // No movement possible — reset Y to current
    line_info.EndCoords.vy = mPos.vy;


done:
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
    Sint32 speedX = mVel.vx >> 12;
    if (speedX >= -1 && speedX <= 1)
    {
        Sint32 speedZ = mVel.vz >> 12;
        if (speedZ < 2)
        {
            Sint32 movingInNegativeZ = speedZ < -1;
            stopped = !movingInNegativeZ;
        }
    }
    if (mTruckSqueak || stopped)
        return;
    SFX_PlayX(232, SkaterSoundVolume, 0);
    mTruckSqueak = 1;
}

/**
 * Advance ground movement, resolve wall and floor collisions, and apply the
 * acceleration that keeps the skater aligned to the current riding surface.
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
    CVector Old;







    if (XFrames - mLandedTime > 20 && GState != 1)
        this->MaybeManual(15, 1);


    mLastGroundPos = mPos;


    if (GGame != GAME_HORSE)
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex];
    else
        AutoKickEnabled =
            GCareer.Options.AutoKickEnabled[mIndex ^ GHorsePlayer];

    Gravity.vx = 0;
    Gravity.vy = GroundGravity;
    Gravity.vz = 0;

    if (mPhysicsState == PHYSICS_ON_GROUND)
        mFlipAngle = 0;

    this->DoTerrainEffects();




    CVector &velocity = mVel;
    Old = mPos;

    mPos += ((velocity * TimeScale) >> TimeScaleShift)
        + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);

    Platform_HandleBounce(this);

    if (!OnInvisible
        && mInBail == 0
        && this->FlipToVelocity() != 0
        && mPhysicsState == PHYSICS_ON_GROUND
        && XFrames - mLandedTime > 5
        && mManual != 0)
    {




        this->EndManual();
        this->Debug_RunAnim(LandAnim, __LINE__);
    }









    if (mFlipNum != 0
        || mTapTurn != 0
        || mNoSpin != 0)
    {
        mAutoTurn = 0;
    }

    TurnAngle = mLeanAngle >> 12;
    mFallLineAdjustment = 0;
    if (mAutoTurn != 0)
    {
        if (TurnAngle == 0)
        {
            this->AlignToFallLine(40);
        }
        else
        {
            SControl *pad = mPad;
            if (pad->Square.Pressed != 0 || pad->Circle.Pressed != 0)
            {
                mAutoTurn--;
            }
            else
            {
                mAutoTurn -= 3;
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

    this->RotateHeadingAndVelocity(
        PhysicsScaledTurn(TurnAngle, TimeScale),
        OnInvisible ^ 1,
        0);

    if (mManual == 0)
        mTallyAngles +=
            PhysicsScaledTurn(TurnAngle, TimeScale);

    if (mTallyAngles >= PhysicsHalfTurn)
    {
        mTallyAngles -= PhysicsHalfTurn;
        if (mNoSpinScore == 0)
            mNum180Spins++;
    }
    if (mTallyAngles <= -PhysicsHalfTurn)
    {
        mTallyAngles += PhysicsHalfTurn;
        if (mNoSpinScore == 0)
            mNum180Spins++;
    }







    PhysicsSetMovementLine(this, line_info);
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

        if (line_info.pItem != 0
            && Face_Skateable == 0
            && Face_WallRide == 0
            && Face_Air == 0)
        {
                mPos =
                    mOldPos;

                Sint32 TurnAway = 0;
                if (mAnim != WallBounceAnim
                    && mInBail == 0
                    && mDoingWhatTrick == 0)
                {
                    CVector WallFloorNormal;
                    WallFloorNormal.vx = line_info.Normal.vx;
                    WallFloorNormal.vy = line_info.Normal.vy;
                    WallFloorNormal.vz = line_info.Normal.vz;
                    if (Mips_CVecDotProd(
                            &WallFloorNormal,
                            &mFront) > 2896)
                    {
                        this->EndManual();
                        this->Debug_RunAnim(WallBounceAnim, __LINE__);
                        TurnAway = 200;
                        SFX_Grunt(this);
                    }
                }
                this->ReflectHeadingVelocityInPlane(line_info.Normal, TurnAway);
        }
        else if (line_info.pItem != 0 && (Face_Air == 0 || Face_Visible != 0))
        {
                CVector WallFloorNormal;
                WallFloorNormal.vx = line_info.Normal.vx;
                WallFloorNormal.vy = line_info.Normal.vy;
                WallFloorNormal.vz = line_info.Normal.vz;
                Sint32 UpDot = Mips_CVecDotProd(&WallFloorNormal, &mUp);

                if (UpDot >= -0x7FF && UpDot <= 0x7FF)
                {
                    Sint32 normalY = -line_info.Normal.vy;
                    if (normalY > PhysicsAbsolute(line_info.Normal.vx)
                        && normalY > PhysicsAbsolute(line_info.Normal.vz))
                    {
                        PhysicsMoveToSurface(this, line_info);
                        Sint32 normalX = line_info.Normal.vx;
                        Sint32 normalY = line_info.Normal.vy;
                        Sint32 normalZ = line_info.Normal.vz;
                        mSameNormal = 0;
                        mNormal.vx = normalX;
                        mNormal.vy = normalY;
                        mNormal.vz = normalZ;
                        this->OrientToNormal();

                        if (mPhysicsState == PHYSICS_ON_INVISIBLE)
                        {
                            Sint32 normalX = line_info.Normal.vx;
                            Sint32 normalY = line_info.Normal.vy;
                            Sint32 normalZ = line_info.Normal.vz;
                            mSameNormal = 25;
                            mNormal.vx = normalX;
                            mNormal.vy = normalY;
                            mNormal.vz = normalZ;
                            mOldNormal.vx = normalX;
                            mOldNormal.vy = normalY;
                            mOldNormal.vz = normalZ;
                            ProjectCVectorToPlane(&mFront,
                                line_info.Normal);
                            M3dUtils_NormaliseVector(&mFront);
                            mUp.vx = line_info.Normal.vx;
                            mUp.vy = line_info.Normal.vy;
                            mUp.vz = line_info.Normal.vz;

                            CVector *front = &mFront;
                            gte_ldopv1(front);
                            gte_ldopv2(&mUp);
                            gte_op12();
                            gte_stlvnl(&mRight);
                            this->RotMatrixFromFRUVectors();
                        }
                        StateTransition(PHYSICS_ON_GROUND, 5494);
                    }
                    else
                    {
                        mPos = mOldPos;
                        CVector OldVel = mVel;
                        Sint32 TurnAway = 0;

                        if (mAnim != WallBounceAnim
                            && OldVel.Length() > 6 && mInBail == 0
                            && mDoingWhatTrick == 0)
                        {
                            CVector WallFloorNormal;
                            WallFloorNormal.vx = line_info.Normal.vx;
                            WallFloorNormal.vy = line_info.Normal.vy;
                            WallFloorNormal.vz = line_info.Normal.vz;
                            if (Mips_CVecDotProd(&WallFloorNormal,
                                    &mFront) > 2896)
                            {
                                this->EndManual();
                                this->Debug_RunAnim(WallBounceAnim, __LINE__);
                                SFX_Grunt(this);
                                TurnAway = 200;
                            }
                        }

                        this->ReflectHeadingVelocityInPlane(
                            line_info.Normal, TurnAway);
                    }
                }





                else if (line_info.Distance <= (Speed >> 12))





                {
                    PhysicsMoveToSurface(this, line_info);
                    PhysicsOrientToSurface(this, line_info);
                }
        }
    }


















    NewMag = FIXED_SQRT(Mips_CVecDotProd(&velocity, &velocity));
    if (PHYSICS_SPEED_LIMIT(this, BaseSpeedRating) < NewMag)

        mTooFast = 1;
    else

        mTooFast = 0;




    this->FRUVectorsFromRotMatrix();
    PhysicsSetSurfaceProbe(line_info, this, GroundProbeDepth);





























    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);

    if (line_info.pItem != 0)

        mTerrain = Face_Terrain;


    if (line_info.pItem != 0 && Face_Skateable == 0
        && Face_WallRide == 0
        && Face_Air == 0)
    {
        StateTransition(PHYSICS_IN_AIR, 5613);
    }

    else if (line_info.pItem != 0)
    {
        Sint32 d;
        Sint32 CheckDist;
        d = line_info.Distance;
        if (mPhysicsState == PHYSICS_ON_INVISIBLE)
        {
            mWasAir = 20;
            CheckDist = 160;
        }
        else
        {
            CheckDist = mWasAir + SurfaceContactDistance;
        }

        if (CheckDist < d)
        {
            SControl *pad = mPad;
            if (pad->Up.Pressed != 0)
            {
                CVector TmpCV;
                CVector LastNormal;
                TmpCV.vx = line_info.Normal.vx;
                TmpCV.vy = line_info.Normal.vy;
                TmpCV.vz = line_info.Normal.vz;
                LastNormal.vx = mNormal.vx;
                LastNormal.vy = mNormal.vy;
                LastNormal.vz = mNormal.vz;
                dot = Mips_CVecDotProd(
                    &LastNormal, &TmpCV);
                if (dot > 0 && dot < 3800)
                    CheckDist *= 2;
            }
        }

        if (CheckDist >= d)
        {
            mIsOnTaggedPoly = PhysicsFaceTag(line_info.pFace);


            CVector Orig =
                mPos;
            this->MoveOriginTo(
                line_info.Position.vx + mUp.vx * 30,
                line_info.Position.vy + mUp.vy * 30,

                line_info.Position.vz + mUp.vz * 30);



            CVector Move = Orig - mPos;
            if (Mips_CVecDotProd(
                    &Move, &Move) < ONE)
            {


                mPos = Orig;
            }


            if (Face_Air != 0)
            {
                if (mPhysicsState != PHYSICS_ON_INVISIBLE)
                {
                    if (mJustUp != 0
                        && XFrames - mJustUp >= 5
                        && Face_Visible == 0


                        && mInBail == 0)
                    {


                        SVECTOR Push = line_info.Normal;
                        mVel.vx -= Mips_FixMul(
                            Push.vx, NewMag / 4);
                        mVel.vz -= Mips_FixMul(
                            Push.vz, NewMag / 4);
                        mVel.vy /= 2;

                        if (mPhysicsState == PHYSICS_ON_GROUND)
                        {
                            mNum180Spins = 0;
                            mTallyAngles = 0;
                        }

                        StateTransition(PHYSICS_IN_AIR, 5702);
                        this->Trick_TakeOff();
                        mIsOnTaggedPoly = 0;
                        this->Debug_RunAnim(JumpAirAnim, __LINE__);
                        mManIsJumping = 1;
                    }
                    else
                    {
                        if (mManIsJumping == 0
                            && mInBail == 0)
                        {
                            this->Debug_RunAnim(JumpAirAnim, __LINE__);
                            mManIsJumping = 1;
                        }

                        this->Trick_TakeOff();
                        mTallyAngles = 0;
                        mNum180Spins = 0;
                        StateTransition(PHYSICS_ON_INVISIBLE, 5720);
                    }
                }
                else
                {
                    CVector NewNormal;


                    NewNormal.vx = line_info.Normal.vx;
                    NewNormal.vy = line_info.Normal.vy;
                    NewNormal.vz = line_info.Normal.vz;
                    CVector VelNormal = mVel;
                    M3dUtils_NormaliseVector(&VelNormal);

                    // Utils_ArcCos(0) stops one step short of a quarter turn.
                    // Sliding parallel to a face should add no air snap.
                    const Sint32 perpendicular = PhysicsQuarterTurn - 1;
                    Sint32 Angle = Utils_ArcCos(Mips_CVecDotProd(&VelNormal, &NewNormal))
                                - perpendicular;
                    Sint32 absAngle = PhysicsAbsolute(Angle);
                    if (absAngle >= 3 &&
                        (Angle < 0 ? -1 : 1) != (mTotalAirSnap < 0 ? -1 : 1))
                        mTotalAirSnap = Angle;
                    else
                        mTotalAirSnap += Angle;
                    if (mTotalAirSnap < -PhysicsQuarterTurn)
                    {
                        StateTransition(PHYSICS_IN_AIR, 5744);
                    }
                }
            }
            else if (Face_Skateable != 0)
            {


                if (mPhysicsState == PHYSICS_ON_GROUND)
                {
                    CVector NewNormal;
                    CVector LastNormal;



                    NewNormal.vx = line_info.Normal.vx;
                    NewNormal.vy = line_info.Normal.vy;
                    NewNormal.vz = line_info.Normal.vz;
                    LastNormal.vx = mNormal.vx;
                    LastNormal.vy = mNormal.vy;
                    LastNormal.vz = mNormal.vz;
                    Sint32 UpDot =
                        Mips_CVecDotProd(
                            &LastNormal, &NewNormal);
                    dot = Mips_CVecDotProd(
                        &mFront,
                        &NewNormal);
                    if (dot < 0
                        && mVel.vy <= 0
                        && UpDot > 0



                        && UpDot < 3000)
                    {
                        this->


                            SkateOffGround();
                    }
                }






                else if (mPhysicsState != PHYSICS_STOPPED)
                {
                    this->
                        HandleBailPerpendicular(line_info.Normal);
                    StateTransition(PHYSICS_ON_GROUND, 5797);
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



                this->SkateOffGround();
            }


            if (mPhysicsState != PHYSICS_IN_AIR)





            {






                PhysicsOrientToSurface(this, line_info);
            }
        }
        else






        {
            mIsOnTaggedPoly = PhysicsFaceTag(line_info.pFace);







            this->SkateOffGround();
        }
    }
    else
    {






        this->SkateOffGround();
    }








    if (mPhysicsState != PHYSICS_IN_AIR && line_info.pItem != 0)
    {



        if (mPhysicsState == PHYSICS_ON_INVISIBLE)
            InplaneGravity =
                mAirGravity;
        else
            InplaneGravity.Set(0, GroundGravity, 0);

        ProjectCVectorToPlane(&InplaneGravity, line_info.Normal);

        mAcc += InplaneGravity;





        if (mPhysicsState != PHYSICS_ON_INVISIBLE)

            mLastFallLine = InplaneGravity;

        mLastPolyNormal = line_info.Normal;
        CVectorRotateToPlane(









            &velocity, &line_info.Normal, &velocity);
    }
    else
    {

        mAcc += Gravity;
    }





    if (mPhysicsState == PHYSICS_ON_INVISIBLE || mInBail != 0)
        return;


    CVector SideVelocity;
    dot = Mips_CVecDotProd(
        &velocity, &mRight);
    SideVelocity.vx =
        Mips_FixMul(dot, mRight.vx);
    SideVelocity.vy =
        Mips_FixMul(dot, mRight.vy);
    SideVelocity.vz =
        Mips_FixMul(dot, mRight.vz);
    velocity -= SideVelocity;







    CVector ForwardsVelocity;
    dot = Mips_CVecDotProd(
        &velocity, &mFront);
    ForwardsVelocity.vx =
        Mips_FixMul(dot, mFront.vx);
    ForwardsVelocity.vy =
        Mips_FixMul(dot, mFront.vy);
    ForwardsVelocity.vz =
        Mips_FixMul(dot, mFront.vz);

    if (mTooFast == 0)
    {
        if (AutoKickEnabled != 0)
        {
            mAcc.vx -=
                Mips_FixMul(8, ForwardsVelocity.vx);
            mAcc.vy -=
                Mips_FixMul(8, ForwardsVelocity.vy);
            mAcc.vz -=
                Mips_FixMul(8, ForwardsVelocity.vz);
        }
    }
    else
    {
        mAcc.vx -=
            Mips_FixMul(82, ForwardsVelocity.vx);
        mAcc.vy -=
            Mips_FixMul(82, ForwardsVelocity.vy);
        mAcc.vz -=
            Mips_FixMul(82, ForwardsVelocity.vz);
    }

    if (mTerrain == 5)
    {
        mAcc.vx -=
            Mips_FixMul(120, ForwardsVelocity.vx);
        mAcc.vy -=
            Mips_FixMul(120, ForwardsVelocity.vy);
        mAcc.vz -=
            Mips_FixMul(120, ForwardsVelocity.vz);
    }
    if (mTerrain == 6)
    {
        mAcc.vx -=
            Mips_FixMul(120, ForwardsVelocity.vx);
        mAcc.vy -=
            Mips_FixMul(120, ForwardsVelocity.vy);
        mAcc.vz -=
            Mips_FixMul(120, ForwardsVelocity.vz);
    }
    if (mTerrain == 3)
    {
        mAcc.vx -=
            Mips_FixMul(180, ForwardsVelocity.vx);
        mAcc.vy -=
            Mips_FixMul(180, ForwardsVelocity.vy);
        mAcc.vz -=
            Mips_FixMul(180, ForwardsVelocity.vz);
    }
    if (mManual != 0)
    {
        mAcc.vx -=
            Mips_FixMul(20, ForwardsVelocity.vx);
        mAcc.vy -=
            Mips_FixMul(20, ForwardsVelocity.vy);
        mAcc.vz -=
            Mips_FixMul(20, ForwardsVelocity.vz);
    }
}






























/**
 * Arc-cosine stub that ignores its argument.
 *
 * @param a  Cosine value; unused.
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
        setVector(&TmpCV, Normal.vx, Normal.vy, Normal.vz);

        if (Mips_CVecDotProd(&mUp, &TmpCV) < 2000
            && mUp.vy > -2000)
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

    if (mStickToInvisible != 0)
    {
        if (mJustUp == 0
            || (XFrames - mJustUp) < 5
            || Face_Visible != 0)
        {
            StateTransition(PHYSICS_ON_INVISIBLE, 6112);
            return;
        }
    }

    StateTransition(PHYSICS_IN_AIR, 6119);

    if (mPad->Up.Pressed != 0
        || mAY < -StickDeadZone)
    {
        NewMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
        SVECTOR Push = line_info.Normal;
        mVel.vx -= Mips_FixMul(Push.vx, NewMag / 4);
        mVel.vz -= Mips_FixMul(Push.vz, NewMag / 4);
    }

    mIsOnTaggedPoly = 0;
    if (mManIsJumping == 0 || mDoingATrick == 0)
    {






        this->Trick_TakeOff();
        this->Debug_RunAnim(JumpAirAnim, __LINE__);
        mManIsJumping = 1;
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
    if (mInBail != 0)
        return;
    if (mAnim == CessSlideAnim)
        return;
    if (mManual != 0)
        return;
    if (mPhysicsState == PHYSICS_ON_INVISIBLE)
        return;

    Sint32 Direction;
    Sint32 OtherDirection;
    Sint32 FoundFirst = 0;

    /* Walk back through the input ring for a matching up/down pair. */
    Sint32 LastEvent = mEventQueuePos - 1;
    if (LastEvent < 0)
        LastEvent = ButtonEventCount - 1;


    Sint32 FirstEvent = -1;
    Sint32 Event = this
                    ->GetPreviousPressedEvent(
                        LastEvent, 0, Time, LastEvent);

    while (Event >= 0)
    {
        if (FoundFirst == 0)
        {
            /* The most recent press must be button 1 or 2 to start a pair. */
            if (mEventQueue[Event].Button < 1 || mEventQueue[Event].Button > 2)
                break;
            Direction = mEventQueue[Event].Button;
            OtherDirection = 1;
            if (Direction == 1)
                OtherDirection = 2;
            FoundFirst = 1;
            FirstEvent = Event;
        }
        else
        {
            if (mEventQueue[Event].Button == OtherDirection)
            {
                mManual = (OtherDirection == 1) ? 1 : 2;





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

        Event = this
                    ->GetPreviousPressedEvent(
                        Event, 1, Time, LastEvent);
    }

    if (mManual == 0)
        return;

    mManualPos = mPos;
    mManualReleasedLR = 0;






















    // Keep any stronger lean in the requested direction before damping.
    if (mManual == 1)
    {
        if (mManualLeanDir < Sint32(PHYSICS_MANUAL_LEAN(this)))
            mManualLeanDir = PHYSICS_MANUAL_LEAN(this);
    }


    else if (mManualLeanDir > Sint32(0 - PHYSICS_MANUAL_LEAN(this)))
    {
        mManualLeanDir = 0 - PHYSICS_MANUAL_LEAN(this);
    }

    {
        Sint32 lean, overrideValue, elapsed;
        PHYSICS_READ_BALANCE(Manual, lean, overrideValue, elapsed);
        mManualLeanDir = PhysicsDampedLean(this, lean, overrideValue, elapsed);
    }

    mManualLean += mManualCheese * (mManualLean < 0 ? -1 : 1);
    mManualLean = PhysicsAbsolute(mManualLean) * (mManualLeanDir < 0 ? -1 : 1);
    mManualCheese = 4000;







    if (mPhysicsState == PHYSICS_ON_GROUND)
    {
        if (mManual == 1)
            this->Debug_RunAnim(ManualAnim, __LINE__);
        else
            this->Debug_RunAnim(NoseManualAnim, __LINE__);
    }
    else
    {
        printf("Need manual anim!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
}

#undef PHYSICS_READ_BALANCE
#undef PHYSICS_TIMED_LEAN
#undef PHYSICS_BALANCE_RESISTANCE
#undef PHYSICS_MANUAL_LEAN
#undef PHYSICS_BALANCE_STAT
#undef PHYSICS_BALANCE_POINTS

/** A steep downward normal throws a wall-riding skater off. */
static inline bool PhysicsNormalFacesDown(Sint16 normalY)
{
    enum { DownwardNormalThreshold = 3278 };
    return normalY >= DownwardNormalThreshold;
}

/** Expand a signed surface normal into the skater's up vector. */
static inline void PhysicsSetSurfaceUp(CBruce *bruce, const SVECTOR &normal)
{
    Sint32 _x = normal.vx;
    Sint32 _y = normal.vy;
    Sint32 _z = normal.vz;
    setVector(&bruce->mUp, _x, _y, _z);
}

/** Remember the current surface normal at full width. */
static inline void PhysicsRememberContactNormal(CBruce *bruce)
{
    Sint32 _x = bruce->mNormal.vx;
    Sint32 _y = bruce->mNormal.vy;
    Sint32 _z = bruce->mNormal.vz;
    setVector(&bruce->mOldNormal, _x, _y, _z);
}

/**
 * Integrates the airborne skater one frame, spins the board through the pitch
 * and lean angles, then sweeps the travelled segment for a collision.  A wall
 * becomes a wall ride — or a bail when the face points downward, the approach
 * is too square-on, or it comes too soon after the last one — a skateable or
 * air poly becomes a landing, and anything else is a crash that reflects the
 * skater off the surface.  While rising in the first 30 frames of a stick-to
 * jump, a second short probe below the board catches air polys the movement
 * segment missed.
 */
void CBruce::DoInAirPhysics()
{
    enum {
        WallRideReleaseWindow = 20,
        WallRideCooldown = 40,
        WallRideApproachLimit = 3547,
        LandingManualWindow = 40,
        DeflectionAngle = PhysicsFullTurn / 16,
        DeflectionSpeed = 2 * ONE,
        StickToFrames = 30
    };
    CVector vMovement;
    Sint32 Speed;
    Sint32 TurnAngle;
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;
    SLineInfo line_info;
    CVector Old;

    Old = mPos;

    mPos += ((mVel * TimeScale) >> TimeScaleShift)
        + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);

    Platform_HandleBounce(this);

    if (mPitchAngle != 0)
    {
        VECTOR zero;
        VECTOR v;
        VECTOR v2;
        VECTOR v3;

        zero.vz = 0;
        zero.vy = 0;
        zero.vx = 0;
        TransMatrix(&mRotationMatrix, &zero);
        TransMatrix(&SurfaceRotMatrix, &zero);

        v.vx = 0;
        v.vy = SpinPivotHeight;
        v.vz = 0;
        ApplyMatrixLV(&mRotationMatrix, &v, &v2);

        RotAngle.vz = 0;
        RotAngle.vy = 0;
        RotAngle.vx = mPitchAngle & PhysicsAngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        ApplyMatrixLV(&mRotationMatrix, &v, &v3);

        PhysicsKeepPivot(this, v2, v3);
    }

    // This speed check has no effect on steering in the demo.
    vMovement = mPos - mOldPos;
    Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));

    Speed = PhysicsCappedSpeed(this, Speed);

    TurnAngle = mLeanAngle >> 12;
    Mips_FixMul(TurnAngle, 3 * ONE / 4);


    if (TurnAngle != 0)
    {




        RotAngle.vz = 0;
        RotAngle.vx = 0;
        RotAngle.vy = TurnAngle & PhysicsAngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);

        mTallyAngles += TurnAngle;
        if (mTallyAngles >= PhysicsHalfTurn)
        {
            mTallyAngles -= PhysicsHalfTurn;
            if (mNoSpinScore == 0)
                mNum180Spins++;
        }
        if (mTallyAngles <= -PhysicsHalfTurn)
        {
            mTallyAngles += PhysicsHalfTurn;
            if (mNoSpinScore == 0)
                mNum180Spins++;
        }
    }





    if (mPhysicsState != PHYSICS_ON_INVISIBLE)
        this->UprightSideways();









    PhysicsSetMovementLine(this, line_info);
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

                || mPad->Triangle.ReleasedTime < WallRideReleaseWindow))
        {
            CVector UnitVel;
            CVector FaceNormal;






            Sint32 TooFlat = PhysicsNormalFacesDown(line_info.Normal.vy);





            UnitVel = mVel;
            UnitVel.vy = 0;
            M3dUtils_NormaliseVector(&UnitVel);


            FaceNormal.vx = line_info.Normal.vx;
            FaceNormal.vy = 0;
            FaceNormal.vz = line_info.Normal.vz;
            M3dUtils_NormaliseVector(&FaceNormal);



            Sint32 VelNormal =
                Mips_CVecDotProd(&FaceNormal, &UnitVel);








            if (!TooFlat
                && PhysicsAbsolute(VelNormal) < WallRideApproachLimit
                && XFrames - mWallrideTime > WallRideCooldown)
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

                    this->FrigDarkenObject();



                    StateTransition(PHYSICS_IN_WALLRIDE, 6584);
                    SFX_PlayX(179, SkaterSoundVolume, 0);

                    mWallrideTime = XFrames;
                    PhysicsMoveToSurface(this, line_info);


                    ProjectCVectorToPlane(&mFront, line_info.Normal);
                    M3dUtils_NormaliseVector(&mFront);
                    PhysicsSetSurfaceUp(this, line_info.Normal);
                    gte_ldopv1(&mFront);
                    gte_ldopv2(&mUp);
                    gte_op12();
                    gte_stlvnl(&mRight);

                    this->RotMatrixFromFRUVectors();


                    this->FlipToVelocity();

                    mSameNormal = 0;
                    PhysicsSetContactNormal(this, line_info.Normal);


                    ProjectCVectorToPlane(&mVel, line_info.Normal);



                    gte_ldopv1(&WorldUp);
                    gte_ldopv2(&mUp);
                    gte_op12();
                    CVector WallRight;
                    gte_stlvnl(&WallRight);
                    this->RotMatrixFromFRUVectors();

                    // Mirroring exchanges the two wall-ride animations.
                    if ((mExtraFlags & CSuper::Mirrored) != 0)
                    {
                        if (Mips_CVecDotProd(&WallRight, &mVel) >= 0)
                            this->Debug_RunAnim(WallOnLeftAnim, __LINE__);
                        else


                            this->Debug_RunAnim(WallOnRightAnim, __LINE__);
                    }
                    else
                    {

                        if (Mips_CVecDotProd(&WallRight, &mVel) >= 0)

                            this->Debug_RunAnim(WallOnRightAnim, __LINE__);
                        else


                            this->Debug_RunAnim(WallOnLeftAnim, __LINE__);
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
        else if (Face_Skateable == 0



















                 && (Face_Air == 0 || mPhysicsState != PHYSICS_IN_AIR_STICK_TO))
        {




            switch (Face_Terrain)
            {
            case 7:
                SFX_PlayX(53, SkaterSoundVolume, 0);
                break;
            case 9:

                if (GLevel == 8)

                    SFX_PlayX(137, SkaterSoundVolume, 0);
                else


                    SFX_PlayX(40, SkaterSoundVolume, 0);
                break;
            }











            if (mDontStickTimer != 0)
            {


                mDontStickTimer = 10;
                this->RotateHeadingAndVelocity(

                    Rnd(2) * (2 * DeflectionAngle) - DeflectionAngle, 1, 0);
            }







            setVector(&mNormal, 0, -ONE, 0);
            PhysicsRememberContactNormal(this);
            mSameNormal = 0;

            this->OrientToNormal();


            mNoTrick = 15;
            this->MoveOriginTo(
                line_info.Position.vx + line_info.Normal.vx,
                line_info.Position.vy + line_info.Normal.vy,


                line_info.Position.vz + line_info.Normal.vz);
            mNoTrick = 15;



            StateTransition(PHYSICS_IN_AIR, 6747);

            mManIsJumping = 1;
            this->ReflectHeadingVelocityInPlane(
                line_info.Normal, 0);

            mVel.vx += line_info.Normal.vx / 4;
            mVel.vy += line_info.Normal.vy / 4;
            mVel.vz += line_info.Normal.vz / 4;




            if (Rnd(3) == 0)
            {



                mVel.vx += Rnd(2 * DeflectionSpeed) - DeflectionSpeed;
                mVel.vz += Rnd(2 * DeflectionSpeed) - DeflectionSpeed;
            }


            return;
        }
        else













        {
            PhysicsMoveToSurface(this, line_info);

            if (mInBail == 0 && Face_Air != 0)
            {










                this->HitAirPoly(line_info);
            }
            else
            {



                mLeanAngle = 0;
                mpRailTrickQueued = 0;


                if (mPhysicsState != PHYSICS_IN_AIR_STICK_TO
                    || XFrames - mJumpFrame > StickToFrames)
                {



                    mTerrain = Face_Terrain;
                    StateTransition(PHYSICS_ON_GROUND, 6819);

                    if (mInBail == 0)
                    {
                        this->HandleBailPerpendicular(line_info.Normal);
                        this->HandleLeaningBail(line_info.Normal);
                        this->HandleBailOnLanding(6825);

                        this->MaybeManual(LandingManualWindow, 0);
                    }

                    mLandedTime = XFrames;
                }
            }










































            mIsOnTaggedPoly = PhysicsFaceTag(line_info.pFace);

            if (mPhysicsState != PHYSICS_IN_AIR)
            {

                ProjectCVectorToPlane(&mVel, line_info.Normal);
                PhysicsSetContactNormal(this, line_info.Normal);





                mSameNormal = 0;
                this->OrientToNormal();
            }
        }
    }
    else
    {


        mAcc += mAirGravity;
    }


    if (mVel.vy < 0
        && mPhysicsState == PHYSICS_IN_AIR_STICK_TO
        && XFrames - mJumpFrame < StickToFrames
        && mInBail == 0)
    {


        copyVector(&line_info.StartCoords, &mPos);
        setVector(&line_info.EndCoords,
            mPos.vx - mUp.vx * ShortProbeDepth,
            mPos.vy - mUp.vy * ShortProbeDepth,
            mPos.vz - mUp.vz * ShortProbeDepth);



        M3dColij_InitLineInfo(&line_info);
        M3dZone_LineToItem(&line_info, 1);
        GetFaceFlags(&line_info);

        if (line_info.pItem != 0 && Face_Air != 0)


            this->HitAirPoly(line_info);
    }
}

/** Ollie strength uses the skater's toughness and the board's ollie stat. */
#define PHYSICS_OLLIE_STAT(skater) \
    PHYSICS_EFFECTIVE_STAT(skater, Cheat_StatsOverride, Toughness, ollie)
#define PHYSICS_AIR_STAT(skater) \
    PHYSICS_EFFECTIVE_STAT(skater, Cheat_StatsOverride, Air, air)

/** Jump charge time depends on both stats. Launch strength uses one of them. */
#define PHYSICS_JUMP_CHARGE_FRAMES(skater) \
    (15 - (PHYSICS_OLLIE_STAT(skater) + PHYSICS_AIR_STAT(skater)) / 2)
#define PHYSICS_JUMP_MIN(stat) (18 - (10 - (stat)) / 3)
#define PHYSICS_JUMP_MAX(stat) (32 - (10 - (stat)) / 2)

/** Apply the charged jump using the air or ollie stat for this surface. */
#define PHYSICS_JUMP_BOOST(skater, stat)                                  \
    ((((skater)->mJumpStrength *                                          \
       ((PHYSICS_JUMP_MAX(stat) - PHYSICS_JUMP_MIN(stat)) << 10))         \
      / PHYSICS_JUMP_CHARGE_FRAMES(skater)                                \
      + PHYSICS_JUMP_MAX(stat) * 1024) * 3)

/**
 * Award FOOTPLANT and launch the skater into the air at full jump strength.
 * His velocity keeps its speed but points against his front axis, is nudged
 * slightly back toward his front in X and Z, and gains three times the upward
 * speed of a full-strength jump, which his ollie and air stats scale.
 */
void CBruce::DoFootPlantPhysics()
{
    this->Trick_Trick("FOOTPLANT", 100, 0);

    mJumpStrength = PHYSICS_JUMP_CHARGE_FRAMES(this);
    StateTransition(PHYSICS_IN_AIR, 6948);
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

    mDontStickTimer = 5;

    if (mAnim != HandPlantAnim && mAnim != ReverseHandPlantAnim)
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
        StateTransition(PHYSICS_ON_GROUND, 7013);
        mTrickAwarded = 1;
        this->Trick_Land();
        mPos.vx += mUp.vx * ExitOffset;
        mPos.vy += mUp.vy * ExitOffset;
        mPos.vz += mUp.vz * ExitOffset;
        if (mAnim >= ReverseAnimThreshold)
        {
            mFlipAfter = 0;
            mRotateAfter = 0;
            mExtraFlags ^= CSuper::Mirrored;
            mFront.vx = mRotationMatrix.m[0][2] = -mFront.vx;
            mFront.vy = mRotationMatrix.m[1][2] = -mFront.vy;
            mFront.vz = mRotationMatrix.m[2][2] = -mFront.vz;
            mRight.vx = mRotationMatrix.m[0][0] = -mRight.vx;
            mRight.vy = mRotationMatrix.m[1][0] = -mRight.vy;
            mRight.vz = mRotationMatrix.m[2][0] = -mRight.vz;
            this->Debug_RunAnim(RollAnim, __LINE__);
        }
    }


}

/** Project the skater's heading and velocity onto the landing surface. */
static inline void PhysicsLandOnFace(CBruce *bruce,
                                     const SVECTOR &normal, Sint32 line)
{
    bruce->StateTransition(PHYSICS_ON_GROUND, line);
    ProjectCVectorToPlane(&bruce->mFront, normal);
    M3dUtils_NormaliseVector(&bruce->mFront);
    PhysicsSetSurfaceUp(bruce, normal);
    gte_ldopv1(&bruce->mFront);
    gte_ldopv2(&bruce->mUp);
    gte_op12();
    gte_stlvnl(&bruce->mRight);
    bruce->RotMatrixFromFRUVectors();

    bruce->mSameNormal = 0;
    PhysicsSetContactNormal(bruce, normal);
    ProjectCVectorToPlane(&bruce->mVel, normal);
}

/** Position and orient the skater against the wall. */
static inline void PhysicsApplyWallContact(CBruce *bruce,
                                           const SLineInfo &line_info,
                                           Sint32 OnInvisible)
{
    bruce->MoveOriginTo(
        line_info.Position.vx + bruce->mUp.vx * SurfaceClearance,
        line_info.Position.vy + bruce->mUp.vy * SurfaceClearance,
        line_info.Position.vz + bruce->mUp.vz * SurfaceClearance);

    if (!OnInvisible)
    {
        bruce->mLastSItem = line_info.pItem;
        bruce->mLastPSX = PSXRegion[bruce->mLastSItem->Region].pPSX;
    }

    PhysicsOrientToSurface(bruce, line_info);
}

/**
 * Advance the skater along the wall he is riding.  Position is integrated from
 * the time-scaled velocity plus half the time-scaled acceleration, the heading
 * is steered toward the last fall line, and the travelled segment is swept for
 * the wall face: on a hit the skater is re-seated on the surface and, when the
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
    Sint32 OnInvisible;
    CVector Gravity;

    Gravity.Set(0, WallRideGravity, 0);

    OnInvisible = mPhysicsState == PHYSICS_ON_INVISIBLE;

    if (mAnimFinished != 0)
    {
        if (mAnim == WallOnRightAnim)
            mFrame = PingPong(WallRideLoopStart, WallRideLoopEnd, WallRideLoopFPS);
        else if (mAnim == WallOnLeftAnim)
            mFrame = PingPong(WallRideLoopStart, WallRideLoopEnd, WallRideLoopFPS);
    }

    mPos += ((mVel * TimeScale) >> TimeScaleShift)
        + (((mAcc * TimeScaleSquared) >> TimeScaleShift) / 2);

    // The wall probe measures speed again after turning.
    vMovement = mPos - mOldPos;
    Speed = FIXED_SQRT(Mips_CVecDotProd(&vMovement, &vMovement));
    Speed = PhysicsCappedSpeed(this, Speed);

    TurnAngle = 0;
    if (mFlipNum == 0 && mTapTurn == 0)
    {
        this->AlignToFallLine(4);
        TurnAngle = mFallLineAdjustment;
    }
    Mips_FixMul(TurnAngle, 3 * ONE / 4);
    this->RotateHeadingAndVelocity(
        PhysicsScaledTurn(TurnAngle, TimeScale), !OnInvisible, 0);

    PhysicsSetMovementLine(this, line_info);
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
            PhysicsApplyWallContact(this, line_info, OnInvisible);




















            if (Face_Skateable != 0)



            {
                PhysicsLandOnFace(this, line_info.Normal, 7193);
            }
        }
    }
























    this->FRUVectorsFromRotMatrix();
    PhysicsSetSurfaceProbe(line_info, this, ShortProbeDepth);













    M3dColij_InitLineInfo(&line_info);
    M3dZone_LineToItem(&line_info, 1);
    GetFaceFlags(&line_info);

    if (line_info.pItem != 0)
    {

        Sint32 d = line_info.Distance;
        Sint32 CheckDist = SurfaceContactDistance;

        if (CheckDist >= d)










        {
            mIsOnTaggedPoly = PhysicsFaceTag(line_info.pFace);
            PhysicsApplyWallContact(this, line_info, OnInvisible);





















            if (Face_Skateable != 0)



            {
















                PhysicsLandOnFace(this, line_info.Normal, 7286);
            }









            else if (PhysicsNormalFacesDown(line_info.Normal.vy))
            {





                mPos = mOldPos;


                StateTransition(PHYSICS_IN_AIR, 7324);
                mManIsJumping = 1;
                mAcc += Gravity;
                this->ReflectHeadingVelocityInPlane(
                    line_info.Normal, WallRideReflectionAngle);
                SFX_Grunt(this);
            }
        }





        InplaneGravity = Gravity;
        ProjectCVectorToPlane(&InplaneGravity, line_info.Normal);

        mAcc += InplaneGravity;


        mLastFallLine = InplaneGravity;



        mLastPolyNormal = line_info.Normal;
        CVectorRotateToPlane(
            &mVel,
            &line_info.Normal,








            &mVel);
    }
    else
    {



        StateTransition(PHYSICS_IN_AIR, 7366);




















        this->Trick_TakeOff();
        mTallyAngles = 0;
        mNum180Spins = 0;

        mDoingATrick = 0;
        mManIsJumping = 1;
        mManual = 0;
        if (mInBail == 0)
        {
            if (mManIsCrouched != 0)
                this->Debug_RunAnim(CrouchedAirAnim, __LINE__);
            else
                this->Debug_RunAnim(StandingAirAnim, __LINE__);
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
        if (mAnim == RollAnim)
        {
            Debug_RunAnim3(CrouchAnim, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
        }
    }
    else if (mAnim == CrouchAnim)
    {
        if (mTargetFrame2 == -1)
        {
            if (mFrame == 0)
                this->Debug_RunAnim(RollAnim, __LINE__);
        }
        else
            this->Debug_RunAnim2(CrouchAnim, CrouchLoopStart, 0, __LINE__);
    }



    if (mAnimFinished != 0)
    {
        switch (mAnim)
        {
        case ManualAnim:
        case NoseManualAnim:









            this->Trick_TakeOff();






            if (mManual == 1)
                this->Trick_Trick("MANUAL", 100, 1);
            else
                this->Trick_Trick("NOSE MANUAL", 100, 1);


            mAnimMode = AnimPingPong;
            mPingPongStart = 5;
            mAnimDir = -1;
            mAnimFinished = 0;
            mPingPongEnd = mFrame;
            mPingPongFrame = mFrame;
            break;


        case CrouchAnim:
            if (mFrame == 0)

                this->Debug_RunAnim(RollAnim, __LINE__);






            break;

        case LandAnim:
        case CrouchedLandAnim:
            if (mManIsCrouched != 0)
            {
                Debug_RunAnim3(CrouchAnim, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
            {
                this->Debug_RunAnim(RollAnim, __LINE__);
            }
            break;

        case CessSlideAnim:
            mCess = 0;
            if (mManIsCrouched != 0)
            {
                Debug_RunAnim3(CrouchAnim, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
            {
                this->Debug_RunAnim(RollAnim, __LINE__);
            }
            break;


        case OllieAnim:
        case NollieAnim:
            if (mManIsCrouched == 0)



                this->Debug_RunAnim(JumpAirAnim, __LINE__);

            break;

        case JumpAirAnim:
            this->Debug_RunAnim(JumpAirAnim, __LINE__);
            break;


        case HandPlantAnim:
            if (mManIsCrouched != 0)
            {

                Debug_RunAnim3(CrouchAnim, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
                this->Debug_RunAnim2(CrouchAnim, CrouchLoopStart, 0, __LINE__);
            break;






        case RollAnim:
            if (mManIsCrouched != 0)
            {

                Debug_RunAnim3(CrouchAnim, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            }
            else
                this->Debug_RunAnim(RollAnim, __LINE__);
            break;








        default:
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
                SFX_PlayX(200, SkaterSoundVolume, 0);
                break;
            case 10:
            case 0xC:
                SFX_PlayX(203, SkaterSoundVolume, 0);

                break;
            case 3:
            case 5:
                SFX_PlayX(202, SkaterSoundVolume, 0);



                break;
            case 6:
                break;
            case 1:
            case 4:
            case 7:
            case 8:
            case 9:
            case 0xB:
            case 0xD:
            case 0xE:
            case 0xF:
            default:
                SFX_PlayX(5, SkaterSoundVolume, 0);
                break;
            }
            this->Vibrate(2, 1, 0xFF);
            if (mManual != 0)
            {
                if (mManual == 1)
                    this->Debug_RunAnim(ManualAnim, __LINE__);
                else
                    this->Debug_RunAnim(NoseManualAnim, __LINE__);
            }
            else
            {
                if (mManIsCrouched != 0)
                {

                    this->Debug_RunAnim1(CrouchedLandAnim, 3, __LINE__);
                }
                else
                {
                    this->Debug_RunAnim1(LandAnim, 0, __LINE__);
                }
            }

            this->HandleBailOnLanding(7636);

            if (mInBail == 0)
            {

                Sint32 Boost =
                    mPanelData.TotalScore() / 100;
                if (Boost > 20)
                    Boost = 20;
                mSpeedBoost += Boost;
                if (mManual == 0)
                {
                    this->Trick_Land();
                    mDust.Reset(
                        mTerrain, 0);
                }
            }
        }
        mDoingATrick = 0;
    }
    if ((mPad->X.Pressed != 0) &&
        (mInBail == 0))
    {


        mJumpStrength++;
        if (PHYSICS_JUMP_CHARGE_FRAMES(this) < mJumpStrength)
            mJumpStrength = PHYSICS_JUMP_CHARGE_FRAMES(this);



        Sint32 physicsState = mPhysicsState;
        if ((physicsState == PHYSICS_ON_GROUND || physicsState == PHYSICS_STOPPED) &&
            mJumpInhibit == 0)
        {
            mJumpPending = 1;
            if (mManIsCrouched == 0)
            {




                Sint32 lean = mLeanAngle;
                Sint32 sign = lean >> 31;
                if (((lean ^ sign) - sign) < 10 * ONE)
                {
                    mLeanAngle = 0;
                    if (mManual == 0)
                        Debug_RunAnim3(CrouchAnim, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
                }
            }
        }
        else
        {
            if (physicsState == PHYSICS_ON_RAIL && mJumpInhibit == 0)
            {
                mJumpPending = 1;
            }
            else if (physicsState == PHYSICS_IN_WALLRIDE && mJumpInhibit == 0)
            {
                mJumpPending = 1;
            }
        }

        if (mJumpInhibit == 0)
            mManIsCrouched = 1;
        return;
    }

    mJumpInhibit = 0;
    mManIsCrouched = 0;
    if ((0 < mAirTime) && (20 < XFrames - mAirTime))
        mJumpPending = 0;

    if (mJumpPending != 0)
    {
    if (GState == 1 && mPhysicsState != PHYSICS_ON_RAIL
        && mPhysicsState != PHYSICS_IN_WALLRIDE && mManual == 0)
    {
        mJumpPending = 0;
        this->Debug_RunAnim(RollAnim, __LINE__);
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
        mDontStickTimer = 5;
        mSameRailTimer = 5;
        mOnRail = 0;
        mStickToRail = 0;
        mDoingATrick = 0;
        mFront = mRailDir;
        this->AlignHeadingOnRail();
        Speed = Mips_CVecDotProd(
            &mRailDir,
            &mVel);
        mVel.vx = Mips_FixMul(mRailDir.vx, Speed);
        mVel.vy = Mips_FixMul(mRailDir.vy, Speed);
        mVel.vz = Mips_FixMul(mRailDir.vz, Speed);
        Sint32 Rotate = 0;
        if (mPad->Left.Pressed != 0)

            Rotate = -200;

        if (mPad->Right.Pressed != 0)

            Rotate = 200;
        this->RotateHeadingAndVelocity(
            Rotate, 1, 0);
    }

    mStickToInvisible = mIsOnTaggedPoly;


    mJumpsOffWallRide = (mPhysicsState == PHYSICS_IN_WALLRIDE);

    LastPhysics = mPhysicsState;

    if (LastPhysics == PHYSICS_IN_WALLRIDE)
    {
        CVector SurfaceNormal;

        mJumpStrength = PHYSICS_JUMP_CHARGE_FRAMES(this);


        SurfaceNormal.vx = mLastPolyNormal.vx;
        SurfaceNormal.vy = mLastPolyNormal.vy;
        SurfaceNormal.vz = mLastPolyNormal.vz;
        mAcc += SurfaceNormal * 2;
        mVel.vy -= 15 * ONE;
    }
    playedGrindOffSound = 0;


    if (mPhysicsState == PHYSICS_ON_RAIL && mpJumpTrick != 0)
    {







        this->TriggerTrick(mpJumpTrick);
        mpJumpTrick = 0;
        this->HandleGrindOffSound();
        playedGrindOffSound = 1;
    }















    if (PhysicsAbsolute(mUp.vy) < 2500)
    {
        JumpBoost = -PHYSICS_JUMP_BOOST(this, PHYSICS_AIR_STAT(this));
    }
    else
    {
        JumpBoost = -PHYSICS_JUMP_BOOST(this, PHYSICS_OLLIE_STAT(this));
    }
    mVel.vy += JumpBoost;
    mJumps++;
    if (mJumpStrength < PHYSICS_JUMP_CHARGE_FRAMES(this))
        mWeakJumps++;


    mTallyAngles = 0;
    mNum180Spins = 0;



    if (mPhysicsState != PHYSICS_ON_INVISIBLE)
    {
        if ((mStickToInvisible != 0) &&




            (mPhysicsState == PHYSICS_ON_GROUND))
        {
            StateTransition(PHYSICS_IN_AIR_STICK_TO, 7838);
            mInAirStickToStart = XFrames;
        }
        else
        {
            StateTransition(PHYSICS_IN_AIR, 7843);
        }
    }





    if (mDoingAScript == 0)
    {
        Sint32 Time = 20;


        Sint32 LastEvent = mEventQueuePos - 1;
        if (LastEvent < 0)
            LastEvent = ButtonEventCount - 1;



        Sint32 FirstEvent = -1;
        Sint32 SecondEvent = -1;
        Sint32 Event = this
                        ->GetPreviousPressedEvent(
                            LastEvent, 0, 20, LastEvent);
        while (Event >= 0)
        {
            if (FirstEvent != -1)
            {
                if (mEventQueue[Event].Button == 1)
                {
                    SecondEvent = Event;
                    break;
                }
            }
            else if (mEventQueue[Event].Button == 1)
            {
                FirstEvent = Event;
                Time = 35;
            }

            Event = this
                        ->GetPreviousPressedEvent(
                            Event, 1, Time, LastEvent);
        }

        if ((((mPad->LeftTwo.Pressed == 0) && (mManual == 0)) &&
             (FirstEvent != -1)) &&
            (LastPhysics != PHYSICS_IN_WALLRIDE))
        {
            mTallyAngles = 0;
            mNum180Spins = 0;

            // The demo stores this jump name alongside the two awarded below.
            const char *const fastplantName = "FASTPLANT";

            if (SecondEvent != -1)
            {
                this->Trick_TakeOff();
                mVel.vy -= 5 * ONE;


                this->Trick_Trick("BONELESS", 250, 0);
                this->Debug_RunAnim1(BonelessAnim, 5, __LINE__);

                SFX_PlayX(180, SkaterSoundVolume, 0);

                this->ButtonRemoveLast(1, 1);
            }
            else
            {

                this->Trick_TakeOff();
                this->Trick_Trick("NOLLIE", 200, 0);

                this->Debug_RunAnim(NollieAnim, __LINE__);
            }
            this->ButtonRemoveLast(1, 1);
            mTrickAwarded = 1;
        }
        else
        {
            this->Trick_TakeOff();

            this->Debug_RunAnim(OllieAnim, __LINE__);
        }
    }
    if (!playedGrindOffSound)
    {
        SFX_PlayX((mTerrain == 12) ? 199 : 6,
            SkaterSoundVolume, 0);
    }
    mJumpFrame = XFrames;
    }
    }
    mJumpStrength = 0;
    return;
}

#undef PHYSICS_JUMP_BOOST
#undef PHYSICS_JUMP_MAX
#undef PHYSICS_JUMP_MIN
#undef PHYSICS_JUMP_CHARGE_FRAMES
#undef PHYSICS_AIR_STAT
#undef PHYSICS_OLLIE_STAT

/**
 * Apply the current kick input and kick-animation impulse.
 */
void CBruce::HandleKick()
{
    const Sint32 KickAnimSpeed = 5 * AnimationFrameUnit / 4;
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
        case KickAnim:
            this->Debug_RunAnim(KickFinishAnim, __LINE__);
            SetAnimSpeed(KickAnimSpeed);
            break;
        case KickFinishAnim:

            this->Debug_RunAnim(RollAnim, __LINE__);
            break;
        }
    }



    if (mPhysicsState != PHYSICS_ON_GROUND)
        return;


    if (mKickLockout > 0)
        mKickLockout = mKickLockout - 1;

    Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    CVector mVel2 = mVel;
    ProjectCVectorToPlane(&mVel2, mLastPolyNormal);
    Sint32 x = Mips_CVecDotProd(&mLastFallLine, &mVel2);





    if (mPad->Square.Pressed != 0 || AutoKickEnabled != 0)
    {
        if (mDoingSharpTurn == 0 || mTurning == 0)
        {
            if (mKickLockout == 0)
            {
                if ((x >= -1228 && Speed > mMaxKickSpeed / 2) ||
                    mManIsCrouched != 0)
                {

                    mKickLockout = 20;
                }

                else if (mPhysicsState == PHYSICS_ON_GROUND)
                {
                    // A kick starts only from the rolling animations.
                    switch (mAnim)
                    {
                    case 0:
                    case 5:
                    case 6:
                    case 7:
                        mMaxKickSpeed =
                            PHYSICS_SPEED_LIMIT(this, KickSpeedRating);
                        mKickLockout = 20;
                        mFootSound = 1;

                        this->Debug_RunAnim1(KickAnim, 0, __LINE__);
                        SetAnimSpeed(KickAnimSpeed);
                        break;
                    }
                }
            }

            Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));


            if (mAnim == 2 || mAnim == 3)
            {
                Sint32 KickVal = 4;




                if (mFrame > 10 && mFootSound != 0)
                {



                    Sint32 s = 34;
                    mFootSFX = s;


                    SFX_PlayX(s, SkaterSoundVolume, 0);
                    mFootSound = 0;
                }



                if (mFrame > 10 && mFrame < 16)
                {

                    if (mPad->Square.Pressed != 0)
                        KickVal = 8;
                    if (Speed < mMaxKickSpeed &&

                        mPhysicsState != PHYSICS_ON_INVISIBLE)
                    {
                        mAcc.vx = -mFront.vx * KickVal;
                        mAcc.vy = -mFront.vy * KickVal;
                        mAcc.vz = -mFront.vz * KickVal;
                    }
                }
            }
            else if (mKickLockout > 10 && mKickLockout < 16 &&
                     Speed < mMaxKickSpeed &&
                     mPhysicsState != PHYSICS_ON_INVISIBLE)
            {




                mAcc.vx = -mFront.vx * 4;
                mAcc.vy = -mFront.vy * 4;
                mAcc.vz = -mFront.vz * 4;
            }
        }






        if (AutoKickEnabled != 0)
            return;
    }

    if (mPad->Square.Pressed != 0 && x >= -1228 &&
        mManIsCrouched == 0 && mPhysicsState == PHYSICS_ON_GROUND)
    {
        switch (mAnim)
        {
        case 0:
        case 5:
        case 6:
        case 7:

            mMaxKickSpeed = PHYSICS_SPEED_LIMIT(this, FastKickSpeedRating);
            mKickLockout = 20;

            this->Debug_RunAnim1(KickAnim, 0, __LINE__);
            SetAnimSpeed(KickAnimSpeed);
            mFootSound = 1;
            break;
        }
    }

    {
        Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));


        if (mAnim == 2 || mAnim == 3)
        {
            Sint32 KickVal = 4;


            if (mFrame > 10 && mFrame < 16)
            {
                if (mPad->Square.Pressed != 0)
                    KickVal = 8;
                if (Speed < mMaxKickSpeed &&

                    mPhysicsState != PHYSICS_ON_INVISIBLE)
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

    if (TurnAngle != 0 && mInBail == 0)
    {







        RotAngle.vz = 0;
        RotAngle.vx = 0;
        RotAngle.vy = TurnAngle & PhysicsAngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);

        this->FRUVectorsFromRotMatrix();


        if (RotateVelocity != 0)
        {








            OldMag = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));


            MATRIX m;
            MATRIX m2;
            CVector mv;
            CVector NewVel1;

            TransposeMatrix(&mOldRotationMatrix, &m2);
            RotAngle.vz = 0;
            RotAngle.vx = 0;
            RotAngle.vy = (TurnAngle - SlipAngle) & PhysicsAngleMask;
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
}

/**
 * Removes inward velocity, adding a small push out of the plane, and when the
 * skater is heading into a collision plane turns his heading to run along it,
 * angled away from it, while preserving an orthonormal front/right/up frame.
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
        Angle = DefaultReflectionAngle;

    {
        Sint32 _x = Normal.vx;
        Sint32 _y = Normal.vy;
        Sint32 _z = Normal.vz;
        setVector(&TmpCV, _x, _y, _z);
    }
    dot = Mips_CVecDotProd(
        &mVel, &TmpCV);
    if (dot < 0)
    {









        mVel.vx -= Mips_FixMul(Normal.vx, dot);
        mVel.vy -= Mips_FixMul(Normal.vy, dot);
        mVel.vz -= Mips_FixMul(Normal.vz, dot);



        mVel.vx += Mips_FixMul(Normal.vx, ReflectionPushSpeed);
        mVel.vy += Mips_FixMul(Normal.vy, ReflectionPushSpeed);
        mVel.vz += Mips_FixMul(Normal.vz, ReflectionPushSpeed);
    }












    setVector(&TmpCV, -Normal.vx, -Normal.vy, -Normal.vz);
    dot = Mips_CVecDotProd(

        &mFront, &TmpCV);
    if (dot < 0)
    {




















        Sint32 sin = M3dMaths_SquareRoot0(ONE * ONE - dot * dot);
        Sint32 cos = dot;
        Sint16 *pShort = (Sint16 *)&SurfaceRotMatrix;
        dot = Mips_CVecDotProd(


            &mRight, &TmpCV);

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
        RotAngle.vz = 0;
        RotAngle.vx = 0;
        if (dot > 0)
            RotAngle.vy = (Angle - PhysicsQuarterTurn) & PhysicsAngleMask;
        else
            RotAngle.vy = (PhysicsQuarterTurn - Angle) & PhysicsAngleMask;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
        this->FRUVectorsFromRotMatrix();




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




        this->RotMatrixFromFRUVectors();
    }
}




/**
 * Computes a speed- and slope-scaled steering adjustment toward the most
 * recent terrain fall line while suppressing repeated turns in one direction.
 *
 * @param Amount  Base steering strength, added to the headroom below top speed
 *                before the slope scales the turn.
 */
void CBruce::AlignToFallLine(Sint32 Amount)
{
    mFallLineAdjustment = 0;






    if (mInBail != 0)
        return;







    Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
    Sint32 dot;


    Sint32 FallLineLength = FIXED_SQRT(Mips_CVecDotProd(&mLastFallLine, &mLastFallLine));




    Sint32 PolyTilt = FallLineLength / 260;
    PolyTilt = (PolyTilt * FallLineLength) / 13000;

    if (PHYSICS_SPEED_LIMIT(this, BaseSpeedRating) < Speed)
        Speed = PHYSICS_SPEED_LIMIT(this, BaseSpeedRating);
    Sint32 angle = (PolyTilt *
        ((Amount << 12) + PHYSICS_SPEED_LIMIT(this, BaseSpeedRating) - Speed)) /
        PHYSICS_SPEED_LIMIT(this, BaseSpeedRating);
    CVector FallLinePerp;
    if (angle == 0)
        return;












    if (mLastXFrames + 10 < XFrames)
        mLastTurnDirection = 0;
    mLastXFrames = XFrames;



    CVector FallLineUnit = mLastFallLine;
    M3dUtils_NormaliseVector(&FallLineUnit);

    VECTOR mLPN;
    copyVector(&mLPN, &mLastPolyNormal);
    gte_ldopv1(&mLPN);
    gte_ldopv2(&FallLineUnit);
    gte_op12();
    gte_stlvnl(&FallLinePerp);


    CVector FrontInPlane = mFront;
    ProjectCVectorToPlane(
        &FrontInPlane, mLastPolyNormal);

    dot = Mips_CVecDotProd(
        &FrontInPlane, &FallLineUnit);
    dot = Mips_CVecDotProd(&mFront, &FallLinePerp);
    if (dot >= 42)
    {
        if (mLastTurnDirection != 2)
        {
            mFallLineAdjustment = -angle;
            mLastTurnDirection = 1;
        }
    }
    else if (dot < -41)
    {

        if (mLastTurnDirection != 1)
        {
            mFallLineAdjustment = angle;
            mLastTurnDirection = 2;
        }
    }
    else
    {




        mLastTurnDirection = 0;
    }
}

/**
 * Apply a small Z-axis roll correction so the skater stays upright
 * relative to the world-up direction.  Uses GTE OP to compute
 * cross(mFront, WorldUp), then dots the result with mUp to detect
 * the lean direction; rotates the body's rotation matrix by
 * +/-0xB and rebuilds the F/R/U vectors.
 */
void CBruce::UprightSideways()
{






















    CVector *mFront = &this->mFront;
    CVector TmpCV;
    MATRIX SurfaceRotMatrix;
    SVECTOR RotAngle;
    VECTOR v;

    gte_ldopv1(mFront);
    gte_ldopv2(&WorldUp);
    gte_op12();
    gte_stlvnl(&v);

    CVector *mUp = &this->mUp;
    TmpCV.vx = v.vx;
    TmpCV.vy = v.vy;
    TmpCV.vz = v.vz;
    Sint32 dot = Mips_CVecDotProd(mUp, &TmpCV);

    if (dot >= 42)
    {
        RotAngle.vy = 0;
        RotAngle.vx = 0;
        RotAngle.vz = 11;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
    }
    else if (dot < -41)
    {
        RotAngle.vy = 0;
        RotAngle.vx = 0;
        RotAngle.vz = 4085;
        RotMatrixYXZ(&RotAngle, &SurfaceRotMatrix);
        MulMatrix(&mRotationMatrix, &SurfaceRotMatrix);
    }
    else
    {
        Mips_CVecDotProd(mUp, &WorldUp);
    }


    this->FRUVectorsFromRotMatrix();
}

/**
 * Copies rotation-matrix column 2 into mFront, column 0 into mRight and
 * column 1 into mUp.
 */
void CBruce::FRUVectorsFromRotMatrix()
{
    mFront.Set(
        mRotationMatrix.m[0][2], mRotationMatrix.m[1][2], mRotationMatrix.m[2][2]);
    mRight.Set(
        mRotationMatrix.m[0][0], mRotationMatrix.m[1][0], mRotationMatrix.m[2][0]);
    mUp.Set(
        mRotationMatrix.m[0][1], mRotationMatrix.m[1][1], mRotationMatrix.m[2][1]);
}

/**
 * Writes mRight, mUp and mFront back into rotation-matrix columns 0, 1 and 2.
 */
void CBruce::RotMatrixFromFRUVectors()
{
    // Load all 9 values (column 0, column 1, column 2)
    Uint16 r00 = mRight.vx;
    Uint16 r10 = mRight.vy;
    Uint16 r20 = mRight.vz;
    Uint16 r01 = mUp.vx;
    Uint16 r11 = mUp.vy;
    Uint16 r21 = mUp.vz;
    Uint16 r02 = mFront.vx;
    Uint16 r12 = mFront.vy;
    Uint16 r22 = mFront.vz;
    // Store to matrix (column by column into rows)
    mRotationMatrix.m[0][0] = r00;
    mRotationMatrix.m[1][0] = r10;
    mRotationMatrix.m[2][0] = r20;
    mRotationMatrix.m[0][1] = r01;
    mRotationMatrix.m[1][1] = r11;
    mRotationMatrix.m[2][1] = r21;
    mRotationMatrix.m[0][2] = r02;
    mRotationMatrix.m[1][2] = r12;
    mRotationMatrix.m[2][2] = r22;
}

/**
 * Store the Euler angles of the skater's current orientation in mAngles.  The
 * up column of the rotation matrix is negated for the conversion and restored
 * afterwards.
 */
void CBruce::SetAnglesFromHeading()
{
    SVECTOR temp;
    Uint16 vx = mRotationMatrix.m[0][1];
    Uint16 vy = mRotationMatrix.m[1][1];
    Uint16 vz = mRotationMatrix.m[2][1];
    mRotationMatrix.m[0][1] = -vx;
    mRotationMatrix.m[1][1] = -vy;
    mRotationMatrix.m[2][1] = -vz;
    M3dUtils_AnglesFromMatrix(&temp, &mRotationMatrix);
    Uint16 vx2 = mRotationMatrix.m[0][1];
    Uint16 vy2 = mRotationMatrix.m[1][1];
    mRotationMatrix.m[0][1] = -vx2;
    Uint16 vz2 = mRotationMatrix.m[2][1];
    mRotationMatrix.m[1][1] = -vy2;
    Sint16 r0 = temp.vx;
    Sint16 r1 = temp.vy;
    Sint16 r2 = temp.vz;
    mRotationMatrix.m[2][1] = -vz2;
    mAngles.vx = r0;
    mAngles.vy = r1;
    mAngles.vz = r2;
}

/** Scale speed by half a fixed-point unit before dividing the signed low word. */
static const Uint32 SoundPitchScale = ONE / 2;

/** Scale the wind sound pitch by the skater's top speed. */
static inline Uint16 PhysicsContinuousAirPitch(
    CBruce *bruce, Sint32 PitchNumerator)
{
    return PitchNumerator / PHYSICS_SPEED_LIMIT(bruce, FinalSpeedRating);
}

/** Scale the ground sound pitch by the skater's top speed. */
static inline void PhysicsContinuousGroundPitch(
    CBruce *bruce, Sint32 PitchNumerator, Sint32 &NewPitch)
{
    if (Cheat_StatsOverride == 0)
    {
        const Uint32 stat = PhysicsSkaterSpeed(bruce);
        const Uint8 board = PhysicsBoardSpeed(bruce);
        if (PHYSICS_HAS_STAT_BOOST(bruce))
            NewPitch = PitchNumerator
                / PHYSICS_RATED_SPEED(board + stat + FinalSpeedRating + StatBoost);
        else
            NewPitch = PitchNumerator
                / PHYSICS_RATED_SPEED(stat + board + FinalSpeedRating);
    }
    else
    {
        NewPitch = PitchNumerator
            / PHYSICS_RATED_SPEED(Cheat_StatsOverride + FinalSpeedRating);
    }
}

/** Record a newly started ground sound and set its volume and pitch scales. */
static inline void PhysicsContinuousApplyGroundSound(
    CBruce *bruce, Uint32 sound, Sint32 level)
{
    bruce->mSFXGround = sound;
    bruce->mGroundVol = level;
    bruce->mGroundPitch = level;
}

/**
 * Maintain the looping wallride, grind, ground, and wind sounds associated
 * with the current physics state.  Ground sounds follow the current terrain;
 * wind volume and pitch scale with velocity and the skater's speed stat.
 */
void CBruce::HandleContinuousSounds()
{
    enum {
        HandplantSoundSpeed = 300000,
        MinWindPitch = 400,
        MinGroundPitch = 700,
        MaxSoundPitch = 1023
    };

    if (mPhysicsState == PHYSICS_IN_WALLRIDE)
    {
        if (mSFXWallride == 0)
        {
            mSFXWallride =
                SFX_PlayX(15, SkaterSoundVolume, 0);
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
                    mSFXGrind =
                        SFX_PlayX(206, SkaterSoundVolume, 0);
                else
                    mSFXGrind =
                        SFX_PlayX(11, SkaterSoundVolume, 0);
                break;
            case 1:
                if (mRailSparks != 0)
                    mSFXGrind =
                        SFX_PlayX(12, SkaterSoundVolume, 0);
                else
                    mSFXGrind =
                        SFX_PlayX(209, SkaterSoundVolume, 0);
                break;
            case 2:
                if (mRailSparks != 0)
                    mSFXGrind =
                        SFX_PlayX(207, SkaterSoundVolume, 0);
                else
                    mSFXGrind =
                        SFX_PlayX(211, SkaterSoundVolume, 0);
                break;
            case 3:
                if (mRailSparks != 0)
                    mSFXGrind =
                        SFX_PlayX(208, SkaterSoundVolume, 0);
                else
                    mSFXGrind =
                        SFX_PlayX(212, SkaterSoundVolume, 0);
                break;
            }
        }
    }
    else if (mSFXGrind != 0)
    {
        SFX_Stop(mSFXGrind);
        mSFXGrind = 0;
    }

    if (mPhysicsState == PHYSICS_ON_GROUND
        || mPhysicsState == PHYSICS_STOPPED)
    {
        if (mSFXGround != 0)
        {
            if (mTerrainSFX != mTerrain
                || mInBail != 0)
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
                PhysicsContinuousApplyGroundSound(
                    this, SFX_PlayX(1, SkaterSoundVolume, 0), 100);
                break;
            case 5:
                mSFXGround =
                    SFX_PlayX(61, SkaterSoundVolume, 0);
                break;
            case 3:
                mSFXGround =
                    SFX_PlayX(33, SkaterSoundVolume, 0);
                break;
            case 13:
                PhysicsContinuousApplyGroundSound(
                    this, SFX_PlayX(56, SkaterSoundVolume, 0), 100);
                break;
            case 4:
                PhysicsContinuousApplyGroundSound(
                    this,
                    SFX_PlayX(
                        GLevel != 7 ? 56 : 169, SkaterSoundVolume, 0),
                    100);
                break;
            case 6:
                mSFXGround =
                    SFX_PlayX(72, SkaterSoundVolume, 0);
                break;
            case 8:
                PhysicsContinuousApplyGroundSound(
                    this, SFX_PlayX(57, SkaterSoundVolume, 0), 100);
                break;
            case 11:
                PhysicsContinuousApplyGroundSound(
                    this, SFX_PlayX(0, SkaterSoundVolume, 0), 100);
                break;
            case 1:
                if (GLevel == 8)
                {
                    PhysicsContinuousApplyGroundSound(
                        this, SFX_PlayX(171, SkaterSoundVolume, 0), 100);
                }
                else
                {
                    mSFXGround =
                        SFX_PlayX(73, SkaterSoundVolume, 0);
                }
                break;
            case 12:
                PhysicsContinuousApplyGroundSound(
                    this,
                    SFX_PlayX(
                        GLevel != 8 ? 55 : 143, SkaterSoundVolume, 0),
                    100);
                break;
            case 10:
                PhysicsContinuousApplyGroundSound(
                    this, SFX_PlayX(71, SkaterSoundVolume, 0), 100);
                break;
            case 14:
                mSFXGround =
                    SFX_PlayX(105, SkaterSoundVolume, 0);
                break;
            case 15:
                PhysicsContinuousApplyGroundSound(
                    this, SFX_PlayX(119, SkaterSoundVolume, 0), 100);
                break;
            default:
                mSFXGround = SFX_PlayX(0, SkaterSoundVolume, 0);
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
            Uint16 NewPitch;
            Uint16 NewVol;

            if (mPhysicsState == PHYSICS_IN_HANDPLANT)
                Spd = HandplantSoundSpeed;

            Sint32 numerator = Spd * 200;
            NewVol = numerator
                / (PHYSICS_SPEED_LIMIT(this, FinalSpeedRating) / 16);
            mSFXAir = SFX_PlayX(
                7, (NewVol * 2) / 3, 0);

            NewPitch = PhysicsContinuousAirPitch(this, Spd * SoundPitchScale);
            if (NewPitch <= MinWindPitch)
                NewPitch = MinWindPitch;
            if (NewPitch > MaxSoundPitch)
                NewPitch = MaxSoundPitch;

            mSFXPitch = NewPitch;
            mSFXVol = NewVol;
            SFX_SetVoicePitch(
                mSFXAir, NewPitch);
        }
        else if (mSFXVol != 0)
        {
            Sint32 volume =
                mSFXVol - (mSFXVol >> 5);
            mSFXVol = volume;
            SFX_ModifyVol(
                mSFXAir, volume, volume);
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
        Sint32 NewPitch;
        Sint32 NewVol;
        PhysicsContinuousGroundPitch(this, Spd * SoundPitchScale, NewPitch);

        Sint32 VolumeNumerator = Spd * 2024;
        NewVol = VolumeNumerator
            / (PHYSICS_SPEED_LIMIT(this, FinalSpeedRating) / 16);
        SFX_ModifyVol(
            mSFXGround, NewVol, NewVol);

        if (NewPitch <= MinGroundPitch)
            NewPitch = MinGroundPitch;
        if (NewPitch > MaxSoundPitch)
            NewPitch = MaxSoundPitch;

        NewPitch =
            (NewPitch * mGroundPitch) / 100;
        SFX_SetVoicePitch(
            mSFXGround, NewPitch);
        mSFXPitch = NewPitch;
        mSFXVol = NewVol;
    }
}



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

    if (mSameNormal < 25)
    {












        if (mSameNormal == 24)
        {
            normal.vx = mNormal.vx;
            normal.vy = mNormal.vy;
            normal.vz = mNormal.vz;
        }
        else
        {
            normal.vx = mOldNormal.vx
                        + ((mNormal.vx
                            - mOldNormal.vx)
                           >> 2);
            normal.vy = mOldNormal.vy
                        + ((mNormal.vy
                            - mOldNormal.vy)
                           >> 2);
            normal.vz = mOldNormal.vz
                        + ((mNormal.vz
                            - mOldNormal.vz)
                           >> 2);
        }

        M3dUtils_NormaliseVector(&normal);

        mFront.Set(mRotationMatrix.m[0][2],
                          mRotationMatrix.m[1][2],
                          mRotationMatrix.m[2][2]);

        gte_ldopv1(&mFront);
        gte_ldopv2(&normal);
        gte_op12();
        gte_stlvnl(&x1);
        M3dUtils_NormaliseVector(&x1);

        gte_ldopv1(&normal);
        gte_ldopv2(&x1);
        gte_op12();
        gte_stlvnl(&z1);

        mRotationMatrix.m[0][0] = x1.vx;
        mRight.vx = (Sint16)x1.vx;
        mRotationMatrix.m[1][0] = x1.vy;
        mRight.vy = (Sint16)x1.vy;
        mRotationMatrix.m[2][0] = x1.vz;
        mRight.vz = (Sint16)x1.vz;

        mRotationMatrix.m[0][1] = normal.vx;
        mUp.vx = (Sint16)normal.vx;
        mRotationMatrix.m[1][1] = normal.vy;
        mUp.vy = (Sint16)normal.vy;
        mRotationMatrix.m[2][1] = normal.vz;
        mUp.vz = (Sint16)normal.vz;

        mRotationMatrix.m[0][2] = z1.vx;
        mFront.vx = (Sint16)z1.vx;
        mRotationMatrix.m[1][2] = z1.vy;
        mFront.vy = (Sint16)z1.vy;
        mRotationMatrix.m[2][2] = z1.vz;
        mFront.vz = (Sint16)z1.vz;

        mOldNormal.vx = normal.vx;
        mOldNormal.vy = normal.vy;
        mOldNormal.vz = normal.vz;
    }
}

/**
 * Two-player collision: when neither skater is bailing and they are within
 * 0x3C of each other, compares both velocities with the direction from this
 * skater to the other.  The skater run into from behind bails; in a head-on
 * collision the slower one bails; skaters moving apart are left alone.
 */
void CBruce::HandlePlayerCollisions()
{
    if (!mInBail && !mpOtherPlayer->mInBail)
    {
        CVector BetweenPlayers = mpOtherPlayer->mPos - mPos;
        if (BetweenPlayers.Length() < 60)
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
 * Scale one velocity component by the ratio of the two whole speeds.
 * The PS1 keeps the low word of the product and divides it as a signed value.
 */
static inline Sint32 LimitVelocityComponent(
    const CBruce *bruce, Sint32 component, Sint32 speed)
{
    return (component *
                  (PHYSICS_SPEED_LIMIT(bruce, FinalSpeedRating) >> 12)) /
           (speed >> 12);
}

/**
 * Cap the skater's velocity at his top speed, which comes from his speed stat
 * plus board and fire bonuses.  When auto-kick is switched off for the player,
 * low speeds also bleed away and a near-stationary skater is brought to rest.
 */
void CBruce::LimitFinalSpeed()
{
    Sint32 Spd;
    Sint32 AutoKickEnabled;
    Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    if (Spd > PHYSICS_SPEED_LIMIT(this, FinalSpeedRating))
    {
        mVel.vx = LimitVelocityComponent(this, mVel.vx, Spd);
        mVel.vy = LimitVelocityComponent(this, mVel.vy, Spd);
        mVel.vz = LimitVelocityComponent(this, mVel.vz, Spd);
        Spd = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));
    }

    if (GGame != GAME_HORSE)
        AutoKickEnabled = GCareer.Options.AutoKickEnabled[mIndex];
    else
        AutoKickEnabled =
            GCareer.Options.AutoKickEnabled[mIndex ^ GHorsePlayer];

    if (AutoKickEnabled == 0)
    {
        /* Below walking pace the skater bleeds speed; below a crawl it stops. */
        if (PhysicsAbsolute(Spd) < 16 * ONE)
        {
            mVel.vx -= mVel.vx / 32;
            mVel.vy -= mVel.vy / 32;
            mVel.vz -= mVel.vz / 32;
        }

        if (PhysicsAbsolute(Spd) < 2 * ONE)
        {
            mVel.vx -= mVel.vx / 4;
            if (PhysicsAbsolute(mVel.vx) < 16)
                mVel.vx = 0;

            mVel.vy -= mVel.vy / 4;
            if (PhysicsAbsolute(mVel.vy) < 16)
                mVel.vy = 0;

            mVel.vz -= mVel.vz / 4;
            if (PhysicsAbsolute(mVel.vz) < 16)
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
    SLineInfo LInfo;
    CVector unit;

    if ((check.vx | check.vy | check.vz) != 0)
    {
        last_valid = check;


        Utils_CalcUnit(unit, last_valid);
        CVector old = mOldPos - unit * 16;

        LInfo.StartCoords.Set(old.vx, old.vy, old.vz);
        LInfo.EndCoords.Set(
            mPos.vx, mPos.vy, mPos.vz);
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
 * Constrain the skater's motion while he is bailing.  Horizontal acceleration
 * and jump state are cleared, upward velocity is removed for a limited bail or
 * on an invisible face, and the script-set heavy friction slows him down.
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















































    // The first game moved through its bail animations here. Bail scripts
    // replaced this, and nothing in the demo that still runs uses mBailState.
    switch (mBailState)
    {
    case BAIL_SLIDE:
        if (mFrame >= 15 && !mHeadHit && mPhysicsState == PHYSICS_ON_GROUND)
        {
            Vibrate(4, 1, 255);
            SFX_PlayX(38, SkaterSoundVolume, 0);
            BloodSplat(SkaterHeadHook, DefaultBloodSplatLimit);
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
            if (mAnim == HeadBailAnim)
                mBailState = BAIL_GET_UP;
            else
                mBailState = BAIL_SLIDING;
        }
        break;

    case BAIL_SLOW:
        if (mFrame >= 15 && !mHeadHit && mPhysicsState == PHYSICS_ON_GROUND)
        {
            Vibrate(4, 1, 255);
            SFX_PlayX(38, SkaterSoundVolume, 0);
            BloodSplat(SkaterHeadHook, DefaultBloodSplatLimit);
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
            if (mAnim == HeadBailAnim)
                mBailState = BAIL_GET_UP;
            else
            {
                Debug_RunAnim(BailRollAnim, __LINE__);
                mBailState = BAIL_ROLL;
            }
        }
        break;

    case BAIL_ROLL:
        if (mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx = 0;
            mVel.vy = 0;
            mVel.vz = 0;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
        {
            Debug_RunAnim1(BailSlideAnim, 99, __LINE__);
            mBailState = BAIL_GET_UP;
        }
        break;

    case BAIL_SLIDING:
        if (mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx -= ((mVel.vx >> 5) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 5) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 5) * TimeScale) >> TimeScaleShift;
        }
        Debug_RunAnim1(BailSlideAnim, 30, __LINE__);
        mBailState = BAIL_SLIDE_STOP;
        break;

    case BAIL_TUMBLE:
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
            mBailState = BAIL_GET_UP;
        break;

    case BAIL_SLIDE_STOP:
        if (mFrame >= 51 && mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx -= ((mVel.vx >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 2) * TimeScale) >> TimeScaleShift;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
            mBailState = BAIL_GET_UP;
        break;

    case BAIL_WALL:
        if (mFrame < 18)
        {
            mVel.vx -= ((mVel.vx >> 4) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 4) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 4) * TimeScale) >> TimeScaleShift;
            mAcc.vy = 0;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
        {
            Debug_RunAnim1(BailSlideAnim, 76, __LINE__);
            mBailState = BAIL_GET_UP;
        }
        break;

    case BAIL_HEAD:
        if (mFrame >= 29 && mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx -= ((mVel.vx >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vy -= ((mVel.vy >> 2) * TimeScale) >> TimeScaleShift;
            mVel.vz -= ((mVel.vz >> 2) * TimeScale) >> TimeScaleShift;
        }
        if (mAnimFinished && mPhysicsState == PHYSICS_ON_GROUND)
        {
            Debug_RunAnim1(HeadBailAnim, 36, __LINE__);
            mBailState = BAIL_GET_UP;
        }
        break;

    case BAIL_GET_UP:
        if (mPhysicsState == PHYSICS_ON_GROUND)
        {
            mVel.vx = 0;
            mVel.vy = 0;
            mVel.vz = 0;
        }
        if (mFrame >= 112)
            BoardOn();
        if (mAnimFinished)
        {
            mBrakeMode = BrakeWaitForRelease;
            if (mManIsCrouched && mPad->Down.Pressed)
                Debug_RunAnim3(CrouchAnim, 0, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            else
            {
                mManIsCrouched = 0;
                Debug_RunAnim(RollAnim, __LINE__);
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

    Sint32 SideCol = mInBail ? 70 : 10;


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
 * Dispatch the skater's current physics state.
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
        if (mBrakeMode == BrakeIdle && mInBail == 0
            && mManual == 0 && mAnim != CessSlideAnim




            && mPad->RightTwo.Triggered != 0)
        {
            mPad->RightTwo.Triggered = 0;
            Sint32 choice = Rnd(128);
            if (choice >= 64)

                SFX_PlayX(174, SkaterSoundVolume, 0);
            else


                SFX_PlayX(175, SkaterSoundVolume, 0);


            Debug_RunAnim(CessSlideAnim, __LINE__);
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
            Trick_Trick(
                mpGrindGapTrick->Name, -mpGrindGapTrick->Score, 2);
            SFX_PlayX(161, SkaterSoundVolume, 0);
            mpGrindGapTrick = 0;
        }
        enum { ResetGapChecksum = 12345 };





        for (Sint32 i = 0; i < 10; i++)
        {
            if (mGapType[i] < 10000)

                mGapChecksum[i] = ResetGapChecksum;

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
            if (XFrames - mInAirStickToStart > 25)
                StateTransition(PHYSICS_IN_AIR, 9609);
        }
        break;
    case PHYSICS_ON_INVISIBLE:

        DoOnGroundPhysics();



        break;
    }
}

/**
 * Apply braking input and braking-state transitions.
 */
void CBruce::HandleBraking()
{
    enum {
        MinimumBrakeSpeed = 10 * ONE,
        SlowBrakeLimit = 48 * ONE,
        MinimumUpDot = 768,
        BrakeLockoutFrames = 2,
        SlowBrakeSound = 2,
        SlideSoundA = 176,
        SlideSoundB = 177
    };
    Sint32 DownOnly;
    Sint32 BrakeVal;
    Sint32 Speed;
    Sint32 Angle;

    // A cess, manual or bail releases the skater from the stopped state.
    if (mCess != 0 || mManual != 0 || mInBail != 0 ||
        (mPhysicsState != PHYSICS_STOPPED && mPhysicsState != PHYSICS_ON_GROUND))
    {
        if (mPhysicsState == PHYSICS_STOPPED)
        {
            StateTransition(PHYSICS_ON_GROUND, 9642);
        }
        mBrakeMode = BrakeIdle;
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
        StateTransition(PHYSICS_ON_GROUND, 9660);
    }




    /* The brake threshold rises with the slope of the surface underfoot. */
    Angle = (mLastPolyNormal.vy * -ONE) >> 12;
    if (Angle < MinimumUpDot)
    {
        Angle = MinimumUpDot;
    }
    BrakeVal = ONE - Angle;
    BrakeVal = (BrakeVal * (ONE + ONE / 2)) / 208;
    if (BrakeVal < MinimumBrakeSpeed)
    {
        BrakeVal = MinimumBrakeSpeed;
    }

    Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel));

    if (mPhysicsState == PHYSICS_ON_GROUND && DownOnly)
    {
        if (BrakeVal < Speed)
        {
            Angle = mAY >> 4;
            if (mAY > 0)
            {
                mVel.vx -=
                    (((mVel.vx * Angle) / 128)
                     * TimeScale) >> TimeScaleShift;
                mVel.vy -=
                    (((mVel.vy * Angle) / 128)
                     * TimeScale) >> TimeScaleShift;
                mVel.vz -=
                    (((mVel.vz * Angle) / 128)
                     * TimeScale) >> TimeScaleShift;
            }
            else
            {
                mVel.vx -=
                    ((mVel.vx >> 4)
                     * TimeScale) >> TimeScaleShift;
                mVel.vy -=
                    ((mVel.vy >> 4)
                     * TimeScale) >> TimeScaleShift;
                mVel.vz -=
                    ((mVel.vz >> 4)
                     * TimeScale) >> TimeScaleShift;
            }
        }
        else if (BrakeVal <= MinimumBrakeSpeed)
        {
            StateTransition(PHYSICS_STOPPED, 9713);
            mVel.Set(0, 0, 0);
        }
    }

    switch (mBrakeMode)
    {
    case BrakeIdle:
        if (!DownOnly)
        {
            return;
        }
        if (BrakeVal < Speed)
        {
            if (mManIsCrouched == 0 && Speed < SlowBrakeLimit)
            {
                Debug_RunAnim(SlowBrakeAnim, __LINE__);
                mBrakeMode = BrakeSlow;
            }
            else
            {
                Debug_RunAnim(BrakeSlideAnim, __LINE__);
                mBrakeMode = BrakeSliding;
            }
        }
        else
        {
            mBrakeMode = BrakeIdle;
        }
        mKickLockout = BrakeLockoutFrames;


        return;



    case BrakeSliding:
        if (!DownOnly || Speed < BrakeVal + mFrame * ONE)
        {
            mAnimFinished = 0;
            mAnimDir = -1;
            Sint32 temp = mStartFrame;
            mStartFrame = mTargetFrame;
            mTargetFrame = temp;
            mBrakeMode = BrakeReversingSlide;
            if (DownOnly)
            {
                SFX_PlayX(Rnd(128) >= 64 ? SlideSoundA : SlideSoundB,
                          SkaterSoundVolume, 0);







                mDust.Reset(mTerrain, 2);
            }
        }
        mKickLockout = BrakeLockoutFrames;
        return;



    case BrakeSlow:
        if (!DownOnly || Speed < BrakeVal + mFrame * ONE)
        {
            mAnimFinished = 0;
            mAnimDir = -1;
            Sint32 temp = mStartFrame;
            mStartFrame = mTargetFrame;
            mTargetFrame = temp;
            mBrakeMode = BrakeReversingSlow;
            if (DownOnly && mFrame > 4)
            {
                SFX_PlayX(SlowBrakeSound, SkaterSoundVolume, 0);
            }
        }
        mKickLockout = BrakeLockoutFrames;

        return;








    case BrakeReversingSlide:
        if (mAnimFinished != 0)
        {
            if (mManIsCrouched == 0)
                Debug_RunAnim2(CrouchAnim, CrouchLoopStart, 0, __LINE__);
            else
                Debug_RunAnim3(CrouchAnim, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
            mBrakeMode = BrakeWaitForRelease;
        }
        mKickLockout = BrakeLockoutFrames;
        return;


    case BrakeReversingSlow:
        if (mAnimFinished != 0)
        {
            Debug_RunAnim(RollAnim, __LINE__);
            mBrakeMode = BrakeWaitForRelease;
        }
        mKickLockout = BrakeLockoutFrames;
        return;

    case BrakeWaitForRelease:
        if (!DownOnly)
        {
            mBrakeMode = BrakeIdle;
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
        if (((mFlipAngle ^ old) & PhysicsFullTurn) != 0)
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
 * End the game when the skater's play time runs out.  Game mode 2 has no
 * timer; in auto-test the run quits after 100 frames, and a career
 * competition plays its end sound before Game_Over is called.  Only acts while
 * GState is zero.
 */
void CBruce::HandleTimer()
{
    Sint32 game = GGame;
    if (game == 2)
        return;

    Sint32 autotest = GAutoTest;
    Sint32 ticks = autotest ? 100 - XFrames : mPlayTime - XFrames;
    if (ticks >= 0)
        return;

    if (GState != 0)
        return;

    if (autotest != 0)
    {
        EndCode = ENDCODE_PLAYERQUIT;
        return;
    }

    if (game == 1)
    {
        if (Levels[GLevel].isCompetition != 0)
        {
            SFX_PlayX(160, SkaterSoundVolume, 0);
        }
    }

    Game_Over();
}

/**
 * Run one frame of skater physics.  Updates dust, blood and timers, then
 * handles the timer, flips, steering, kicks, jumps, tricks and braking before
 * dispatching the current physics state and bail constraints.  Afterwards
 * resolves collisions with the other player and nearby walls, moves the
 * skater to his new position through collision-safe probes, checks trigger
 * zones, and integrates acceleration into a speed-limited velocity.
 */
void CBruce::DoPhysics()
{
    mDust.Update(this);
    mBlood.Update(this);

    WorldUp.vx = 0;
    WorldUp.vy = -ONE;
    WorldUp.vz = 0;
    mAirGravity.Set(0, mTrickGravity * AirGravityPerPoint, 0);

    /* Three per-frame countdowns; the first clamps below zero, the others below one. */
    if (mWasAir != 0)
    {
        Sint32 t = mWasAir - 5;
        mWasAir = t;
        if (t < 0)
            mWasAir = 0;
    }
    if (mMagicPoints != 0)
    {
        Sint32 t = mMagicPoints - 2;
        mMagicPoints = t;
        if (t < 1)
            mMagicPoints = 0;
    }
    if (mMagicTime != 0)
    {
        Sint32 t = mMagicTime - 2;
        mMagicTime = t;
        if (t < 1)
            mMagicTime = 0;
    }

    /* mJustUp holds the frame on which Up (or the stick pushed up) started
       being held on its own, and is cleared when it is let go. */
    SControl *pad = mPad;
    if ((pad->Up.Pressed != 0 || mAY < -StickDeadZone) &&
        pad->Left.Pressed == 0 && pad->Right.Pressed == 0 &&
        mAX == 0)
    {
        if (mJustUp == 0)
            mJustUp = XFrames;
    }
    else
        mJustUp = 0;

    mLastVel = mVel;
    BaddyCollisionCheck = 1;
    BulletCollisionCheck = 0;

    this->Trick_PlayerInit(0);
    this->HandleTimer();
    this->HandleFlips();
    this->FRUVectorsFromRotMatrix();
    this->HandleSpin();

    if (mPhysicsState != PHYSICS_IN_AIR)
        mIgnoreCar = 0;

    mAcc.vz = 0;
    mAcc.vy = 0;
    mAcc.vx = 0;

    HandleKick();
    HandleJump();

    if (mPhysicsState != PHYSICS_IN_WALLRIDE && mAnimFinished != 0)
    {
        Sint32 animation = mAnim;
        if (animation < 37)
        {
            if (animation >= 35)
            {
                if (mPhysicsState == PHYSICS_ON_GROUND)
                    this->Debug_RunAnim(RollAnim, __LINE__);
                else
                    this->Debug_RunAnim(JumpAirAnim, __LINE__);
            }
        }
    }



    this->HandleTricksNew();

    this->HandleBraking();


    if (mAnimFinished != 0)
    {
        Sint32 animation = mAnim;
        if (animation < 13)
        {
            if (animation >= 11)
            {
                if (mManIsCrouched != 0)

                    Debug_RunAnim3(CrouchAnim, CrouchLoopStart, CrouchLoopEnd, CrouchLoopStart, __LINE__);
                else


                    this->Debug_RunAnim(RollAnim, __LINE__);
            }
        }
    }
















    /* Remember last frame's state, rotation and positions before this frame
       changes them. */
    mOldPhysicsState = mPhysicsState;
    mOldRotationMatrix = mRotationMatrix;
    mOldPos2 = mOldPos;
    mOldPos = mPos;


    this->HandleContinuousSounds();



    // Crouching raises the kick speed limit. Release it gradually when upright.
    if (mManIsCrouched != 0)
    {
        mMaxKickSpeed = PHYSICS_SPEED_LIMIT(this, FastKickSpeedRating);
    }





    else if (mMaxKickSpeed > PHYSICS_SPEED_LIMIT(this, KickSpeedRating))
    {
        --mMaxKickSpeed;
    }

    if (mSpeedBoost != 0)
    {
        Sint32 Speed = FIXED_SQRT(Mips_CVecDotProd(&mVel, &mVel)) >> 12;
        mSpeedBoost = mSpeedBoost - 1;
        mAcc.vx = mAcc.vx + mVel.vx / Speed;
        mAcc.vy = mAcc.vy + mVel.vy / Speed;
        mAcc.vz = mAcc.vz + mVel.vz / Speed;
    }


    /* Make sure there is ground under the skater's current position, falling
       back to his safe position if there is not. */
    UberFrig(this, mPos, "restart at start of main physics loop");

    mSafePos = mPos;




    if (mInBail == 0)
        this->BoardOn();

    if (mPhysicsState != PHYSICS_IN_HANDPLANT)
        this->HandleStickToRail();

    if (mInBail != 0 &&
        mAnim == HeadBailAnim &&
        mFrame == HeadBloodAtFrame[mSkaterType])
    {
        this->BloodSplat(SkaterHeadHook, DefaultBloodSplatLimit);
        mDust.Reset(mTerrain, 1);
    }

    mGrindTime += 1;

    if (mFrozen == 0)
    {
        this->HandlePhysicsStates();

        HandleBailStates();
    }

    if (mPhysicsState != PHYSICS_ON_GROUND)
    {
        mManual = 0;
    }
    else
    {


        if (mManual == 0)
        {
            mManualTime = 0;
            mManualLeanDir = 0;
            mManualLeanAcc = 0;
            mManualLean = 0;
            mManualCheese = 0;
        }
    }

    this->HandlePlayerCollisions();









    if (mPhysicsState == PHYSICS_ON_GROUND || mPhysicsState == PHYSICS_STOPPED)
    {
        Sint32 savedBullet = BulletCollisionCheck;
        Sint32 wallX = mUp.vx;
        BulletCollisionCheck = 1;
        if (wallX != 0 || mUp.vz != 0)
        {
            SLineInfo line_info;


            line_info.StartCoords.vx = mPos.vx;
            line_info.StartCoords.vy = mPos.vy;
            line_info.StartCoords.vz = mPos.vz;
            line_info.EndCoords.vx = line_info.StartCoords.vx

                                   + wallX * 60;
            line_info.EndCoords.vy = line_info.StartCoords.vy
                                   + mUp.vy * 60;
            line_info.EndCoords.vz = line_info.StartCoords.vz
                                   + mUp.vz * 60;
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




                this->RotMatrixFromFRUVectors();
                this->ReflectHeadingVelocityInPlane(
                    line_info.Normal, 512);

                mSameNormal = 0;
            }
        }







        Sint32 lean = mAnimLeanAngle;
        if (lean != 0)
        {

            Sint32 animation = mAnim;
            Sint32 MaxFrame = 0;
            if (animation > 5)
            {
                if (animation >= 8)
                {
                    if (animation < 11)
                    {
                        if (animation > 8)
                        {
                            MaxFrame = 12;
                            if (lean < 0)
                                MaxFrame = -12;
                        }
                    }
                }
                else
                {
                    MaxFrame = 22;
                    if (lean < 0)
                        MaxFrame = -22;
                }
            }
            if (MaxFrame != 0)
            {
                Sint32 reach = -((mFrame * 90) / MaxFrame);
                SLineInfo line_info;
                line_info.StartCoords.vx =
                    mPos.vx + mUp.vx * 100;
                line_info.StartCoords.vy =
                    mPos.vy + mUp.vy * 100;
                line_info.StartCoords.vz =
                    mPos.vz + mUp.vz * 100;
                line_info.EndCoords = line_info.StartCoords;
                line_info.EndCoords.vx += mRight.vx * reach;
                line_info.EndCoords.vy += mRight.vy * reach;
                line_info.EndCoords.vz += mRight.vz * reach;
                M3dColij_InitLineInfo(&line_info);
                M3dZone_LineToItemNotSCached(&line_info, 1);

                if (line_info.pItem != 0)
                {
                    Sint32 hit = line_info.Distance;
                    Sint32 frame = (hit * MaxFrame) / 90;
                    mFrame = PhysicsAbsolute(frame);
                    if (hit < 60)
                    {
                        mPos.vx += line_info.Normal.vx * 2;
                        mPos.vy += line_info.Normal.vy * 2;
                        mPos.vz += line_info.Normal.vz * 2;
                    }
                }
            }
        }
        BulletCollisionCheck = savedBullet;
    }

    if (mOnRail == 0)
    {
        Sint32 x = mPos.vx;
        Sint32 y = mPos.vy;
        Sint32 z = mPos.vz;
        mPos = mOldPos;
        this->MoveOriginTo(x, y, z);
    }

    this->CheckForTriggers();

    Sint32 PhysicsState = mPhysicsState;
    if (PhysicsState < PHYSICS_ON_RAIL)
    {
        if (PhysicsState > PHYSICS_ON_GROUND)
        {
            if (mAirTime == 0)
                mAirTime = XFrames;
        }
        else
        {
            mAirTime = 0;
            mTrickGravity = DefaultTrickGravity;
        }
    }
    else
    {
        mAirTime = 0;
        mTrickGravity = DefaultTrickGravity;
    }

    if (mFrozen == 0)
    {
        mVel +=
            ((mAcc * TimeScale) >> TimeScaleShift);
        this->LimitFinalSpeed();
    }
    else
    {
        mAcc.vz = 0;
        mAcc.vy = 0;
        mAcc.vx = 0;
    }
}

// Static initialisation of this file's globals, such as WorldGravity.
