// CAMERA.cpp -- The gameplay follow camera: tracking the skater, avoiding
// walls, shaking, zoom, the competition intro and the debug tweak menu.

#include "TYPES.h"
#include "globals.h"
#include "CAMERA.h"
#include "RANDOMPARAMS.h"
#include "CAMERASELECTION.h"
#include "CAMERATUNING.h"
#include "BODYLISTS.h"
#include "GLEVEL.h"
#include "EPHYSICSSTATE.h"
#include "EDITORGLOBAL.h"
#include "MAIN.h"
#include "STATS.h"
#include "BADDY.h"
#include "FRONT.h"
#include "COMPETITION.h"
#include "CCOMPETITION.h"
#include "PHYSICS.h"
#include "M3DZONE.h"

#include <STDDEF.H>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include "M3DCOLIJ.h"

#include "PAD.h"
#include "CBRUCE.h"
#include "CCAMERA.h"

#include "OB.h"
#include "MIPS.h"
#include "UTILS.h"
#include "FONT.h"
#include <LIBGPU.H>

#include "SVIEWPORT.h"
#include "VIDEO.h"
#include "SCAMERA.h"
#include "CAMERAAPI.h"
#include "CVECTOROPS.h"
#include "CAMERALIST.h"
#include <STDIO.H>
#include "M3DMATHS.h"
#include "FIXEDVECTORLENGTH.h"
#include "RCOSSIN.h"
#include "QUAT_API.h"

/** Entries of Presets. */
enum { PRESET_VERY_FAR, PRESET_FAR, PRESET_DEFAULT, PRESET_CLOSE, PRESET_HEADSHOT, NUM_PRESETS };

/** Rear steering uses this fixed angle even when the probe setting changes. */
enum { DefaultRearAngle = 1384 };

/** Frames that the competition intro and the move after a death take. */
static const Uint32 COMPINTRO_TIME = 130;
static const Uint32 DEATHCAM_TIME = 30;

/** The intro runs this many times as fast after X was pressed. */
enum { IntroFastStep = 6 };

/** Before a camera starts it is updated this often, behind a skater of this speed. */
enum { SettleUpdates = 10, SettleSpeed = 20 };

/** The camera's speed history holds no faster speed, in units a frame. */
enum { MaxSpeedSample = 100 };

/** Until this frame of a new camera it looks where the skater faces. */
enum { FacingStartFrames = 12 };

/** Until this frame of a new camera it follows a jump as fast as other moves. */
enum { JumpFollowFrames = 18 };

/** Units that the tripod moves in a frame, below which the direction of travel says nothing. */
enum { MinimumTravel = 5 };

/**
 * For the speed in miles per hour from the units moved in one frame, which lasts
 * two of the 60 vertical blanks in a second. A mile really has 5,280 feet.
 */
enum { UnitsPerFoot = 34, SecondsPerHour = 3600, FeetPerMile = 5278 };

/** Frames in a pool after which the camera looks straight down, and the pitch that it adds then. */
enum { PoolTurnDelay = 4, PoolPitch = -450 };

/** Pitch that a jump adds. */
enum { JumpPitch = 200 };

/**
 * Frames that the camera stays loose after a jump that sticks to the surface. Its share
 * of the turn starts low and grows with every frame, up to FollowBlend.
 */
enum { LOOSECAM_TIME = 20, LOOSECAM_BLEND_START = 51, LOOSECAM_BLEND_STEP = 13 };

/** A skater is upside down when mUp.vy is above this; up is negative. */
enum { HeadDownLimit = 100 };

/** The frames after a pool in which the camera turns faster. */
enum { PoolBlendStart = 2, PoolBlendEnd = 20 };

/**
 * A big air moves the camera for a number of frames, by the square of the
 * frame times the speed: down by the drop at the greatest speed, and nearer.
 */
enum { BigAirMoveFrames = 7, MaximumBigAirMph = 30, BigAirDrop = 8000, BigAirPull = 600 };

/** CCamera::mDownDist when nothing is below the camera. */
enum { NothingBelow = -1 };

/** Steps of the camera tweak, with Select held for the larger one, and of its turn. */
enum { TweakStep = 8, TweakLargeStep = 32, TweakTurnStep = 10 };

/** Below this speed the camera can settle on a fixed orientation. */
enum { StoppedSpeedLimit = 4 };

/** CItem::mType of a camera. */
enum { CAMERA = 99 };

/** Frames since the skater left a pool, when it has not been in one. */
enum { NotInPoolFrames = 1000 };

/**
 * Beyond this alignment with the vertical, the world up axis cannot give a
 * fixed camera its side axis.
 */
enum { SteepViewDot = 4064 };

/**
 * Alignment of the skater's up axis with the world's below which the ground is
 * steep enough for a pool, and of its travel with its own up axis above which the
 * direction of travel is not followed.
 */
enum { PoolDotLimit = 3572, FrontDotLimit = 2000 };

/** Shares of the remaining turn that the camera makes in one frame, in 4096ths. */
enum {
    /** For a skater who moves, or who jumped soon after the camera started. */
    FollowBlend = 311,
    /** For a skater who hardly moves, or is in the air. */
    SettledBlend = 151,
    /** During a big air. */
    BigAirBlend = 222,
    /** Upside down in the air, just out of a pool, or at rest in the clear. */
    FastBlend = 711,
    /** Without a skater to follow. */
    TripodBlend = 2047
};

/** Trailing-camera distance, pitch and height offset. */
Sint32 camDist = 658;
Sint32 camPitch = 54;
Sint32 camYOffset = -220;

/*
 * Timed changes of the camera's distances, angle and offsets.  Nothing uses
 * them.
 */
static Sint32 camXZDistDelta;
static Sint32 camXZDistDeltaTimer = 0;
static Sint32 camYDist = -212;
static Sint32 camYDistDelta;
static Sint32 camYDistDeltaTimer = 0;
static Sint32 camAngleDelta;
static Sint32 camAngleDeltaTimer;
static Sint32 camAngleTarget;
static Sint32 camXOffset = 0;
static Sint32 camXOffsetDelta;
static Sint32 camXOffsetDeltaTimer = 0;
static Sint32 camYOffsetDelta;
static Sint32 camYOffsetDeltaTimer = 0;
static Sint32 camZOffset = 0;
static Sint32 camZOffsetDelta;
static Sint32 camZOffsetDeltaTimer = 0;

/** Nonzero while the game is frozen to adjust the camera with the pads. */
static Sint32 Mick_CameraTweak = 0;

/** Entry of Presets that the camera uses. */
Sint32 Camera_Preset = PRESET_DEFAULT;

/** Camera positions and focus points of other camera modes. Nothing uses them. */
static CVector LoosePosition(0, -400 * ONE, 0);
static CVector LooseFocus(0, -100 * ONE, 0);
static CVector StartPosition(0, -160 * ONE, -950 * ONE);
static CVector StartFocus(0, -100 * ONE, 0);
static CVector NormalPosition(0, -150 * ONE, 650 * ONE);
static CVector NormalFocus(0, -100 * ONE, 0);
static CVector FarPosition(0, -1100 * ONE, 1300 * ONE);
static CVector FarFocus(0, -100 * ONE, -800 * ONE);
static CVector OverheadPosition(0, -2250 * ONE, 400 * ONE);
static CVector OverheadFocus(0, -100 * ONE, -300 * ONE);
static CVector FlyFocus(0, 100 * ONE, -28000 * ONE);
static CVector DemoFocus(0, -100 * ONE, 0);
/** Angles that a shake turns the camera by at first, what they lose in a frame, and their speed. */
static CSVector BigShakeAmp(25, 0, 50);
static CSVector MediumShakeAmp(0, 0, 30);
static CSVector SmallShakeAmp(0, 0, 25);
static CFriction LandShakeDecay(3, 0, 3);
static CSVector LandShakeSpeed(600, 0, 600);
/** Nothing uses this position. */
static CVector UpDownPosition(0, -110 * ONE, 0);

/** Camera presets and their display names. */
SPresetCamera Presets[NUM_PRESETS] = {
    {-2000, 654, 6786, "Very Far"},
    {-268, 0, 946, "Far"},
    {-140, 118, 386, "Default"},
    {-60, 80, 202, "Close"},
    {-124, 0, 0, "Headshot"},
};

/** Nothing uses these quaternions. */
CQuat testquat;
CQuat testquat2;
CQuat testquat3;

/** Render-camera storage shared by gameplay and rendering code. */
SCamera MikeCamera[2] = {};

/** Scratch basis matrix converted into the camera's orientation quaternion. */
MATRIX tm = {};

/** State of the camera's random number generator. */
static Sint32 RandSeed;
static Sint32 RandA;
static Sint32 RandB;

/**
 * Pitch, distance and offset that the camera uses in this frame. A big air changes
 * the offset. After them come the number of cameras, their list, and the render camera
 * of the player who is dealt with.
 */
Sint32 Camera_CamPitch = 54;
Sint32 Camera_CamDist = 850;
CVector Camera_CamOffset;
Sint32 NumCameras = 0;
CBody *CameraList = 0;
Uint32 Camera_CurrentMikeCamera = 0;

// Functions

/**
 * Seeds the random number generator and resets its two mixing terms to
 * their starting constants.
 *
 * @param a Initial seed.
 */
void Camera_InitialRand(Sint32 a)
{
    RandSeed = a;
    RandA = RandInitialMultiplier;
    RandB = RandInitialIncrement;
}

/**
 * Advance the camera's own generator and scale its low 16 bits to the range.
 *
 * @param n  Exclusive upper bound.
 * @return A pseudo-random value from 0 to n - 1.
 */
Sint32 Camera_Rnd(Sint32 n)
{
    RandSeed = RandSeed * RandA + RandB;
    RandA = (RandA ^ RandSeed) + (RandSeed >> 4);
    RandB -= RandIncrementStep;
    RandB += RandSeed >> 3;
    return ((RandSeed & RandSampleMask) * n) >> RandSampleBits;
}

/** The skater that a camera follows. A camera keeps it as a plain body. */
#define CAMERA_SKATER(tripod) ((CBruce *)(tripod))

/**
 * Make a camera that follows a skater, with the default preset.
 *
 * @param tripod Skater that the camera follows and looks at.
 * @param mike_index Render camera to use. The pad of the skater decides instead when it
 *                   is one of the two pads.
 */
CCamera::CCamera(CBody *tripod, Uint16 mike_index)
    : mMikeIndex(mike_index),
      mTripod(tripod),
      mCalcTripod(true),
      new_focus(false),
      mFocus(tripod),
      mCalcFocus(true),
      mZoom(12),
      mHangtime(false),
      mOnRail(false),
      mPitchDamper(0),
      mTripodPosYDamper(0),
      mCollisionRayLR(-1),
      mCollisionRayBack(-1),
      mCollisionAngLR(EighthTurn),
      mCollisionAngBack(784),
      mCollisionBack(DefaultRearAngle),
      mCameraMode(CAMERAMODE_NORMAL),
      mCameraModeIncDir(ASCENDING),
      mBossCamSpinRate(15),
      mTimer(0),
      testQuat(&mTimer),
      mColCheckIndex(0),
      mColCheckCycleCounter(0),
      mDownDist(0),
      mSpeedUpIntro(false),
      mStoppedExtraYRot(0),
      loose_cam_timer(0)
{
    real_cam_offset.vx = 0;
    real_cam_offset.vy = 0;
    real_cam_offset.vz = 0;

    // The pad of the skater decides which player's camera this is.
    if (CAMERA_SKATER(mTripod)->mPad == &Pad[0])
    {
        mMikeIndex = 0;
    }
    else if (CAMERA_SKATER(mTripod)->mPad == &Pad[1])
    {
        mMikeIndex = 1;
    }
    else
    {
        printf("camera can't find pad number!, CCamera constructor\n");
    }

    vFront = CVector(0, 0, ONE);

    big_air = false;
    in_pool_timer = NotInPoolFrames;
    extra_YRot = 0;
    mTripodPos = mTripod->mPos;
    mTripodTime = 0;
    mFocusPos = mFocus->mPos;
    mFocusTime = 0;
    mType = CAMERA;

    Camera_Preset = PRESET_DEFAULT;
    camDist = Presets[Camera_Preset].Dist;
    camPitch = Presets[Camera_Preset].Pitch;
    camYOffset = Presets[Camera_Preset].YOffset;
    mFlags = ITEMFLAGS_INACTIVE;

    LoadIntoMikeCamera();

    AttachTo(&CameraList);

    NumCameras++;
    mRMinor = 0;
    mCBodyFlags &= ~CBODY_RADIALSUSPENSION;
}

/**
 * Detach this camera from the camera list and release its slot.
 */
CCamera::~CCamera()
{
    DeleteFrom(&CameraList);
    NumCameras--;
}

/**
 * Sets the camera's side collision ray setting; while it is nonzero the
 * camera probes to its left and right for walls.  Level trigger commands
 * call this.
 *
 * @param r  Side collision ray setting; zero turns the side probes off.
 */
void CCamera::SetCollisionRayLR(Sint32 r)
{
    mCollisionRayLR = r;
}

/**
 * Stores the camera's rear collision ray setting, which nothing reads.  Level
 * trigger commands call this.
 *
 * @param r  Rear collision ray setting.
 */
void CCamera::SetCollisionRayBack(Sint32 r)
{
    mCollisionRayBack = r;
}

/**
 * Sets the angle that scales how far the camera turns away from a wall hit
 * by a side collision ray.  Level trigger commands call this.
 *
 * @param a Left/right collision response angle.
 */
void CCamera::SetCollisionAngLR(Sint16 a)
{
    mCollisionAngLR = a;
}

/**
 * Stores the camera's rear collision response angle, which nothing reads.  Level
 * trigger commands call this.
 *
 * @param a Rear collision response angle.
 */
void CCamera::SetCollisionAngBack(Sint16 a)
{
    mCollisionAngBack = a;
}

/**
 * Tells every body in a list about a camera shake by setting INPUT_CAMERASHAKE
 * on each one. The position and magnitude are not examined.
 *
 * @param pos Position of the shake; not read.
 * @param pOb First body in the list.
 * @param ShakeMagnitude Shake magnitude; not read.
 */
static void SendShake(const CVector &pos, CBody *pOb, EShakeType ShakeMagnitude)
{
    while (pOb)
    {
        pOb->mInputFlags |= CBody::INPUT_CAMERASHAKE;
        pOb = (CBody *)pOb->mNextItem;
    }
}

/**
 * Start a landing shake and notify both object lists. Unrecognized
 * magnitudes leave the camera unchanged and still reach both lists.
 *
 * @param pos  World-space source of the shake.
 * @param ShakeMagnitude Requested camera-shake envelope.
 */
void CCamera::Shake(const CVector &pos, EShakeType ShakeMagnitude)
{
    switch (ShakeMagnitude)
    {
    case CAMERASHAKE_BIG:
        mShakeAmplitude = BigShakeAmp;
        mShakeDecay = LandShakeDecay;
        mShakeSpeed = LandShakeSpeed;
        break;
    case CAMERASHAKE_MEDIUM:
        mShakeAmplitude = MediumShakeAmp;
        mShakeDecay = LandShakeDecay;
        mShakeSpeed = LandShakeSpeed;
        break;
    case CAMERASHAKE_SMALL:
        mShakeAmplitude = SmallShakeAmp;
        mShakeDecay = LandShakeDecay;
        mShakeSpeed = LandShakeSpeed;
        break;
    }

    SendShake(pos, BaddyList, ShakeMagnitude);
    SendShake(pos, EnvironmentalObjectList, ShakeMagnitude);
}

/**
 * Selects a complex camera mode; not implemented, so this does nothing.
 *
 * @param mode Requested complex camera mode.
 */
void CCamera::SetComplexMode(Uint16 mode)
{
}

/**
 * Copies this camera's view into the current render camera slot
 * (MikeCamera[Camera_CurrentMikeCamera]).  While the followed skater is
 * wallriding, the position is held at the last offset from the tripod and
 * the last orientation is reused; otherwise the camera's position plus its
 * rotated camera offset is used, and the resulting offset from the tripod
 * and the orientation are remembered.  The focus point (focus position plus
 * Camera_CamOffset) and the transform matrix built from the orientation and
 * position are written as well.
 */
void CCamera::LoadIntoMikeCamera()
{
    // Not used.
    VECTOR v;

    if (CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_IN_WALLRIDE)
    {
        MikeCamera[Camera_CurrentMikeCamera].Position.vx = (mTripodPos.vx + old_offset.vx) >> FRACBITS;
        MikeCamera[Camera_CurrentMikeCamera].Position.vy = (mTripodPos.vy + old_offset.vy) >> FRACBITS;
        MikeCamera[Camera_CurrentMikeCamera].Position.vz = (mTripodPos.vz + old_offset.vz) >> FRACBITS;

        mO = old_orientation;
    }
    else
    {
        MikeCamera[Camera_CurrentMikeCamera].Position.vx = (mPos.vx + real_cam_offset.vx) >> FRACBITS;
        MikeCamera[Camera_CurrentMikeCamera].Position.vy = (mPos.vy + real_cam_offset.vy) >> FRACBITS;
        MikeCamera[Camera_CurrentMikeCamera].Position.vz = (mPos.vz + real_cam_offset.vz) >> FRACBITS;

        old_orientation = mO;
        old_offset.vx = (MikeCamera[Camera_CurrentMikeCamera].Position.vx << FRACBITS) - mTripodPos.vx;
        old_offset.vy = (MikeCamera[Camera_CurrentMikeCamera].Position.vy << FRACBITS) - mTripodPos.vy;
        old_offset.vz = (MikeCamera[Camera_CurrentMikeCamera].Position.vz << FRACBITS) - mTripodPos.vz;
    }

    MikeCamera[Camera_CurrentMikeCamera].Focus.vx = (mFocusPos.vx + Camera_CamOffset.vx) >> FRACBITS;
    MikeCamera[Camera_CurrentMikeCamera].Focus.vy = (mFocusPos.vy + Camera_CamOffset.vy) >> FRACBITS;
    MikeCamera[Camera_CurrentMikeCamera].Focus.vz = (mFocusPos.vz + Camera_CamOffset.vz) >> FRACBITS;

    QToM(mO, MikeCamera[Camera_CurrentMikeCamera].Transform);
    TransMatrix(&MikeCamera[Camera_CurrentMikeCamera].Transform, &MikeCamera[Camera_CurrentMikeCamera].Position);
}

/**
 * Turns the camera at once to where the skater faces and forgets the earlier
 * directions. The orientation is also kept as the one to rest at.
 */
void CCamera::ResetOrientation()
{
    VECTOR vtemp1;
    VECTOR vtemp2;
    CBruce *pBruce = CAMERA_SKATER(mTripod);

    vtemp1.vx = 0;
    vtemp1.vy = 0;
    vtemp1.vz = -ONE;
    ApplyMatrixLV(&pBruce->mRotationMatrix, &vtemp1, &vtemp2);

    vFront.vx = vtemp2.vx;
    vFront.vy = vtemp2.vy;
    vFront.vz = vtemp2.vz;

    mOldVFront = vFront << FRACBITS;
    mVFront = mOldVFront;

    mTripodPos = mTripod->mPos;
    mOldTripodPos = mTripodPos;

    Camera_CurrentMikeCamera = mMikeIndex;

    CM_Normal();

    mStoppedO = mPrevO = mO = mDesiredO;
    mStoppedOValid = true;
    mStoppedOValidSafe = false;

    LoadIntoMikeCamera();
}

/**
 * Aim the left probe two camera distances along the negative local X axis. That this was a
 * macro, and its name, are a best guess.
 */
#define CAMERA_SET_LEFT_RAY(vector, distance) \
    do                                        \
    {                                         \
        (vector).vx = -2 * (distance) * ONE;  \
        (vector).vy = (vector).vz = 0;        \
    } while (0)

/**
 * Look for walls and the ground around the camera with rays, and turn the desired
 * orientation away from what is near. One of the left, right and downward rays is cast
 * in each frame, and those behind the skater in every frame. While the skater stands
 * still, the camera rests at the orientation it had when he stopped. The cheat for
 * 30 frames a second turns all of it off.
 */
void CCamera::ReactToCollision()
{
    enum { DownClearance = 120 };
    enum { DownProbeLength = 3000 * ONE };
    enum { RearSpread = 100 * ONE };
    // The obstructed part of a ray is squared. A hit right at its start gives
    // 512 angle units on the down ray and 256 on the velocity ray.
    enum { DownAngleShift = 15, VelocityAngleShift = 16 };
    // Turns for nothing below in a jump, and for something close off the ground.
    enum { AirborneDownAngle = 512, InvisibleDownAngle = 300 };
    enum { CollisionStartTick = 13, StoppedDotLimit = 1900 };
    // Share of the way to the desired orientation, in 4096ths, that the resting one gets
    // when the skater stops, and in each frame with no wall near.
    enum { InitialStoppedBlend = 1536, ClearViewStoppedBlend = 1511 };

    SLineInfo line_info;
    MATRIX m;
    VECTOR vLeft;
    VECTOR vRight;
    VECTOR vBack;
    VECTOR vTemp;
    CVector vVel;
    CVector vStick;
    CVector vColCheck;
    VECTOR vOffset;

    if (GamePaused != 0)
    {
        return;
    }
    if (GameFrozen != 0)
    {
        return;
    }
    if (mTimer < CollisionStartTick)
    {
        return;
    }
    if (Cheat_30 != 0)
    {
        return;
    }

    QToM(mDesiredO, m);

    ++mColCheckIndex;
    if (mColCheckIndex > COLCHECK_DOWN)
    {
        mColCheckIndex = COLCHECK_LEFT;
        ++mColCheckCycleCounter;
    }

    if (mColCheckIndex == COLCHECK_DOWN)
    {
        SavePrevColCheck(COLCHECK_DOWN);
        COPYVEC(line_info.StartCoords, mPos);
        COPYVEC(line_info.EndCoords, line_info.StartCoords);
        line_info.EndCoords.vy += DownProbeLength;
        M3dColij_InitLineInfo(&line_info);
        line_info.RecordTriggerZoneHits = 0;
        M3dZone_LineToItem(&line_info, 1);

        if (line_info.pItem != 0)
        {
            mDownDist = line_info.Distance;
            if (line_info.Distance < DownClearance)
            {
                Sint32 ratio = (DownClearance - line_info.Distance) * ONE / DownClearance;
                Sint32 ang = (ratio * ratio) >> DownAngleShift;
                mColAngBuffer[COLCHECK_DOWN] = ang;
            }
            else
            {
                mColAngBuffer[COLCHECK_DOWN] = 0;
            }
        }
        else
        {
            if (CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_IN_AIR)
            {
                mColAngBuffer[COLCHECK_DOWN] = AirborneDownAngle;
            }
            else
            {
                mColAngBuffer[COLCHECK_DOWN] = mPrevColAngBuffer[COLCHECK_DOWN];
            }
            mDownDist = NothingBelow;
        }

        if (CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_ON_INVISIBLE)
        {
            setVector(&vTemp, 0, 2 * Camera_CamDist * ONE, 0);
            ApplyMatrixLV(&m, &vTemp, &vBack);

            line_info.StartCoords.vx = mPos.vx;
            line_info.StartCoords.vy = mPos.vy;
            line_info.StartCoords.vz = mPos.vz;
            line_info.EndCoords.vx = mPos.vx + vBack.vx;
            line_info.EndCoords.vy = mPos.vy + vBack.vy;
            line_info.EndCoords.vz = mPos.vz + vBack.vz;
            M3dColij_InitLineInfo(&line_info);
            line_info.RecordTriggerZoneHits = 0;
            CameraCollisionCheck = 1;
            M3dZone_LineToItem(&line_info, 1);
            CameraCollisionCheck = 0;
            mColAngBuffer[COLCHECK_DOWN] = 0;

            if (line_info.pItem != 0)
            {
                if (line_info.Length == 0)
                {
                    line_info.Length = 1;
                }
                Sint32 ratio = (line_info.Length - line_info.Distance) * ONE / line_info.Length;
                ratio = (ratio * ratio) >> FRACBITS;
                Sint32 ang = InvisibleDownAngle;
                ang *= ratio;
                ang >>= FRACBITS;
                mColAngBuffer[COLCHECK_DOWN] += ang;
                mDownDist = line_info.Distance;
            }
            else
            {
                mDownDist = Camera_CamDist;
            }
        }
    }

    CAMERA_SET_LEFT_RAY(vTemp, Camera_CamDist);
    ApplyMatrixLV(&m, &vTemp, &vLeft);
    vRight.vx = -vLeft.vx;
    vRight.vy = -vLeft.vy;
    vRight.vz = -vLeft.vz;

    // Odd cycles cast from the camera. Even cycles cast from the tripod
    // toward the midpoint between the two positions plus the side offset.
    if (mCollisionRayLR != 0)
    {
        if (mColCheckIndex == COLCHECK_LEFT)
        {
            SavePrevColCheck(COLCHECK_LEFT);
            if ((mColCheckCycleCounter & 1) != 0)
            {
                line_info.StartCoords.vx = mPos.vx;
                line_info.StartCoords.vy = mPos.vy;
                line_info.StartCoords.vz = mPos.vz;
                line_info.EndCoords.vx = mPos.vx + vLeft.vx;
                line_info.EndCoords.vy = mPos.vy + vLeft.vy;
                line_info.EndCoords.vz = mPos.vz + vLeft.vz;
            }
            else
            {
                line_info.StartCoords.vx = mTripodPos.vx;
                line_info.StartCoords.vy = mTripodPos.vy;
                line_info.StartCoords.vz = mTripodPos.vz;
                line_info.EndCoords.vx = ((mPos.vx + mTripodPos.vx) >> 1) + vLeft.vx;
                line_info.EndCoords.vy = ((mPos.vy + mTripodPos.vy) >> 1) + vLeft.vy;
                line_info.EndCoords.vz = ((mPos.vz + mTripodPos.vz) >> 1) + vLeft.vz;
            }
            M3dColij_InitLineInfo(&line_info);
            line_info.RecordTriggerZoneHits = 0;
            CameraCollisionCheck = 1;
            M3dZone_LineToItem(&line_info, 1);
            CameraCollisionCheck = 0;
            mColAngBuffer[COLCHECK_LEFT] = 0;
            if (line_info.pItem != 0)
            {
                if (line_info.Length == 0)
                {
                    line_info.Length = 1;
                }
                Sint32 ratio = (line_info.Length - line_info.Distance) * ONE / line_info.Length;
                ratio = (ratio * ratio) >> FRACBITS;
                Sint32 ang = mCollisionAngLR;
                ang *= ratio;
                ang >>= FRACBITS;
                mColAngBuffer[COLCHECK_LEFT] = ang;
            }
        }

        if (mColCheckIndex == COLCHECK_RIGHT)
        {
            SavePrevColCheck(COLCHECK_RIGHT);
            if ((mColCheckCycleCounter & 1) != 0)
            {
                line_info.StartCoords.vx = mPos.vx;
                line_info.StartCoords.vy = mPos.vy;
                line_info.StartCoords.vz = mPos.vz;
                line_info.EndCoords.vx = mPos.vx + vRight.vx;
                line_info.EndCoords.vy = mPos.vy + vRight.vy;
                line_info.EndCoords.vz = mPos.vz + vRight.vz;
            }
            else
            {
                line_info.StartCoords.vx = mTripodPos.vx;
                line_info.StartCoords.vy = mTripodPos.vy;
                line_info.StartCoords.vz = mTripodPos.vz;
                line_info.EndCoords.vx = ((mPos.vx + mTripodPos.vx) >> 1) + vRight.vx;
                line_info.EndCoords.vy = ((mPos.vy + mTripodPos.vy) >> 1) + vRight.vy;
                line_info.EndCoords.vz = ((mPos.vz + mTripodPos.vz) >> 1) + vRight.vz;
            }
            M3dColij_InitLineInfo(&line_info);
            line_info.RecordTriggerZoneHits = 0;
            CameraCollisionCheck = 1;
            M3dZone_LineToItem(&line_info, 1);
            CameraCollisionCheck = 0;
            mColAngBuffer[COLCHECK_RIGHT] = 0;
            if (line_info.pItem != 0)
            {
                if (line_info.Length == 0)
                {
                    line_info.Length = 1;
                }
                Sint32 ratio = (line_info.Length - line_info.Distance) * ONE / line_info.Length;
                ratio = (ratio * ratio) >> FRACBITS;
                Sint32 ang = mCollisionAngLR;
                ang *= ratio;
                ang >>= FRACBITS;
                mColAngBuffer[COLCHECK_RIGHT] = -ang;
            }
        }
    }

    // Cross the two rear probes behind the tripod. Each starts half a
    // spread to one side and ends a full spread on the other side.
    setVector(&vTemp, 0, 0, -(Camera_CamDist * ONE));
    ApplyMatrixLV(&m, &vTemp, &vBack);
    setVector(&vTemp, RearSpread, 0, 0);
    ApplyMatrixLV(&m, &vTemp, &vOffset);

    if (big_air_timer < 1)
    {
        if (CAMERA_SKATER(mTripod)->mPhysicsState != PHYSICS_ON_INVISIBLE && mCollisionBack != 0)
        {
            Uint32 ratioL;
            Uint32 ratioR = 0;
            Sint32 ang;
            SavePrevColCheck(COLCHECK_BACK);

            line_info.StartCoords.vx = mTripodPos.vx + (vOffset.vx >> 1);
            line_info.StartCoords.vy = mTripodPos.vy + (vOffset.vy >> 1);
            line_info.StartCoords.vz = mTripodPos.vz + (vOffset.vz >> 1);
            line_info.EndCoords.vx = mTripodPos.vx - vOffset.vx + 2 * vBack.vx;
            line_info.EndCoords.vy = mTripodPos.vy - vOffset.vy + 2 * vBack.vy;
            line_info.EndCoords.vz = mTripodPos.vz - vOffset.vz + 2 * vBack.vz;
            M3dColij_InitLineInfo(&line_info);
            line_info.RecordTriggerZoneHits = 0;
            CameraCollisionCheck = 1;
            M3dZone_LineToItem(&line_info, 1);
            CameraCollisionCheck = 0;

            ratioL = 0;
            if (line_info.pItem != 0)
            {
                if (line_info.Length == 0)
                {
                    line_info.Length = 1;
                }
                ratioL = (line_info.Length - line_info.Distance) * ONE / line_info.Length;
                ratioL *= ratioL;
                ratioL >>= FRACBITS;
            }

            line_info.StartCoords.vx = mTripodPos.vx - (vOffset.vx >> 1);
            line_info.StartCoords.vy = mTripodPos.vy - (vOffset.vy >> 1);
            line_info.StartCoords.vz = mTripodPos.vz - (vOffset.vz >> 1);
            line_info.EndCoords.vx = mTripodPos.vx + vOffset.vx + 2 * vBack.vx;
            line_info.EndCoords.vy = mTripodPos.vy + vOffset.vy + 2 * vBack.vy;
            line_info.EndCoords.vz = mTripodPos.vz + vOffset.vz + 2 * vBack.vz;
            M3dColij_InitLineInfo(&line_info);
            line_info.RecordTriggerZoneHits = 0;
            CameraCollisionCheck = 1;
            M3dZone_LineToItem(&line_info, 1);
            CameraCollisionCheck = 0;

            if (line_info.pItem != 0)
            {
                if (line_info.Length == 0)
                {
                    line_info.Length = 1;
                }
                ratioR = (line_info.Length - line_info.Distance) * ONE / line_info.Length;
                ratioR *= ratioR;
                ratioR >>= FRACBITS;
            }

            ang = DefaultRearAngle;
            if (CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_ON_RAIL)
            {
                ratioR = 0;
                ratioL = 0;
            }
            mColAngBuffer[COLCHECK_BACK] = 0;
            // The side rays decide the direction: away from the side with the nearer
            // wall, by what the rear ray of that side hit. If only the other rear ray
            // hit something, the camera does not turn. The averages round down, so
            // of two walls equally near the right one can count as the nearer.
            if (ratioR != 0 || ratioL != 0)
            {
                if (GetAvgColAng(COLCHECK_RIGHT) != 0 && GetAvgColAng(COLCHECK_LEFT) < -GetAvgColAng(COLCHECK_RIGHT))
                {
                    ang *= ratioR;
                    ang >>= FRACBITS;
                    mColAngBuffer[COLCHECK_BACK] = -ang;
                }
                if (GetAvgColAng(COLCHECK_LEFT) != 0 && GetAvgColAng(COLCHECK_LEFT) > -GetAvgColAng(COLCHECK_RIGHT))
                {
                    ang *= ratioL;
                    ang >>= FRACBITS;
                    mColAngBuffer[COLCHECK_BACK] = ang;
                }
            }
            else
            {
                mColAngBuffer[COLCHECK_BACK] = 0;
            }
        }
    }

    if (big_air_timer > 0 || CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_ON_INVISIBLE)
    {
        mColAngBuffer[COLCHECK_BACK] = 0;
        mPrevColAngBuffer[COLCHECK_BACK] = 0;
    }

    Utils_CalcUnit(vVel, mVel);
    // Never true: the cycle of the rays leaves this one out.
    if (mColCheckIndex == COLCHECK_VARI)
    {
        SavePrevColCheck(COLCHECK_VARI);
        vVel *= Camera_CamDist;
        line_info.EndCoords.vx = mPos.vx + vVel.vx;
        line_info.EndCoords.vy = mPos.vy + vVel.vy;
        line_info.EndCoords.vz = mPos.vz + vVel.vz;
        line_info.StartCoords.vx = mPos.vx;
        line_info.StartCoords.vy = mPos.vy;
        line_info.StartCoords.vz = mPos.vz;
        M3dColij_InitLineInfo(&line_info);
        line_info.RecordTriggerZoneHits = 0;
        CameraCollisionCheck = 1;
        M3dZone_LineToItem(&line_info, 1);
        CameraCollisionCheck = 0;

        Utils_CalcUnit(vVel, mVel);
        Utils_CalcUnit(vStick, mTripod->mPos - mPos);
        mColAngBuffer[COLCHECK_VARI] = 0;
        if (line_info.pItem != 0)
        {
            if (line_info.Length == 0)
            {
                line_info.Length = 1;
            }
            Sint32 ratio = (line_info.Length - line_info.Distance) * ONE / line_info.Length;
            ratio *= ratio;
            Sint32 ang = ratio >> VelocityAngleShift;
            mColAngBuffer[COLCHECK_VARI] = ang;
        }
    }

    if (GetAvgColAng(COLCHECK_DOWN) != 0)
    {
        mDesiredO = mDesiredO * QFromXRot(GetAvgColAng(COLCHECK_DOWN));
    }

    if (GetAvgColAng(COLCHECK_LEFT) != 0)
    {
        mDesiredO = mDesiredO * QFromYRot(GetAvgColAng(COLCHECK_LEFT));
    }

    if (GetAvgColAng(COLCHECK_RIGHT) != 0)
    {
        mDesiredO = mDesiredO * QFromYRot(GetAvgColAng(COLCHECK_RIGHT));
    }

    if (mColAngBuffer[COLCHECK_VARI] != 0)
    {
        Utils_CalcUnit(vStick, mTripod->mPos - mPos);

        gte_ldopv1(&vVel);
        gte_ldopv2(&vStick);
        gte_op0();
        gte_stlvnl(&vColCheck);
        vColCheck.vx *= mColAngBuffer[COLCHECK_VARI];
        vColCheck.vy *= mColAngBuffer[COLCHECK_VARI];
        vColCheck.vz *= mColAngBuffer[COLCHECK_VARI];

        mDesiredO *= QFromV(vColCheck);
    }

    if (GetAvgColAng(COLCHECK_BACK) != 0)
    {
        mDesiredO *= QFromYRot(GetAvgColAng(COLCHECK_BACK));
    }

    if (mStoppedOValid)
    {
        VECTOR v_temp;
        VECTOR v_temp2;
        CVector vworlddown(0, ONE, 0);
        CVector vdown;
        CVector vstop;
        MATRIX mstop;

        v_temp.vx = 0;
        v_temp.vy = ONE;
        v_temp.vz = 0;
        ApplyMatrixLV(&m, &v_temp, &v_temp2);
        vdown.vx = v_temp2.vx;
        vdown.vy = v_temp2.vy;
        vdown.vz = v_temp2.vz;

        QToM(mStoppedO, mstop);
        v_temp.vx = 0;
        v_temp.vy = 0;
        v_temp.vz = ONE;
        ApplyMatrixLV(&mstop, &v_temp, &v_temp2);
        vstop.vx = v_temp2.vx;
        vstop.vy = v_temp2.vy;
        vstop.vz = v_temp2.vz;

        Sint32 dot_stop = Abs(Mips_CVecDotProd(&vdown, &vstop));
        // Nothing uses this one.
        Sint32 dot_down = Abs(Mips_CVecDotProd(&vworlddown, &vstop));
        if (mDownDist < 0 || dot_stop > StoppedDotLimit)
        {
            mStoppedOValid = false;
        }
    }

    mStoppedOValidSafe = false;
    if (mSpeed < StoppedSpeedLimit || mTripodPos == mOldTripodPos || CAMERA_SKATER(mTripod)->mInBail != 0)
    {
        if (!mStoppedOValid && mDownDist >= 0)
        {
            Quat_Slerp(mO, mDesiredO, InitialStoppedBlend, mStoppedO);
            mStoppedOValid = true;
        }

        if (GState == RUN_GOING)
        {
            if (mStoppedOValid)
            {
                if (GetAvgColAng(COLCHECK_LEFT) == 0 && GetAvgColAng(COLCHECK_RIGHT) == 0 && GetAvgColAng(COLCHECK_BACK) == 0)
                {
                    if (CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_IN_HANDPLANT || CAMERA_SKATER(mTripod)->mInBail != 0)
                    {
                        mStoppedOValidSafe = false;
                    }
                    else
                    {
                        mStoppedOValidSafe = true;
                    }
                    if (!GEditedPark)
                    {
                        Quat_Slerp(mO, mDesiredO, ClearViewStoppedBlend, mStoppedO);
                    }
                }

                mDesiredO = mStoppedO;

                if (GetAvgColAng(COLCHECK_RIGHT) != 0 && GetAvgColAng(COLCHECK_LEFT) == 0 && GetAvgColAng(COLCHECK_BACK) == 0)
                {
                    mDesiredO = mDesiredO * QFromYRot(GetAvgColAng(COLCHECK_RIGHT));
                }
                else if (GetAvgColAng(COLCHECK_RIGHT) == 0 && GetAvgColAng(COLCHECK_LEFT) != 0 && GetAvgColAng(COLCHECK_BACK) == 0)
                {
                    mDesiredO = mDesiredO * QFromYRot(GetAvgColAng(COLCHECK_LEFT));
                }
            }
        }
    }
    else
    {
        mStoppedOValid = false;
        mStoppedExtraYRot = 0;
    }

    if (mStoppedExtraYRot != 0)
    {
        mDesiredO *= QFromYRot(mStoppedExtraYRot);
    }
}

#undef CAMERA_SET_LEFT_RAY

/**
 * Shows what the camera is doing. Its body is empty in the game, which keeps the
 * texts; the name is a best guess.
 *
 * @param text  Name of the camera's state.
 */
static inline void ShowCameraState(const char *text)
{
}

/**
 * Turn the camera toward its desired orientation and place it behind the skater,
 * farther back the faster he has been going.  A trick in big air brings it nearer
 * and shifts its offset.  Without a body to follow it stands at the tripod
 * position and turns to the focus.
 *
 * @param normal_slerp  Share of the remaining turn to make in this frame, in 4096ths.
 *                      A big air, the frames after a pool and a loose camera have shares
 *                      of their own.
 */
void CCamera::MoveToDesiredPos(Uint32 normal_slerp)
{
    mPrevO = mO;

    if (mTripod == 0)
    {
        CVector U;
        CVector V;
        CVector N;
        Sint32 dot;

        Utils_CalcUnit(N, mFocusPos - mTripodPos);

        V.vx = 0;
        V.vy = ONE;
        V.vz = 0;
        dot = Abs(Mips_CVecDotProd(&N, &V));

        if (dot >= SteepViewDot)
        {
            U.vx = ONE;
            U.vy = 0;
            U.vz = 0;

            gte_ldopv1(&N);
            gte_ldopv2(&U);
            gte_op0();
            gte_stlvnl(&V);
            V.vx >>= FRACBITS;
            V.vy >>= FRACBITS;
            V.vz >>= FRACBITS;

            gte_ldopv1(&V);
            gte_ldopv2(&N);
            gte_op0();
            gte_stlvnl(&U);
            U.vx >>= FRACBITS;
            U.vy >>= FRACBITS;
            U.vz >>= FRACBITS;
        }
        else
        {
            gte_ldopv1(&V);
            gte_ldopv2(&N);
            gte_op0();
            gte_stlvnl(&U);
            U.vx >>= FRACBITS;
            U.vy >>= FRACBITS;
            U.vz >>= FRACBITS;

            gte_ldopv1(&N);
            gte_ldopv2(&U);
            gte_op0();
            gte_stlvnl(&V);
            V.vx >>= FRACBITS;
            V.vy >>= FRACBITS;
            V.vz >>= FRACBITS;
        }

        tm.m[0][0] = U.vx;
        tm.m[1][0] = U.vy;
        tm.m[2][0] = U.vz;
        tm.m[0][1] = V.vx;
        tm.m[1][1] = V.vy;
        tm.m[2][1] = V.vz;
        tm.m[0][2] = N.vx;
        tm.m[1][2] = N.vy;
        tm.m[2][2] = N.vz;
        CQuat tempO;
        MToQ(tm, tempO);
        tempO.Unit();

        if (new_focus != 0)
        {
            mO = tempO;
            new_focus = false;
        }
        else
        {
            Quat_Slerp(mPrevO, tempO, TripodBlend, mO);
        }
        mO.Unit();

        mPos = mTripodPos;
        return;
    }

    CVector old_pos;
    CVector Dist;
    Sint32 Spd;
    Sint32 Frames;
    Sint32 mph;
    VECTOR v1;
    VECTOR v2;
    Sint32 speed_lag_dist;
    Sint32 temptime;

    old_pos = mPos;
    Dist = mTripod->mVel;

    if (CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_ON_GROUND || CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_ON_RAIL)
    {
        for (Sint32 i = SpeedSampleCount - 1; i > 0; i--)
        {
            mSpeedBuffer[i] = mSpeedBuffer[i - 1];
        }
        // Only the magnitude enters the speed history.
        if (Dist.Length() > MaxSpeedSample)
        {
            Dist.vx = MaxSpeedSample * ONE;
            Dist.vy = 0;
            Dist.vz = 0;
        }
        mSpeedBuffer[0] = FIXED_SQRT(Mips_CVecDotProd(&Dist, &Dist));
    }

    Spd = 0;
    for (Sint32 i = 0; i < SpeedSampleCount; i++)
    {
        Spd += mSpeedBuffer[i];
    }

    Spd /= SpeedSampleCount;
    Frames = NormalFrameBlanks;
    mph = Spd / UnitsPerFoot * FramesPerSecond / Frames * SecondsPerHour / FeetPerMile;
    mph >>= FRACBITS;
    mSpeed = mph;

    v1.vx = 0;
    v1.vy = 0;
    speed_lag_dist = (Camera_CamDist + mph * 4 + prev_speed_lag_dist) >> 1;
    prev_speed_lag_dist = speed_lag_dist;
    v1.vz = -(speed_lag_dist * ONE);

    if (turn_delay_timer >= PoolTurnDelay)
    {
        CQuat wouldbeO = mDesiredO * QFromXRot(PoolPitch);
        MATRIX m;
        VECTOR v;
        VECTOR vCheck;
        SLineInfo line_info;

        v.vx = 0;
        v.vy = 0;
        v.vz = -(Camera_CamDist * ONE);
        QToM(wouldbeO, m);
        ApplyMatrixLV(&m, &v, &vCheck);

        line_info.StartCoords.vx = mTripodPos.vx;
        line_info.StartCoords.vy = mTripodPos.vy;
        line_info.StartCoords.vz = mTripodPos.vz;
        line_info.EndCoords.vx = mTripodPos.vx + vCheck.vx;
        line_info.EndCoords.vy = mTripodPos.vy + vCheck.vy;
        line_info.EndCoords.vz = mTripodPos.vz + vCheck.vz;
        M3dColij_InitLineInfo(&line_info);
        line_info.RecordTriggerZoneHits = 0;
        CameraCollisionCheck = 1;
        M3dZone_LineToItem(&line_info, 1);
        CameraCollisionCheck = 0;

        if (line_info.pItem == 0)
        {
            mDesiredO = wouldbeO;
        }
    }

    if (Mick_CameraTweak == 0 && ((big_air != 0 && CAMERA_SKATER(mTripod)->mDoingATrick != 0) || big_air_timer > 0))
    {
        ReactToCollision();

        if (big_air_timer == 0)
        {
            big_air_mph = mph;
        }
        if (big_air_mph > MaximumBigAirMph)
        {
            big_air_mph = MaximumBigAirMph;
        }

        if (big_air == 0 || (mHangtime && CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_IN_AIR))
        {
            temptime = big_air_timer;
            if (temptime <= 0)
            {
                temptime = 0;
            }
            else if (big_air_end_timer == 0)
            {
                if (temptime > BigAirMoveFrames)
                {
                    temptime = BigAirMoveFrames;
                }
                big_air_end_timer = temptime + 1;
            }
            else
            {
                temptime = big_air_end_timer - 1;
            }

            if (temptime == 0)
            {
                big_air_end_timer = 1;
                big_air_timer = -1;
                new_hang_time = 0;
            }
            temptime *= temptime;
            --big_air_end_timer;
            Camera_CamOffset.vy += temptime * BigAirDrop * big_air_mph / MaximumBigAirMph;
            v1.vz += big_air_mph * BigAirPull * temptime;
        }
        else
        {
            ShowCameraState("big air");
            big_air_end_timer = 0;
            if (big_air_timer >= BigAirMoveFrames)
            {
                ShowCameraState("reseting");
                temptime = BigAirMoveFrames * BigAirMoveFrames;
                Camera_CamOffset.vy += temptime * BigAirDrop * big_air_mph / MaximumBigAirMph;
                v1.vz += big_air_mph * BigAirPull * temptime;
                ++new_hang_time;
            }
            else if (big_air_timer >= 0)
            {
                ShowCameraState("ramping");
                new_hang_time = 0;
                temptime = big_air_timer * big_air_timer;
                Camera_CamOffset.vy += temptime * BigAirDrop * big_air_mph / MaximumBigAirMph;
                v1.vz += big_air_mph * BigAirPull * temptime;
            }
        }

        Quat_Slerp(mPrevO, mDesiredO, BigAirBlend, mO);
        ++big_air_timer;
    }
    else
    {
        bool loosen_up = false;
        ShowCameraState("normal");
        if (loose_cam_timer > 0)
        {
            loosen_up = true;
            --loose_cam_timer;
        }

        mDesiredO = mDesiredO * QFromXRot(Camera_CamPitch);
        ReactToCollision();

        if (CAMERA_SKATER(mTripod)->mManIsJumping != 0)
        {
            if (CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_IN_AIR_STICK_TO)
            {
                loosen_up = true;
                loose_cam_timer = LOOSECAM_TIME;
            }
            else if (CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_IN_AIR)
            {
                mDesiredO = mDesiredO * QFromXRot(JumpPitch);
                ShowCameraState("jump compensation");
            }
        }

        if (in_pool_timer >= PoolBlendStart && in_pool_timer < PoolBlendEnd)
        {
            Quat_Slerp(mPrevO, mDesiredO, FastBlend, mO);
            ShowCameraState("pool cam");
        }
        else
        {
            if (loosen_up)
            {
                Sint32 loosen_slerp = (LOOSECAM_TIME - loose_cam_timer) * LOOSECAM_BLEND_STEP + LOOSECAM_BLEND_START;
                Quat_Slerp(mPrevO, mDesiredO, loosen_slerp, mO);
                ShowCameraState("loose cam");
            }
            else
            {
                Quat_Slerp(mPrevO, mDesiredO, normal_slerp, mO);
            }
        }
    }

    if (mTimer < FacingStartFrames)
    {
        mPrevO = mO = mDesiredO;
    }

    MATRIX m;
    QToM(mO, m);
    ApplyMatrixLV(&m, &v1, &v2);
    v1.vx = Camera_CamOffset.vx;
    v1.vy = Camera_CamOffset.vy;
    v1.vz = Camera_CamOffset.vz;
    ApplyMatrixLV(&m, &v1, &real_cam_offset);

    mPos.vx = mTripodPos.vx + v2.vx;
    mPos.vy = mTripodPos.vy + v2.vy;
    mPos.vz = mTripodPos.vz + v2.vz;
    mVel = mPos - old_pos;
}

/**
 * Turns the camera to a Y angle over a number of frames; not implemented, so
 * this does nothing.
 *
 * @param y  Requested Y-axis camera angle.
 * @param frames  Number of frames over which to turn.
 */
void CCamera::SetCamAngle(Sint16 y, Uint16 frames)
{
}

/**
 * Moves the camera to a horizontal distance over a number of frames; not
 * implemented, so this does nothing.
 *
 * @param dist Requested horizontal camera distance.
 * @param frames  Frame count.
 */
void CCamera::SetCamXZDistance(Uint16 dist, Uint16 frames)
{
}

/**
 * Moves the camera to a vertical distance over a number of frames; not
 * implemented, so this does nothing.
 *
 * @param dist Requested vertical camera distance.
 * @param frames  Frame count.
 */
void CCamera::SetCamYDistance(Sint16 dist, Uint16 frames)
{
}

/**
 * Slides the camera to a horizontal offset over a number of frames; not
 * implemented, so this does nothing.
 *
 * @param offset Requested horizontal camera offset.
 * @param frames  Frame count.
 */
void CCamera::SetCamXOffset(Sint16 offset, Uint16 frames)
{
}

/**
 * Slides the camera to a vertical offset over a number of frames; not
 * implemented, so this does nothing.
 *
 * @param offset Requested vertical camera offset.
 * @param frames  Frame count.
 */
void CCamera::SetCamYOffset(Sint16 offset, Uint16 frames)
{
}

/**
 * Slides the camera to a depth offset over a number of frames; not
 * implemented, so this does nothing.
 *
 * @param offset Requested depth camera offset.
 * @param frames  Frame count.
 */
void CCamera::SetCamZOffset(Sint16 offset, Uint16 frames)
{
}

/**
 * Change the zoom at once, or in equal steps over a number of frames.
 *
 * @param zoom New zoom; UnitZoom is the normal one.
 * @param time Number of frames, or 0 for at once.
 */
void CCamera::SetZoom(Uint16 zoom, Uint16 time)
{
    mZoomTime = time;
    if (mZoomTime)
    {
        mZoomIncrement = (zoom - mZoom) / mZoomTime;
    }
    else
    {
        mZoom = zoom;
    }
}

/** Returns the camera's zoom of now; UnitZoom is the normal one. */
Sint32 CCamera::GetZoom()
{
    return mZoom;
}

/** Meant to turn the tweak menu on. Nothing uses it. */
Sint32 CCamera::Tweaking = 0;
/** Row and column of the tweak-menu cursor. */
Uint16 CCamera::TweakRow = 0;
Uint16 CCamera::TweakCol = 0;

/** Rows of the tweak menu. */
enum {
    TWEAKROW_TRIPOD,
    TWEAKROW_TRIPOD_X,
    TWEAKROW_TRIPOD_Y,
    TWEAKROW_TRIPOD_Z,
    TWEAKROW_BLANK,
    TWEAKROW_STICK_O,
    TWEAKROW_STICK_LEN,
    TWEAKROW_STICK_OFFSET,
    TWEAKROW_STICK_OFF_X,
    TWEAKROW_STICK_OFF_Y,
    TWEAKROW_STICK_OFF_Z
};

/**
 * Draws the camera tweak menu and handles its controls on the second pad. Nothing
 * calls it.
 * The two camera poses, Pos A and Pos B, are displayed side by side; Left and
 * Right pick a pose and Up and Down move between the adjustable rows.  On
 * the stick orientation row, Triangle/X, Square/Circle and R1/R2 turn the
 * selected pose's stick about X, Y and Z. On the stick length row, Triangle
 * shortens it and X lengthens it.
 */
void CCamera::TweakMenu()
{
    enum { TWEAKCOL_A, TWEAKCOL_B };
    enum { LabelsX = 100, PoseAX = 200, PoseBX = 300, TitleY = 40, ValuesY = 50 };
    enum { StickAngleStep = 10, StickLengthStep = 10 };
    enum { LabelGray = 200 };

    CamPos::DisplayLabels(LabelsX, ValuesY, LabelGray, LabelGray, LabelGray);
    Font_String(PoseAX, TitleY, "Pos A", LabelGray, LabelGray, LabelGray, 0);
    mPosA.Display(PoseAX, ValuesY, 80, 0, 0);
    Font_String(PoseBX, TitleY, "Pos B", LabelGray, LabelGray, LabelGray, 0);
    mPosB.Display(PoseBX, ValuesY, 80, 0, 0);

    // Move between poses with the second pad.
    if (Pad[1].Right.Triggered != 0)
    {
        switch (TweakCol)
        {
        case TWEAKCOL_A: TweakCol = TWEAKCOL_B; break;
        case TWEAKCOL_B: TweakCol = TWEAKCOL_B; break;
        }
        Pad[1].Right.Triggered = 0;
    }
    if (Pad[1].Left.Triggered != 0)
    {
        switch (TweakCol)
        {
        case TWEAKCOL_A: TweakCol = TWEAKCOL_A; break;
        case TWEAKCOL_B: TweakCol = TWEAKCOL_A; break;
        }
        Pad[1].Left.Triggered = 0;
    }

    // Skip the blank row and the Stick Offset heading.
    if (Pad[1].Down.Triggered != 0)
    {
        switch (TweakRow)
        {
        case TWEAKROW_TRIPOD: TweakRow = TWEAKROW_TRIPOD_X; break;
        case TWEAKROW_TRIPOD_X: TweakRow = TWEAKROW_TRIPOD_Y; break;
        case TWEAKROW_TRIPOD_Y: TweakRow = TWEAKROW_TRIPOD_Z; break;
        case TWEAKROW_TRIPOD_Z: TweakRow = TWEAKROW_STICK_O; break;
        case TWEAKROW_BLANK: break;
        case TWEAKROW_STICK_O: TweakRow = TWEAKROW_STICK_LEN; break;
        case TWEAKROW_STICK_LEN: TweakRow = TWEAKROW_STICK_OFF_X; break;
        case TWEAKROW_STICK_OFFSET: break;
        case TWEAKROW_STICK_OFF_X: TweakRow = TWEAKROW_STICK_OFF_Y; break;
        case TWEAKROW_STICK_OFF_Y: TweakRow = TWEAKROW_STICK_OFF_Z; break;
        case TWEAKROW_STICK_OFF_Z: TweakRow = TWEAKROW_TRIPOD; break;
        }
        Pad[1].Down.Triggered = 0;
    }

    if (Pad[1].Up.Triggered != 0)
    {
        switch (TweakRow)
        {
        case TWEAKROW_TRIPOD: TweakRow = TWEAKROW_STICK_OFF_Z; break;
        case TWEAKROW_TRIPOD_X: TweakRow = TWEAKROW_TRIPOD; break;
        case TWEAKROW_TRIPOD_Y: TweakRow = TWEAKROW_TRIPOD_X; break;
        case TWEAKROW_TRIPOD_Z: TweakRow = TWEAKROW_TRIPOD_Y; break;
        case TWEAKROW_BLANK: break;
        case TWEAKROW_STICK_O: TweakRow = TWEAKROW_TRIPOD_Z; break;
        case TWEAKROW_STICK_LEN: TweakRow = TWEAKROW_STICK_O; break;
        case TWEAKROW_STICK_OFFSET: break;
        case TWEAKROW_STICK_OFF_X: TweakRow = TWEAKROW_STICK_LEN; break;
        case TWEAKROW_STICK_OFF_Y: TweakRow = TWEAKROW_STICK_OFF_X; break;
        case TWEAKROW_STICK_OFF_Z: TweakRow = TWEAKROW_STICK_OFF_Y; break;
        }
        Pad[1].Up.Triggered = 0;
    }

    // The column is always one of the two.
    CamPos *cp;
    switch (TweakCol)
    {
    case TWEAKCOL_A: cp = &mPosA; break;
    case TWEAKCOL_B: cp = &mPosB; break;
    }
    if (Pad[1].Triangle.Pressed != 0)
    {
        switch (TweakRow)
        {
        case TWEAKROW_STICK_O: cp->mStickO = cp->mStickO * QFromXRot(StickAngleStep); break;
        case TWEAKROW_STICK_LEN: cp->mStickLength -= StickLengthStep; break;
        }
    }

    if (Pad[1].X.Pressed != 0)
    {
        switch (TweakRow)
        {
        case TWEAKROW_STICK_O: cp->mStickO = cp->mStickO * QFromXRot(-StickAngleStep); break;
        case TWEAKROW_STICK_LEN: cp->mStickLength += StickLengthStep; break;
        }
    }

    if (Pad[1].Square.Pressed != 0)
    {
        if (TweakRow == TWEAKROW_STICK_O)
        {
            cp->mStickO = cp->mStickO * QFromYRot(-StickAngleStep);
        }
    }

    if (Pad[1].Circle.Pressed != 0)
    {
        if (TweakRow == TWEAKROW_STICK_O)
        {
            cp->mStickO = cp->mStickO * QFromYRot(StickAngleStep);
        }
    }

    if (Pad[1].RightOne.Pressed != 0)
    {
        if (TweakRow == TWEAKROW_STICK_O)
        {
            cp->mStickO = cp->mStickO * QFromZRot(StickAngleStep);
        }
    }

    if (Pad[1].RightTwo.Pressed != 0)
    {
        if (TweakRow == TWEAKROW_STICK_O)
        {
            cp->mStickO = cp->mStickO * QFromZRot(-StickAngleStep);
        }
    }
}

/** Angle that a shake turns one axis by in this frame. */
#define CAMERA_SHAKE_ANGLE(amplitude, speed) ((amplitude) * Sine((speed) * TTime) / ONE)

/**
 * Updates the camera for one frame: the tripod and focus positions, the
 * tweak controls, the view of the current camera mode and the shake.  While
 * the game is paused the view stays.  With the cheat for screenshots, Select freezes
 * the game to adjust the camera with both pads.  The intro and death modes place the
 * camera themselves.  The normal mode changes to the upside-down mode when the skater
 * is upside down in the air, and back once the skater has landed upright.
 */
void CCamera::AI()
{
    // Nothing reads Released, Mick_DisplayCameraValues or paused_dist.
    static Sint32 Released = 1;
    static Sint32 Mick_DisplayCameraValues = 1;
    static Sint32 old_GlobalZoom = UnitZoom;
    static Sint32 Mick_Select_Triggered = 0;
    static Sint32 Mick_Select_Released = 0;

    static Sint32 old_camYOffset;
    static Sint32 old_camDist;
    static Sint32 old_camPitch;

    static Sint16 paused_rot = 0;
    static Sint16 paused_dist = 0;

    Camera_CurrentMikeCamera = mMikeIndex;

    if (mCalcTripod != 0)
    {
        mOldTripodPos = mTripodPos;
        if (new_focus != 0)
        {
            mTripodPos = mTripod->mPos;
        }
        else
        {
            mTripodPos = ((mTripod->mPos << 1) + mOldTripodPos) / 3;
        }
    }

    if (mCalcFocus != 0)
    {
        mOldFocusPos = mFocusPos;
        if (new_focus != 0)
        {
            mFocusPos = mFocus->mPos;
        }
        else
        {
            mFocusPos = ((mFocus->mPos << 1) + mOldFocusPos) / 3;
        }
    }

    if (Pad[0].Select.Pressed != 0)
    {
        if (Mick_Select_Released != 0)
        {
            Mick_Select_Triggered = 1;
        }
        Mick_Select_Released = 0;
    }
    else
    {
        Mick_Select_Released = 1;
    }

    if (Cheat_ScreenShots != 0 && Mick_Select_Triggered != 0 && Pad[0].Select.Pressed != 0)
    {
        Pad[1].RightOne.Triggered = 0;
        Pad[1].RightTwo.Triggered = 0;
        Mick_DisplayCameraValues = 0;
        Pad[0].LeftTwo.Triggered = 0;
        Mick_Select_Triggered = 0;
        Pad[0].Select.Triggered = 0;
        Pad[0].Start.Triggered = 0;
        Mick_CameraTweak ^= 1;
        GameFrozen = Mick_CameraTweak;

        if (Mick_CameraTweak != 0)
        {
            old_camYOffset = camYOffset;
            old_camDist = camDist;
            old_camPitch = camPitch;
            old_GlobalZoom = mZoom;
        }
    }

    if (Mick_CameraTweak != 0)
    {
        if (Pad[1].Start.Pressed != 0)
        {
            camYOffset = old_camYOffset;
            camDist = old_camDist;
            camPitch = old_camPitch;
            mZoom = old_GlobalZoom;
        }
        if (Pad[0].Square.Pressed != 0)
        {
            --mZoom;
        }
        if (Pad[0].Circle.Pressed != 0)
        {
            ++mZoom;
        }
        if (Pad[0].Triangle.Pressed != 0)
        {
            mZoom = UnitZoom;
        }
        if (Pad[1].Square.Pressed != 0)
        {
            extra_YRot -= TweakTurnStep;
        }
        if (Pad[1].Circle.Pressed != 0)
        {
            extra_YRot += TweakTurnStep;
        }
        if (Pad[1].Left.Pressed != 0)
        {
            camDist -= Pad[1].Select.Pressed != 0 ? TweakLargeStep : TweakStep;
        }
        if (Pad[1].Right.Pressed != 0)
        {
            camDist += Pad[1].Select.Pressed != 0 ? TweakLargeStep : TweakStep;
        }
        if (Pad[1].Up.Pressed != 0)
        {
            camPitch -= Pad[1].Select.Pressed != 0 ? TweakLargeStep : TweakStep;
        }
        if (Pad[1].Down.Pressed != 0)
        {
            camPitch += Pad[1].Select.Pressed != 0 ? TweakLargeStep : TweakStep;
        }
        camPitch &= AngleMask;
        if (Pad[1].LeftOne.Pressed != 0)
        {
            camYOffset -= Pad[1].Select.Pressed != 0 ? TweakLargeStep : TweakStep;
        }
        if (Pad[1].LeftTwo.Pressed != 0)
        {
            camYOffset += Pad[1].Select.Pressed != 0 ? TweakLargeStep : TweakStep;
        }
    }

    Camera_CamDist = camDist;
    Camera_CamPitch = camPitch;
    Camera_CamOffset.vx = 0;
    Camera_CamOffset.vy = camYOffset * ONE;
    Camera_CamOffset.vz = 0;

    if (GamePaused != 0)
    {
        return;

        // Best guess: turning the view while the game is paused is still here, but the return switches it off.
        mO = mDesiredO * QFromYRot(paused_rot);
    }

    paused_rot = 0;
    paused_dist = 0;
    ++mTimer;
    if (mZoomTime != 0)
    {
        --mZoomTime;
        mZoom += mZoomIncrement;
    }
    pCurrentViewport->Zoom = mZoom;

    Utils_CalcAim(mAngles, mPos, mFocusPos);

    if (CAMERA_SKATER(mTripod)->mInAirTimer != 0 && mTripodPosYDamper != 0)
    {
        if (mTripod->mVel.vy < 0)
        {
            ++jump_uptimer;
        }
        else
        {
            --jump_uptimer;
        }
        jump_acc += ((-mTripod->mVel.vy >> FRACBITS) * mTripodPosYDamper);
        if (jump_uptimer > 0)
        {
            mTripodPos.vy += jump_acc;
        }
    }
    else
    {
        jump_acc = 0;
        jump_uptimer = 0;
    }

    if (mPitchDamper != 0)
    {
        if (mTripod->mVel.vy < 0)
        {
            Camera_CamPitch -= mPitchDamper;
        }
        if (mTripod->mVel.vy > 0)
        {
            Camera_CamPitch -= mPitchDamper >> 1;
        }
        Camera_CamPitch &= AngleMask;
    }

    CVector lastTripodPos = mOldTripodPos;
    switch (mCameraMode)
    {
    case CAMERAMODE_INVERTED_AIR:
        CM_Normal();
        MoveToDesiredPos(FastBlend);
        if (CAMERA_SKATER(mTripod)->mPhysicsState != PHYSICS_IN_AIR && CAMERA_SKATER(mTripod)->mInBail == 0 && CAMERA_SKATER(mTripod)->mUp.vy < 0)
        {
            mCameraMode = CAMERAMODE_NORMAL;
        }
        // Fall through.
    case CAMERAMODE_NORMAL:
        if (CAMERA_SKATER(mTripod)->mUp.vy > HeadDownLimit && CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_IN_AIR)
        {
            mCameraMode = CAMERAMODE_INVERTED_AIR;
        }
        if (mStoppedOValidSafe)
        {
            VECTOR vtemp1;
            VECTOR vtemp2;

            setVector(&vtemp1, 0, 0, -ONE);
            ApplyMatrixLV(&CAMERA_SKATER(mTripod)->mRotationMatrix, &vtemp1, &vtemp2);

            copyVector(&vFront, &vtemp2);

            mOldVFront = vFront << FRACBITS;
            mVFront = mOldVFront;
        }
        CM_Normal();
        break;
    case CAMERAMODE_NO_BIG_AIR: CM_NoBigAir(); break;
    case CAMERAMODE_COMPETITIONINTRO:
        CM_CompetitionIntro();
        LoadIntoMikeCamera();
        return;
    case CAMERAMODE_DEATH:
        CM_Death();
        LoadIntoMikeCamera();
        return;
    default: break;
    }

    mOldTripodPos = lastTripodPos;

    if (CAMERA_SKATER(mTripod)->mInBail == 0)
    {
        if (mStoppedOValidSafe)
        {
            mStoppedOValidSafe = false;
            MoveToDesiredPos(FastBlend);
        }
        else if (mTripodPos == mOldTripodPos)
        {
            MoveToDesiredPos(SettledBlend);
        }
        else if (mSpeed < StoppedSpeedLimit)
        {
            MoveToDesiredPos(SettledBlend);
        }
        else if (CAMERA_SKATER(mTripod)->mPhysicsState != PHYSICS_IN_AIR)
        {
            MoveToDesiredPos(FollowBlend);
        }
        else if (mTimer < JumpFollowFrames)
        {
            MoveToDesiredPos(FollowBlend);
        }
        else
        {
            MoveToDesiredPos(SettledBlend);
        }
    }
    else
    {
        MoveToDesiredPos(FollowBlend);
    }
    Utils_CalcAim(mAngles, mPos, mFocusPos);

    if (mShakeAmplitude.vx != 0 || mShakeAmplitude.vy != 0 || mShakeAmplitude.vz != 0)
    {
        mO = QFromYRot(CAMERA_SHAKE_ANGLE(mShakeAmplitude.vy, mShakeSpeed.vy)) * mO * QFromXRot(CAMERA_SHAKE_ANGLE(mShakeAmplitude.vx, mShakeSpeed.vx)) *
             QFromZRot(CAMERA_SHAKE_ANGLE(mShakeAmplitude.vz, mShakeSpeed.vz));

        CSVector oldamp = mShakeAmplitude;
        if (mShakeAmplitude.vx < 0)
        {
            mShakeAmplitude.vx += mShakeDecay.vx;
        }
        else
        {
            mShakeAmplitude.vx -= mShakeDecay.vx;
        }
        if (mShakeAmplitude.vy < 0)
        {
            mShakeAmplitude.vy += mShakeDecay.vy;
        }
        else
        {
            mShakeAmplitude.vy -= mShakeDecay.vy;
        }
        if (mShakeAmplitude.vz < 0)
        {
            mShakeAmplitude.vz += mShakeDecay.vz;
        }
        else
        {
            mShakeAmplitude.vz -= mShakeDecay.vz;
        }

        // Clamp each component when decay carries it past zero.
        enum { SignBit = 0x8000 };
        if ((oldamp.vx ^ mShakeAmplitude.vx) & SignBit)
        {
            mShakeAmplitude.vx = 0;
        }
        if ((oldamp.vy ^ mShakeAmplitude.vy) & SignBit)
        {
            mShakeAmplitude.vy = 0;
        }
        if ((oldamp.vz ^ mShakeAmplitude.vz) & SignBit)
        {
            mShakeAmplitude.vz = 0;
        }
    }

    LoadIntoMikeCamera();
}

/**
 * Computes the desired orientation for the normal follow camera.  Does
 * nothing without a tripod body.  The view direction follows the skater's
 * direction of travel, but is left alone while the skater barely moves or
 * travels mostly along its up vector.  On a steep surface in the
 * invisible-surface or handplant state the camera enters big air, and stays
 * in it over steep ground until the skater is down again: a jump there counts a
 * big air for the skater, and after PoolTurnDelay frames the view turns to look
 * straight down.  The direction is averaged with last frame's while the
 * tripod moves and the view is not held to the skater's facing, and until
 * frame FacingStartFrames a player's camera looks where the skater faces.  The
 * orientation is built from the direction and the skater's up vector (the
 * world's while the skater is upside down in the air), then turned by
 * extra_YRot.
 */
void CCamera::CM_Normal()
{
    CVector vUp;
    CVector vRight; // Not used.
    CSVector ang1;
    Sint32 dot_up;
    Sint32 dot_front;

    if (mTripod == 0)
    {
        return;
    }
    CVector temp_vel = mTripodPos - mOldTripodPos;

    if (mCameraMode == CAMERAMODE_INVERTED_AIR)
    {
        vUp = CVector(0, -ONE, 0);
    }
    else
    {
        vUp = CAMERA_SKATER(mTripod)->mUp;
    }

    CVector Down(0, ONE, 0);
    CVector Zero(0, 0, 0);

    dot_up = Abs(Mips_CVecDotProd(&Down, &vUp));

    Utils_CalcAim(ang1, Zero, temp_vel);
    CVector temp_front;
    Utils_GetVecFromMagDir(temp_front, ONE, ang1);
    dot_front = Abs(Mips_CVecDotProd(&temp_front, &vUp));

    ++in_pool_timer;
    if (CAMERA_SKATER(mTripod)->mPhysicsState != PHYSICS_IN_AIR && CAMERA_SKATER(mTripod)->mPhysicsState != PHYSICS_IN_AIR_STICK_TO &&
        CAMERA_SKATER(mTripod)->mPhysicsState != PHYSICS_ON_INVISIBLE)
    {
        mHangtime = false;
    }
    if (dot_up < PoolDotLimit && (CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_ON_INVISIBLE || CAMERA_SKATER(mTripod)->mPhysicsState == PHYSICS_IN_HANDPLANT || mHangtime))
    {
        mHangtime = true;
        if (big_air == 0 && CAMERA_SKATER(mTripod)->mManIsJumping != 0)
        {
            ++CAMERA_SKATER(mTripod)->mBigAirs;
        }

        ++turn_delay_timer;
        if (turn_delay_timer >= PoolTurnDelay)
        {
            vFront = CVector(0, ONE * ONE, 0);
        }
        else
        {
            Utils_GetVecFromMagDir(vFront, ONE, ang1);
        }
        big_air = true;
        in_pool_timer = 0;
    }
    else if ((dot_front >> FRACBITS) > FrontDotLimit || temp_vel.Length() < MinimumTravel)
    {
        turn_delay_timer = 0;
        if (dot_up < PoolDotLimit && big_air == true)
        {
            in_pool_timer = 0;
        }
        big_air = false;
    }
    else
    {
        turn_delay_timer = 0;
        Utils_GetVecFromMagDir(vFront, ONE, ang1);
        if (dot_up < PoolDotLimit && big_air == true)
        {
            in_pool_timer = 0;
        }
        big_air = false;
    }

    mOldVFront = mVFront;
    if (mTripodPos == mOldTripodPos || mStoppedOValidSafe)
    {
        mVFront = mOldVFront;
    }
    else
    {
        mVFront = (mOldVFront + vFront) >> 1;
    }

    if (mTimer < FacingStartFrames && mTripod != 0 && (mTripod == GSkater[0] || mTripod == GSkater[1]))
    {
        mVFront = -CAMERA_SKATER(mTripod)->mFront << FRACBITS;
        mOldVFront = mVFront;
        vFront = mOldVFront;
    }

    vFront = mVFront;
    CVector U;
    CVector V;
    CVector N;
    N = vFront >> FRACBITS;
    V.vx = -vUp.vx;
    V.vy = -vUp.vy;
    V.vz = -vUp.vz;

    gte_ldopv1(&V);
    gte_ldopv2(&N);
    gte_op0();
    gte_stlvnl(&U);
    U.vx >>= FRACBITS;
    U.vy >>= FRACBITS;
    U.vz >>= FRACBITS;

    gte_ldopv1(&U);
    gte_ldopv2(&V);
    gte_op0();
    gte_stlvnl(&N);
    N.vx >>= FRACBITS;
    N.vy >>= FRACBITS;
    N.vz >>= FRACBITS;

    tm.m[0][0] = U.vx;
    tm.m[1][0] = U.vy;
    tm.m[2][0] = U.vz;
    tm.m[0][1] = V.vx;
    tm.m[1][1] = V.vy;
    tm.m[2][1] = V.vz;
    tm.m[0][2] = N.vx;
    tm.m[1][2] = N.vy;
    tm.m[2][2] = N.vz;
    MToQ(tm, mDesiredO);

    mDesiredO = mDesiredO * QFromYRot(extra_YRot);
}

/**
 * Starts the competition intro: resets the intro timer, switches the camera
 * into competition-intro mode, and resets the competition marquee.
 */
void CCamera::StartCompetitionIntro()
{
    mCompIntroTimer = 0;
    mCameraMode = CAMERAMODE_COMPETITIONINTRO;
    TheCompetition.ResetMarquee();
}

/**
 * Puts the camera behind the skater after the skater was moved to a restart: resets
 * the view, goes back to the normal camera mode and runs ten camera updates, so
 * that the camera has settled.
 */
void CCamera::StartDeathCam()
{
    ResetOrientation();
    mCameraMode = CAMERAMODE_NORMAL;

    CBruce *pBruce = CAMERA_SKATER(mTripod);

    // The speed is taken away again before the updates, so it has no effect.
    pBruce->mVel.vx = pBruce->mFront.vx * SettleSpeed;
    pBruce->mVel.vy = pBruce->mFront.vy * SettleSpeed;
    pBruce->mVel.vz = pBruce->mFront.vz * SettleSpeed;

    pBruce->mVel.vx = 0;
    pBruce->mVel.vy = 0;
    pBruce->mVel.vz = 0;
    for (Sint32 i = 0; i < SettleUpdates; i++)
    {
        AI();
    }
    pBruce->mVel.vx = 0;
    pBruce->mVel.vy = 0;
    pBruce->mVel.vz = 0;
}

/**
 * Turns the death camera from its start to its end orientation in 30 frames,
 * then goes back to the normal camera mode. The position covers only the last
 * 30 of 130 steps from the start to the end position in that time. On the first
 * frame the end position is set to where the tripod body is. Nothing chooses this
 * mode any more.
 */
void CCamera::CM_Death()
{
    if (mDeathCamTimer == 0)
    {
        mPos.vx = mTripod->mPos.vx;
        mPos.vy = mTripod->mPos.vy;
        mPos.vz = mTripod->mPos.vz;
        mDeathNewPos.vx = mPos.vx;
        mDeathNewPos.vy = mPos.vy;
        mDeathNewPos.vz = mPos.vz;
    }

    CQuat begin_o;
    CQuat end_o;
    end_o = mDeathNewO;
    begin_o = mDeathOldO;

    Sint32 slerp_time = (mDeathCamTimer << FRACBITS) / DEATHCAM_TIME;
    Quat_Slerp(begin_o, end_o, slerp_time, mO);

    if (mDeathCamTimer > DEATHCAM_TIME)
    {
        mCameraMode = CAMERAMODE_NORMAL;
        return;
    }

    CVector begin_pos = mDeathOldPos;
    CVector end_pos = mDeathNewPos;
    CVector offset_inc;
    offset_inc = (begin_pos - end_pos) / COMPINTRO_TIME;
    CVector offset = (offset_inc * DEATHCAM_TIME) - (mDeathCamTimer * offset_inc);

    mPos.vx = mDeathNewPos.vx + offset.vx;
    mPos.vy = mDeathNewPos.vy + offset.vy;
    mPos.vz = mDeathNewPos.vz + offset.vz;

    mDeathCamTimer++;
}

/**
 * Fly the camera from the start that the level has for the competition's intro to
 * the place behind the skater, which the first frame finds with ten updates of the
 * camera. The marquee is shown meanwhile, and X makes it all faster. At the end, go
 * back to the normal camera mode and start to record the run.
 */
void CCamera::CM_CompetitionIntro()
{
    if (mCompIntroTimer == 0)
    {
        VECTOR v1;
        VECTOR v2;
        Sint32 speed_lag_dist;
        MATRIX m;

        mCameraMode = CAMERAMODE_NORMAL;
        GSkater[0]->mVel.vx = GSkater[0]->mFront.vx * SettleSpeed;
        GSkater[0]->mVel.vy = GSkater[0]->mFront.vy * SettleSpeed;
        GSkater[0]->mVel.vz = GSkater[0]->mFront.vz * SettleSpeed;

        for (Sint32 i = 0; i < SettleUpdates; i++)
        {
            Ob_AI(&CameraList);
        }

        GSkater[0]->mVel.vx = 0;
        GSkater[0]->mVel.vy = 0;
        GSkater[0]->mVel.vz = 0;
        mCameraMode = CAMERAMODE_COMPETITIONINTRO;

        speed_lag_dist = Camera_CamDist >> 1;
        prev_speed_lag_dist = speed_lag_dist;
        v1.vx = 0;
        v1.vy = 0;
        v1.vz = -(speed_lag_dist * ONE);

        QToM(mO, m);
        ApplyMatrixLV(&m, &v1, &v2);
        v1.vx = Camera_CamOffset.vx;
        v1.vy = Camera_CamOffset.vy;
        v1.vz = Camera_CamOffset.vz;
        ApplyMatrixLV(&m, &v1, &real_cam_offset);

        mPos.vx = mTripodPos.vx + v2.vx;
        mPos.vy = mTripodPos.vy + v2.vy;
        mPos.vz = mTripodPos.vz + v2.vz;
        mCompIntroEndPos.vx = mPos.vx;
        mCompIntroEndPos.vy = mPos.vy;
        mCompIntroEndPos.vz = mPos.vz;
    }

    // Move from the level's start of the intro to the place behind the skater.
    CQuat begin_o;
    CQuat end_o;
    CVector begin_pos;
    end_o = mDesiredO;
    begin_o = QFromYRot(Levels[GLevel].IntroStartAngY) * QFromXRot(Levels[GLevel].IntroStartAngX) * QFromZRot(Levels[GLevel].IntroStartAngZ);

    Sint32 slerp_time = (mCompIntroTimer << FRACBITS) / COMPINTRO_TIME;
    Quat_Slerp(begin_o, end_o, slerp_time, mO);

    if (mCompIntroTimer > COMPINTRO_TIME)
    {
        Video_Start(GSkater[0], VIDEO_RECORD, 1, VideoNoEndFrame);
        mCameraMode = CAMERAMODE_NORMAL;
        return;
    }

    TheCompetition.MarqueeDisplay();
    begin_pos.vx = Levels[GLevel].IntroStartPosX << FRACBITS;
    begin_pos.vy = Levels[GLevel].IntroStartPosY << FRACBITS;
    begin_pos.vz = Levels[GLevel].IntroStartPosZ << FRACBITS;
    CVector offset_inc;
    offset_inc = (begin_pos - mCompIntroEndPos) / COMPINTRO_TIME;
    CVector offset = (offset_inc * COMPINTRO_TIME) - (mCompIntroTimer * offset_inc);

    mPos.vx = mCompIntroEndPos.vx + offset.vx;
    mPos.vy = mCompIntroEndPos.vy + offset.vy;
    mPos.vz = mCompIntroEndPos.vz + offset.vz;

    Sint32 activated = 0;
    if (Pad[0].X.Pressed != 0 || Pad[1].X.Pressed != 0)
    {
        activated = 1;
    }
    if (activated)
    {
        mSpeedUpIntro = true;
    }

    if (mSpeedUpIntro != 0)
    {
        mCompIntroTimer += IntroFastStep;
    }
    else
    {
        mCompIntroTimer++;
    }
}

/**
 * Reports whether the camera is playing the competition intro.
 *
 * @return Nonzero while competition-intro mode is active.
 */
bool CCamera::InCompetitionIntro()
{
    return mCameraMode == CAMERAMODE_COMPETITIONINTRO;
}

/**
 * Computes the desired orientation for the follow camera without big-air
 * handling.  The view direction follows the tripod's direction of travel
 * unless it barely moves or travels mostly along its up vector, and is
 * averaged with last frame's while the tripod moves.  The orientation is
 * built from that direction and the tripod body's up vector (world up when
 * there is no tripod body), then turned by extra_YRot.
 */
void CCamera::CM_NoBigAir()
{
    CVector vUp;
    CVector vRight; // Not used.
    CSVector ang1;
    Sint32 dot_front;
    CVector temp_vel = mTripodPos - mOldTripodPos;

    if (mTripod == 0)
    {
        vUp = CVector(0, -ONE, 0);
    }
    else
    {
        vUp = CAMERA_SKATER(mTripod)->mUp;
    }

    CVector Down(0, ONE, 0);
    CVector Zero(0, 0, 0);

    // Nothing uses this one.
    Sint32 dot_up = Abs(Mips_CVecDotProd(&Down, &vUp)) >> FRACBITS;

    Utils_CalcAim(ang1, Zero, temp_vel);
    CVector temp_front;
    Utils_GetVecFromMagDir(temp_front, ONE, ang1);
    dot_front = Abs(Mips_CVecDotProd(&temp_front, &vUp)) >> FRACBITS;

    if (dot_front > FrontDotLimit || temp_vel.Length() < MinimumTravel)
    {
        big_air = false;
    }
    else
    {
        big_air = false;
        Utils_GetVecFromMagDir(vFront, ONE, ang1);
    }

    mOldVFront = mVFront;
    if (mTripodPos == mOldTripodPos)
    {
        mVFront = mOldVFront;
    }
    else
    {
        mVFront = (mOldVFront + vFront) >> 1;
    }

    vFront = mVFront;
    CVector U;
    CVector V;
    CVector N;
    N = vFront >> FRACBITS;
    V.vx = -vUp.vx;
    V.vy = -vUp.vy;
    V.vz = -vUp.vz;

    gte_ldopv1(&V);
    gte_ldopv2(&N);
    gte_op0();
    gte_stlvnl(&U);
    U.vx >>= FRACBITS;
    U.vy >>= FRACBITS;
    U.vz >>= FRACBITS;

    gte_ldopv1(&U);
    gte_ldopv2(&V);
    gte_op0();
    gte_stlvnl(&N);
    N.vx >>= FRACBITS;
    N.vy >>= FRACBITS;
    N.vz >>= FRACBITS;

    tm.m[0][0] = U.vx;
    tm.m[1][0] = U.vy;
    tm.m[2][0] = U.vz;
    tm.m[0][1] = V.vx;
    tm.m[1][1] = V.vy;
    tm.m[2][1] = V.vz;
    tm.m[0][2] = N.vx;
    tm.m[1][2] = N.vy;
    tm.m[2][2] = N.vz;
    MToQ(tm, mDesiredO);

    mDesiredO = mDesiredO * QFromYRot(extra_YRot);
    big_air = false;
}

/**
 * Create a camera pose with nothing set.
 */
CamPos::CamPos()
{
}

/**
 * A camera pose has nothing to release.
 */
CamPos::~CamPos()
{
}

/** Vertical pixel offsets shared by the pose labels and the two value columns. */
enum {
    PoseRowHeight = 8,
    PoseTripodXRow = TWEAKROW_TRIPOD_X * PoseRowHeight,
    PoseTripodYRow = TWEAKROW_TRIPOD_Y * PoseRowHeight,
    PoseTripodZRow = TWEAKROW_TRIPOD_Z * PoseRowHeight,
    PoseOrientationRow = TWEAKROW_STICK_O * PoseRowHeight,
    PoseStickLengthRow = TWEAKROW_STICK_LEN * PoseRowHeight,
    PoseStickOffsetRow = TWEAKROW_STICK_OFFSET * PoseRowHeight,
    PoseOffsetXRow = TWEAKROW_STICK_OFF_X * PoseRowHeight,
    PoseOffsetYRow = TWEAKROW_STICK_OFF_Y * PoseRowHeight,
    PoseOffsetZRow = TWEAKROW_STICK_OFF_Z * PoseRowHeight
};

/** Nothing uses this angle. */
Sint16 yangle = 0;

/**
 * Draw this pose's tripod and stick values in the tweak menu.
 * The heading reads "Follow" with the tripod body's position when the pose
 * tracks a body, or "Fixed" with its stored tripod position otherwise,
 * followed by the word "quaternion", the stick length and the stick offset.
 *
 * @param x  X coordinate.
 * @param y  Y coordinate of the first line.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CamPos::Display(Uint16 x, Uint16 y, Uint8 r, Uint8 g, Uint8 b)
{
    if (calc_mTripod != 0)
    {
        Font_String(x, y, "Follow", r, g, b, 0);
        Font_Number(x, y + PoseTripodXRow, mTripod->mPos.vx >> FRACBITS, r, g, b, 0);
        Font_Number(x, y + PoseTripodYRow, mTripod->mPos.vy >> FRACBITS, r, g, b, 0);
        Font_Number(x, y + PoseTripodZRow, mTripod->mPos.vz >> FRACBITS, r, g, b, 0);
    }
    else
    {
        Font_String(x, y, "Fixed", r, g, b, 0);
        Font_Number(x, y + PoseTripodXRow, mTripodPos.vx >> FRACBITS, r, g, b, 0);
        Font_Number(x, y + PoseTripodYRow, mTripodPos.vy >> FRACBITS, r, g, b, 0);
        Font_Number(x, y + PoseTripodZRow, mTripodPos.vz >> FRACBITS, r, g, b, 0);
    }
    Font_String(x, y + PoseOrientationRow, "quaternion", r, g, b, 0);
    Font_Number(x, y + PoseStickLengthRow, mStickLength, r, g, b, 0);
    Font_Number(x, y + PoseOffsetXRow, mStickOffset.vx >> FRACBITS, r, g, b, 0);
    Font_Number(x, y + PoseOffsetYRow, mStickOffset.vy >> FRACBITS, r, g, b, 0);
    Font_Number(x, y + PoseOffsetZRow, mStickOffset.vz >> FRACBITS, r, g, b, 0);
}

/**
 * Draw the headings of the tweak menu's values.
 *
 * @param x  X coordinate.
 * @param y  Y coordinate.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CamPos::DisplayLabels(Uint16 x, Uint16 y, Uint8 r, Uint8 g, Uint8 b)
{
    Font_String(x, y, "Tripod", r, g, b, 0);
    Font_String(x + 20, y + PoseTripodXRow, "x", r, g, b, 0);
    Font_String(x + 20, y + PoseTripodYRow, "y", r, g, b, 0);
    Font_String(x + 20, y + PoseTripodZRow, "z", r, g, b, 0);
    Font_String(x, y + PoseOrientationRow, "Stick O", r, g, b, 0);
    Font_String(x, y + PoseStickLengthRow, "Stick Length", r, g, b, 0);
    Font_String(x, y + PoseStickOffsetRow, "Stick Offset", r, g, b, 0);
    Font_String(x + 20, y + PoseOffsetXRow, "x", r, g, b, 0);
    Font_String(x + 20, y + PoseOffsetYRow, "y", r, g, b, 0);
    Font_String(x + 20, y + PoseOffsetZRow, "z", r, g, b, 0);
}
