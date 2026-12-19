// CAMERA.cpp -- The gameplay follow camera: tracking the skater, avoiding
// walls, shaking, zoom, the competition intro and the debug tweak menu.
// Object: CAMERA.CPP, text 0x800793D0-0x8007E614

#include "CAMERA.h"
#include "CSVECTOR.h"
#include "CFRICTION.h"
#include "CAMERASELECTION.h"
#include "CAMERATUNING.h"
#include "BODYLISTS.h"
#include "GLEVEL.h"
#include "EPHYSICSSTATE.h"
#include "QUAT.h"
#include "MAIN.h"
#include "STATS.h"
#include "BADDY.h"
#include "FRONT.h"
#include "COMPETITION.h"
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
#include "GSKATER_STATE.h"
#include "GENERATELEVEL.h"
#include "RCOSSIN.h"
#include "QUAT_API.h"

/** Rebuild the fixed-point tripod offset from a rendered camera position. */
inline void Camera_RebuildOldOffset(
    CCamera &camera, const long &positionX, const long &positionY,
    const long &positionZ) {
    camera.old_offset.vx = (positionX << 12) - camera.mTripodPos.vx;
    camera.old_offset.vy = (positionY << 12) - camera.mTripodPos.vy;
    camera.old_offset.vz = (positionZ << 12) - camera.mTripodPos.vz;
}

// Labels for the camera pose and orientation displays.
static char CameraFollowText[];
static char CameraFixedText[];
static char CameraQuaternionText[];
static char CameraTripodText[];
static char CameraXText[];
static char CameraYText[];
static char CameraZText[];
static char CameraStickOrientationText[];
static char CameraStickLengthText[];
static char CameraStickOffsetText[];
static char CameraPoseAText[];
static char CameraPoseBText[];

/** Rear steering uses this fixed angle even when the probe setting changes. */
enum { DefaultRearAngle = 1384 };

/** Below this speed the camera can settle on a fixed orientation. */
enum { StoppedSpeedLimit = 4 };

/** CItem::mType of a camera. */
enum { CameraItemType = 99 };

/** Frames since the skater left a pool, when it has not been in one. */
enum { NotInPoolFrames = 1000 };

/**
 * Beyond this alignment with the vertical, the world up axis cannot give a
 * fixed camera its side axis.
 */
enum { SteepViewDot = 4064 };

/**
 * Alignment of the skater's up axis with the world's below which it is in a
 * pool, and of its travel with its own up axis above which it is not.
 */
enum { PoolDotLimit = 3572, FrontDotLimit = 2000 };

/** Viewport zoom without magnification. */
enum { UnitZoom = 256 };

/**
 * Share of the remaining turn that the camera makes in one frame, in
 * 4096ths: when following, when settled or late in a jump, at the peak of
 * a big air, and when looking along a fixed tripod.
 */
enum {
    FollowBlend = 311,
    SettledBlend = 151,
    BigAirBlend = 222,
    TripodBlend = 2047
};

/** Trailing-camera distance, pitch and height offset. */
int camDist = 658;
int camPitch = 54;
int camYOffset = -220;

/*
 * Camera distance, angle and offset adjustment state.  MAIN.SYM records all
 * sixteen statics from camXZDistDelta to camZOffsetDeltaTimer, but no function
 * in this file refers to any of them; Mick_CameraTweak is the one in use.
 */
static int camXZDistDelta;
static int camXZDistDeltaTimer = 0;
static int camYDist = -212;
static int camYDistDelta;
static int camYDistDeltaTimer = 0;
static int camAngleDelta;
static int camAngleDeltaTimer;
static int camAngleTarget;
static int camXOffset = 0;
static int camXOffsetDelta;
static int camXOffsetDeltaTimer = 0;
static int camYOffsetDelta;
static int camYOffsetDeltaTimer = 0;
static int camZOffset = 0;
static int camZOffsetDelta;
static int camZOffsetDeltaTimer = 0;
static int Mick_CameraTweak = 0;
int Camera_Preset = 2;

// Camera positions and focus points in 20.12 world coordinates.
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
static CSVector BigShakeAmp(25, 0, 50);
static CSVector MediumShakeAmp(0, 0, 30);
static CSVector SmallShakeAmp(0, 0, 25);
static CFriction LandShakeDecay(3, 0, 3);
static CSVector LandShakeSpeed(600, 0, 600);
static CVector UpDownPosition(0, -110 * ONE, 0);

/** Camera presets and their display names. */
SPresetCamera Presets[5] = {
    {-2000, 654, 6786, "Very Far"},
    {-268, 0, 946, "Far"},
    {-140, 118, 386, "Default"},
    {-60, 80, 202, "Close"},
    {-124, 0, 0, "Headshot"},
};

/** Test quaternions. */
CQuat testquat;
CQuat testquat2;
CQuat testquat3;

/** Render-camera storage shared by gameplay and rendering code. */
SCamera MikeCamera[2] = {};

/** Scratch basis matrix converted into the camera's orientation quaternion. */
MATRIX tm = {};

/** State of the camera's random number generator. */
static int RandSeed;
static int RandA;
static int RandB;

// Functions

/**
 * Seeds the random number generator and resets its two mixing terms to
 * their starting constants.
 *
 * Address:   0x800793D0
 * Camera_InitialRand(int)
 *
 * @param a Initial seed.
 */
void Camera_InitialRand(int a) {
    RandSeed = a;
    RandA = 0x12b9b0a1;
    RandB = 0x0aa2fb3f;
}

/** Access skater-specific state when the camera is following a player. */
static inline CBruce &Camera_Skater(CBody *tripod) {
    return static_cast<CBruce &>(*tripod);
}

/**
 * Construct a gameplay camera around a tripod body and controller index.
 *
 * @param tripod Body whose position and controller drive the camera.
 * @param mike_index Initial rendered-camera slot; corrected from the tripod's pad.
 */
CCamera::CCamera(struct CBody *tripod, Uint16 mike_index)
    : mMikeIndex(mike_index),
      mTripod(tripod),
      mCalcTripod(true),
      new_focus(false),
      mFocus(tripod),
      mCalcFocus(true),
      mZoom(192),
      mOnRail(false),
      mPitchDamper(0),
      mTripodPosYDamper(0),
      mCollisionRayLR(-1),
      mCollisionRayBack(-1),
      mCollisionAngLR(512),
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
      loose_cam_timer(0) {
    real_cam_offset.vx = 0;
    real_cam_offset.vy = 0;
    real_cam_offset.vz = 0;

    // Determine mike index from the tripod's control block
    SControl *ctrl = Camera_Skater(mTripod).mPad;
    if (ctrl == &Pad[0]) {
        mMikeIndex = 0;
    } else if (ctrl == &Pad[1]) {
        mMikeIndex = 1;
    } else {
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
    mType = CameraItemType;

    Camera_Preset = 2;
    camDist = Presets[Camera_Preset].Dist;
    camPitch = Presets[Camera_Preset].Pitch;
    camYOffset = Presets[Camera_Preset].YOffset;
    mFlags = 1;

    LoadIntoMikeCamera();

    // Attach to camera list
    AttachTo(&CameraList);

    NumCameras++;
    mRMinor = 0;
    mCBodyFlags &= ~SuspendByDistance;
}

/**
 * Detach this camera from the camera list and release its slot.
 *
 * Address:   0x800796CC
 * CCamera::~CCamera()
 */
CCamera::~CCamera() {
    DeleteFrom(&CameraList);
    NumCameras--;
}

/**
 * Sets the camera's side collision ray setting; while it is nonzero the
 * camera probes to its left and right for walls.  Level trigger commands
 * call this.
 *
 * Address:   0x80079794
 * CCamera::SetCollisionRayLR(int)
 *
 * @param r  Side collision ray setting; zero turns the side probes off.
 */
void CCamera::SetCollisionRayLR(int r) {
    mCollisionRayLR = r;
}

/**
 * Stores the camera's rear collision ray setting.  Level trigger commands
 * call this.
 *
 * Address:   0x8007979C
 * CCamera::SetCollisionRayBack(int)
 *
 * @param r  Rear collision ray setting.
 */
void CCamera::SetCollisionRayBack(int r) {
    mCollisionRayBack = r;
}

/**
 * Sets the angle that scales how far the camera turns away from a wall hit
 * by a side collision ray.  Level trigger commands call this.
 *
 * Address:   0x800797A4
 * CCamera::SetCollisionAngLR(short)
 *
 * @param a Left/right collision response angle.
 */
void CCamera::SetCollisionAngLR(Sint16 a) {
    mCollisionAngLR = a;
}

/**
 * Stores the camera's rear collision response angle.  Level trigger commands
 * call this.
 *
 * Address:   0x800797AC
 * CCamera::SetCollisionAngBack(short)
 *
 * @param a Rear collision response angle.
 */
void CCamera::SetCollisionAngBack(Sint16 a) {
    mCollisionAngBack = a;
}

/**
 * Tells every body in a list about a camera shake by setting input flag 2
 * on each one.  The position and magnitude are not examined.
 *
 * Address:   0x800797B4
 * SendShake(const CVector &, CBody *, EShakeType)
 *
 * @param pos  Position of the shake; not read.
 * @param pOb  First body in the list.
 * @param ShakeMagnitude Shake magnitude; not read.
 */
static void SendShake(
    const CVector &pos, CBody *pOb, EShakeType ShakeMagnitude) {
    while (pOb) {
        pOb->mInputFlags = pOb->mInputFlags | 2;
        pOb = (CBody *)pOb->mNextItem;
    }
}

/** Set the local shake envelope for a recognized landing strength. */
static inline void Camera_SetShake(CCamera &camera, EShakeType magnitude) {
    switch (magnitude) {
    case CAMERASHAKE_BIG:
        camera.mShakeAmplitude = BigShakeAmp;
        break;
    case CAMERASHAKE_MEDIUM:
        camera.mShakeAmplitude = MediumShakeAmp;
        break;
    case CAMERASHAKE_SMALL:
        camera.mShakeAmplitude = SmallShakeAmp;
        break;
    default:
        return;
    }

    camera.mShakeDecay = LandShakeDecay;
    camera.mShakeSpeed = LandShakeSpeed;
}

/**
 * Start a landing shake and notify both object lists. Unrecognized
 * magnitudes leave the camera unchanged and still reach both lists.
 *
 * Address:   0x800797E4
 * CCamera::Shake(const CVector &, EShakeType)
 *
 * @param pos  World-space source of the shake.
 * @param ShakeMagnitude Requested camera-shake envelope.
 */
void CCamera::Shake(
    const CVector &pos, EShakeType ShakeMagnitude) {
    Camera_SetShake(*this, ShakeMagnitude);
    SendShake(pos, BaddyList, ShakeMagnitude);
    SendShake(pos, EnvironmentalObjectList, ShakeMagnitude);
}

/**
 * Selects a complex camera mode; not implemented, so this does nothing.
 *
 * Address:   0x80079908
 * CCamera::SetComplexMode(unsigned short)
 *
 * @param mode Requested complex camera mode.
 */
void CCamera::SetComplexMode(Uint16 mode) {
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
 *
 * Address:   0x80079910
 * CCamera::LoadIntoMikeCamera(void)
 */
void CCamera::LoadIntoMikeCamera() {
    VECTOR v;

    if (Camera_Skater(mTripod).mPhysicsState ==
        PHYSICS_IN_WALLRIDE) {
        MikeCamera[Camera_CurrentMikeCamera].Position.vx =
            (mTripodPos.vx + old_offset.vx) >> 12;
        MikeCamera[Camera_CurrentMikeCamera].Position.vy =
            (mTripodPos.vy + old_offset.vy) >> 12;
        MikeCamera[Camera_CurrentMikeCamera].Position.vz =
            (mTripodPos.vz + old_offset.vz) >> 12;

        mO = old_orientation;
    } else {
        MikeCamera[Camera_CurrentMikeCamera].Position.vx =
            (mPos.vx + real_cam_offset.vx) >> 12;
        MikeCamera[Camera_CurrentMikeCamera].Position.vy =
            (mPos.vy + real_cam_offset.vy) >> 12;
        MikeCamera[Camera_CurrentMikeCamera].Position.vz =
            (mPos.vz + real_cam_offset.vz) >> 12;

        old_orientation = mO;
        Camera_RebuildOldOffset(
            *this,
            MikeCamera[Camera_CurrentMikeCamera].Position.vx,
            MikeCamera[Camera_CurrentMikeCamera].Position.vy,
            MikeCamera[Camera_CurrentMikeCamera].Position.vz);
    }

    MikeCamera[Camera_CurrentMikeCamera].Focus.vx =
        (mFocusPos.vx + Camera_CamOffset.vx) >> 12;
    MikeCamera[Camera_CurrentMikeCamera].Focus.vy =
        (mFocusPos.vy + Camera_CamOffset.vy) >> 12;
    MikeCamera[Camera_CurrentMikeCamera].Focus.vz =
        (mFocusPos.vz + Camera_CamOffset.vz) >> 12;

    QToM(
        mO,
        MikeCamera[Camera_CurrentMikeCamera].Transform);
    TransMatrix(
        &MikeCamera[Camera_CurrentMikeCamera].Transform,
        &MikeCamera[Camera_CurrentMikeCamera].Position);
}

/**
 * Rebuilds the camera's forward/up state from the followed body, resets the
 * position history, and pushes the refreshed orientation into MikeCamera.
 *
 * Address:   0x80079B94
 * CCamera::ResetOrientation(void)
 */
void CCamera::ResetOrientation() {
    VECTOR vtemp1;
    VECTOR vtemp2;
    CBruce *pBruce = static_cast<CBruce *>(mTripod);

    setVector(&vtemp1, 0, 0, -ONE);
    ApplyMatrixLV(
        &pBruce->mRotationMatrix,
        &vtemp1, &vtemp2);

    copyVector(&vFront, &vtemp2);

    mOldVFront = vFront << 12;
    mVFront = mOldVFront;

    mTripodPos = mTripod->mPos;
    mOldTripodPos = mTripodPos;

    Camera_CurrentMikeCamera = mMikeIndex;

    CM_Normal();

    mStoppedO = mPrevO = mO = mDesiredO;
    mStoppedOValid = true;

    LoadIntoMikeCamera();
}

/**
 * Measure alignment in either direction. The sign-mask expression in
 * these camera tests evaluates the same fixed-point dot product three times.
 * Pass vector names so each call reads the same pair.
 */
#define CAMERA_ABS_DOT(a, b)                               \
    Sint32(Uint32(Mips_CVecDotProd(&(a), &(b)) ^           \
                  (Mips_CVecDotProd(&(a), &(b)) >> 31)) -  \
           (Mips_CVecDotProd(&(a), &(b)) >> 31))

/** Aim the left probe two camera distances along the negative local X axis. */
#define CAMERA_SET_LEFT_RAY(vector, distance)                               \
    do {                                                                    \
        (vector).vx = 0u - 2u * (distance) * ONE;                           \
        (vector).vy = (vector).vz = 0;                                      \
    } while (0)

/** Reverse the side ray, including the most negative coordinate. */
static inline void Camera_OppositeRay(VECTOR &right, const VECTOR &left) {
    setVector(&right, 0u - left.vx, 0u - left.vy, 0u - left.vz);
}

/** Convert a trailing distance to a negative local Z coordinate in 20.12. */
static inline int Camera_BackOffset(Uint32 distance) {
    return 0u - distance * ONE;
}

/**
 * Offset the midpoint of the camera and tripod along one axis.
 * Both additions wrap at 32 bits. The signed shift rounds down.
 */
static inline int Camera_SideEnd(Uint32 camera, Uint32 tripod, Uint32 offset) {
    const Sint32 sum = camera + tripod;
    return (sum >> 1) + offset;
}

/**
 * Return the obstructed fraction of a ray in 20.12 fixed point.
 * The unsigned distance lets the numerator wrap before signed division.
 */
static inline int Camera_CollisionRatio(int length, Uint32 distance) {
    const Sint32 blocked = (length - distance) * ONE;
    return blocked / length;
}

/** Mark this query as a camera ray while testing the current zone. */
static inline void Camera_CheckCollision(SLineInfo &line_info) {
    CameraCollisionCheck = 1;
    M3dZone_LineToItem(&line_info, 1);
    CameraCollisionCheck = 0;
}

/**
 * Probe the camera's collision rays and apply orientation corrections.
 * The camera's desired orientation and collision history are updated.
 *
 * Address:   0x80079D3C
 * CCamera::ReactToCollision(void)
 */
void CCamera::ReactToCollision() {
    enum { RatioShift = 12 };
    enum { DownClearance = 120 };
    const Uint32 DownProbeLength = 3000 * ONE;
    enum { RearSpread = 100 * ONE };
    // Square in an unsigned word to preserve 32-bit wraparound. Shift
    // the result as signed except for the two rear probes. A hit at the origin
    // yields 512 angle units on the down ray and 256 on the velocity ray.
    enum { DownAngleShift = 15, VelocityAngleShift = 16 };
    enum { AirborneDownAngle = 512, InvisibleDownAngle = 300 };
    enum { CollisionStartTick = 13, StoppedDotLimit = 1900 };
    // Fixed-point weights for acquiring and updating the stopped orientation.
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

    if (GamePaused != 0) {
        return;
    }
    if (GameFrozen != 0) {
        return;
    }
    if (mTimer < CollisionStartTick) {
        return;
    }

    QToM(mDesiredO, m);

    // Cycle through the left, right and downward probes.
    ++mColCheckIndex;
    if (mColCheckIndex > DownRay) {
        mColCheckIndex = LeftRay;
        ++mColCheckCycleCounter;
    }

    if (mColCheckIndex == DownRay) {
        SaveCollisionAngle<DownRay>();
        // Both ends of the downward probe start at the same position.
        {
            int _x = mPos.vx;
            int _y = mPos.vy;
            int _z = mPos.vz;
            setVector(&line_info.StartCoords, _x, _y, _z);
            setVector(&line_info.EndCoords, _x, _y, _z);
        }
        line_info.EndCoords.vy += DownProbeLength;
        M3dColij_InitLineInfo(&line_info);
        line_info.RecordTriggerZoneHits = 0;
        M3dZone_LineToItem(&line_info, 1);

        if (line_info.pItem != 0) {
            mDownDist = line_info.Distance;
            if (line_info.Distance < DownClearance) {
                const Uint32 distance = line_info.Distance;
                const Sint32 blocked = (DownClearance - distance) * ONE;
                int ratio = blocked / DownClearance;
                const Uint32 obstruction = ratio;
                int ang = obstruction * obstruction;
                ang >>= DownAngleShift;
                mColAngBuffer[DownRay] = ang;
            } else {
                mColAngBuffer[DownRay] = 0;
            }
        } else {
            if (Camera_Skater(mTripod).mPhysicsState == PHYSICS_IN_AIR) {
                mColAngBuffer[DownRay] = AirborneDownAngle;
            } else {
                mColAngBuffer[DownRay] = mPrevColAngBuffer[DownRay];
            }
            mDownDist = -1;
        }

        if (Camera_Skater(mTripod).mPhysicsState ==
            PHYSICS_ON_INVISIBLE) {
            setVector(&vTemp, 0, 2u * Camera_CamDist * ONE, 0);
            ApplyMatrixLV(&m, &vTemp, &vBack);

            const Uint32 startX = mPos.vx;
            const Uint32 startY = mPos.vy;
            const Uint32 startZ = mPos.vz;
            setVector(&line_info.StartCoords, startX, startY, startZ);
            setVector(&line_info.EndCoords,
                startX + vBack.vx, startY + vBack.vy, startZ + vBack.vz);
            M3dColij_InitLineInfo(&line_info);
            line_info.RecordTriggerZoneHits = 0;
            Camera_CheckCollision(line_info);
            mColAngBuffer[DownRay] = 0;

            if (line_info.pItem != 0) {
                if (line_info.Length == 0) {
                    line_info.Length = 1;
                }
                const Uint32 obstruction = Camera_CollisionRatio(
                    line_info.Length, line_info.Distance);
                int ratio = obstruction * obstruction;
                const Uint32 weight = ratio >> RatioShift;
                int ang = InvisibleDownAngle;
                ang *= weight;
                ang >>= RatioShift;
                mColAngBuffer[DownRay] += ang;
                mDownDist = line_info.Distance;
            } else {
                mDownDist = Camera_CamDist;
            }
        }
    }

    CAMERA_SET_LEFT_RAY(vTemp, Camera_CamDist);
    ApplyMatrixLV(&m, &vTemp, &vLeft);
    Camera_OppositeRay(vRight, vLeft);

    // Odd cycles cast from the camera. Even cycles cast from the tripod
    // toward the midpoint between the two positions plus the side offset.
    if (mCollisionRayLR != 0) {
        if (mColCheckIndex == LeftRay) {
            SaveCollisionAngle<LeftRay>();
            if ((mColCheckCycleCounter & 1) != 0) {
                const Uint32 startX = mPos.vx;
                const Uint32 startY = mPos.vy;
                const Uint32 startZ = mPos.vz;
                setVector(&line_info.StartCoords, startX, startY, startZ);
                setVector(&line_info.EndCoords,
                    startX + vLeft.vx, startY + vLeft.vy, startZ + vLeft.vz);
            } else {
                copyVector(&line_info.StartCoords, &mTripodPos);
                setVector(&line_info.EndCoords,
                    Camera_SideEnd(mPos.vx, mTripodPos.vx, vLeft.vx),
                    Camera_SideEnd(mPos.vy, mTripodPos.vy, vLeft.vy),
                    Camera_SideEnd(mPos.vz, mTripodPos.vz, vLeft.vz));
            }
            M3dColij_InitLineInfo(&line_info);
            line_info.RecordTriggerZoneHits = 0;
            Camera_CheckCollision(line_info);
            mColAngBuffer[LeftRay] = 0;
            if (line_info.pItem != 0) {
                if (line_info.Length == 0) {
                    line_info.Length = 1;
                }
                const Uint32 obstruction = Camera_CollisionRatio(
                    line_info.Length, line_info.Distance);
                int ratio = obstruction * obstruction;
                const Uint32 weight = ratio >> RatioShift;
                int ang = mCollisionAngLR * weight;
                ang >>= RatioShift;
                mColAngBuffer[LeftRay] = ang;
            }
        }

        if (mColCheckIndex == RightRay) {
            SaveCollisionAngle<RightRay>();
            if ((mColCheckCycleCounter & 1) != 0) {
                const Uint32 startX = mPos.vx;
                const Uint32 startY = mPos.vy;
                const Uint32 startZ = mPos.vz;
                setVector(&line_info.StartCoords, startX, startY, startZ);
                setVector(&line_info.EndCoords,
                    startX + vRight.vx, startY + vRight.vy, startZ + vRight.vz);
            } else {
                copyVector(&line_info.StartCoords, &mTripodPos);
                setVector(&line_info.EndCoords,
                    Camera_SideEnd(mPos.vx, mTripodPos.vx, vRight.vx),
                    Camera_SideEnd(mPos.vy, mTripodPos.vy, vRight.vy),
                    Camera_SideEnd(mPos.vz, mTripodPos.vz, vRight.vz));
            }
            M3dColij_InitLineInfo(&line_info);
            line_info.RecordTriggerZoneHits = 0;
            Camera_CheckCollision(line_info);
            mColAngBuffer[RightRay] = 0;
            if (line_info.pItem != 0) {
                if (line_info.Length == 0) {
                    line_info.Length = 1;
                }
                const Uint32 obstruction = Camera_CollisionRatio(
                    line_info.Length, line_info.Distance);
                int ratio = obstruction * obstruction;
                const Uint32 weight = ratio >> RatioShift;
                int ang = mCollisionAngLR * weight;
                ang >>= RatioShift;
                mColAngBuffer[RightRay] = -ang;
            }
        }
    }

    // Cross the two rear probes behind the tripod. Each starts half a
    // spread to one side and ends a full spread on the other side.
    // Halve before reversing direction so odd offsets round consistently.
    // Each probe reads the tripod anew. Unsigned origins let the additions
    // and subtractions wrap at 32 bits, just as they do on the PS1.
    setVector(&vTemp, 0, 0, Camera_BackOffset(Camera_CamDist));
    ApplyMatrixLV(&m, &vTemp, &vBack);
    setVector(&vTemp, RearSpread, 0, 0);
    ApplyMatrixLV(&m, &vTemp, &vOffset);

    if (big_air_timer < 1) {
        if (Camera_Skater(mTripod).mPhysicsState !=
                PHYSICS_ON_INVISIBLE &&
            mCollisionBack != 0) {
            Uint32 ratioL;
            Uint32 ratioR = 0;
            int ang;
            SaveCollisionAngle<BackRay>();

            {
                const Uint32 tripodX = mTripodPos.vx;
                const Uint32 tripodY = mTripodPos.vy;
                const Uint32 tripodZ = mTripodPos.vz;
                setVector(&line_info.StartCoords,
                    tripodX + (vOffset.vx >> 1),
                    tripodY + (vOffset.vy >> 1),
                    tripodZ + (vOffset.vz >> 1));
                setVector(&line_info.EndCoords,
                    tripodX - vOffset.vx + 2u * vBack.vx,
                    tripodY - vOffset.vy + 2u * vBack.vy,
                    tripodZ - vOffset.vz + 2u * vBack.vz);
                M3dColij_InitLineInfo(&line_info);
                line_info.RecordTriggerZoneHits = 0;
                Camera_CheckCollision(line_info);
            }

            ratioL = 0;
            if (line_info.pItem != 0) {
                if (line_info.Length == 0) {
                    line_info.Length = 1;
                }
                ratioL = Camera_CollisionRatio(
                    line_info.Length, line_info.Distance);
                ratioL *= ratioL;
                ratioL >>= RatioShift;
            }

            {
                const Uint32 tripodX = mTripodPos.vx;
                const Uint32 tripodY = mTripodPos.vy;
                const Uint32 tripodZ = mTripodPos.vz;
                setVector(&line_info.StartCoords,
                    tripodX - (vOffset.vx >> 1),
                    tripodY - (vOffset.vy >> 1),
                    tripodZ - (vOffset.vz >> 1));
                setVector(&line_info.EndCoords,
                    tripodX + vOffset.vx + 2u * vBack.vx,
                    tripodY + vOffset.vy + 2u * vBack.vy,
                    tripodZ + vOffset.vz + 2u * vBack.vz);
                M3dColij_InitLineInfo(&line_info);
                line_info.RecordTriggerZoneHits = 0;
                Camera_CheckCollision(line_info);
            }

            if (line_info.pItem != 0) {
                if (line_info.Length == 0) {
                    line_info.Length = 1;
                }
                ratioR = Camera_CollisionRatio(
                    line_info.Length, line_info.Distance);
                ratioR *= ratioR;
                ratioR >>= RatioShift;
            }

            ang = DefaultRearAngle;
            if (Camera_Skater(mTripod).mPhysicsState ==
                PHYSICS_ON_RAIL) {
                ratioR = 0;
                ratioL = 0;
            }
            mColAngBuffer[BackRay] = 0;
            // Side-angle history selects the turn. If the chosen rear probe
            // missed, the other probe's hit cannot produce a new correction.
            // Each side is averaged separately. With opposite odd sums the
            // two averages add up to -1 because both shifts round down.
            if (ratioR != 0 || ratioL != 0) {
                if (CollisionAngle<RightRay>() != 0 &&
                    CollisionAngle<LeftRay>() < -CollisionAngle<RightRay>()) {
                    ang *= ratioR;
                    ang >>= RatioShift;
                    mColAngBuffer[BackRay] = -ang;
                }
                if (CollisionAngle<LeftRay>() != 0 &&
                    CollisionAngle<LeftRay>() > -CollisionAngle<RightRay>()) {
                    ang *= ratioL;
                    ang >>= RatioShift;
                    mColAngBuffer[BackRay] = ang;
                }
            } else {
                mColAngBuffer[BackRay] = 0;
            }
        }
    }

    if (big_air_timer > 0 ||
        Camera_Skater(mTripod).mPhysicsState ==
            PHYSICS_ON_INVISIBLE) {
        mColAngBuffer[BackRay] = 0;
        mPrevColAngBuffer[BackRay] = 0;
    }

    Utils_CalcUnit(vVel, mVel);
    // The ordinary three-ray cycle never selects the velocity probe.
    if (mColCheckIndex == VelocityRay) {
        SaveCollisionAngle<VelocityRay>();
        vVel *= Camera_CamDist;
        const Uint32 startX = mPos.vx;
        line_info.EndCoords.vx = startX + vVel.vx;
        const Uint32 startY = mPos.vy;
        line_info.EndCoords.vy = startY + vVel.vy;
        const Uint32 startZ = mPos.vz;
        line_info.EndCoords.vz = startZ + vVel.vz;
        copyVector(&line_info.StartCoords, &mPos);
        M3dColij_InitLineInfo(&line_info);
        line_info.RecordTriggerZoneHits = 0;
        Camera_CheckCollision(line_info);

        Utils_CalcUnit(vVel, mVel);
        Utils_CalcUnit(vStick, mTripod->mPos - mPos);
        mColAngBuffer[VelocityRay] = 0;
        if (line_info.pItem != 0) {
            if (line_info.Length == 0) {
                line_info.Length = 1;
            }
            const Uint32 obstruction = Camera_CollisionRatio(
                line_info.Length, line_info.Distance);
            int ratio = obstruction * obstruction;
            int ang = ratio >> VelocityAngleShift;
            mColAngBuffer[VelocityRay] = ang;
        }
    }

    if (CollisionAngle<DownRay>() != 0) {
        mDesiredO = mDesiredO * QFromXRot(CollisionAngle<DownRay>());
    }

    if (CollisionAngle<LeftRay>() != 0) {
        mDesiredO = mDesiredO * QFromYRot(CollisionAngle<LeftRay>());
    }

    if (CollisionAngle<RightRay>() != 0) {
        mDesiredO = mDesiredO * QFromYRot(CollisionAngle<RightRay>());
    }

    if (mColAngBuffer[VelocityRay] != 0) {
        Utils_CalcUnit(vStick, mTripod->mPos - mPos);

        gte_ldopv1(&vVel);
        gte_ldopv2(&vStick);
        gte_op0();
        gte_stlvnl(&vColCheck);
        const Uint32 velocityAngle = mColAngBuffer[VelocityRay];
        vColCheck.vx *= velocityAngle;
        vColCheck.vy *= velocityAngle;
        vColCheck.vz *= velocityAngle;

        mDesiredO *= QFromV(vColCheck);
    }

    if (CollisionAngle<BackRay>() != 0) {
        mDesiredO *= QFromYRot(CollisionAngle<BackRay>());
    }

    if (mStoppedOValid) {
        VECTOR v_temp;
        VECTOR v_temp2;
        CVector vworlddown(0, ONE, 0);
        CVector vdown;
        CVector vstop;
        MATRIX mstop;

        setVector(&v_temp, 0, ONE, 0);
        ApplyMatrixLV(&m, &v_temp, &v_temp2);
        copyVector(&vdown, &v_temp2);

        QToM(mStoppedO, mstop);
        setVector(&v_temp, 0, 0, ONE);
        ApplyMatrixLV(&mstop, &v_temp, &v_temp2);
        copyVector(&vstop, &v_temp2);

        int dot_stop = CAMERA_ABS_DOT(vdown, vstop);
        // The camera also checks world down but discards that result.
        (void)CAMERA_ABS_DOT(vworlddown, vstop);
        if (mDownDist < 0 || dot_stop > StoppedDotLimit) {
            mStoppedOValid = false;
        }
    }

    if (mSpeed < StoppedSpeedLimit ||
        mTripodPos == mOldTripodPos ||
        Camera_Skater(mTripod).mInBail != 0) {
        if (!mStoppedOValid && mDownDist >= 0) {
            Quat_Slerp(
                mO, mDesiredO, InitialStoppedBlend, mStoppedO);
            mStoppedOValid = true;
        }

        if (GState == 0) {
            if (mStoppedOValid) {
                if (CollisionAngle<LeftRay>() == 0 &&
                    CollisionAngle<RightRay>() == 0 &&
                    CollisionAngle<BackRay>() == 0) {
                    if (GenerateLevel == 0) {
                        Quat_Slerp(
                            mO, mDesiredO, ClearViewStoppedBlend,
                            mStoppedO);
                    }
                }

                mDesiredO = mStoppedO;

                if (CollisionAngle<RightRay>() != 0 &&
                    CollisionAngle<LeftRay>() == 0 &&
                    CollisionAngle<BackRay>() == 0) {
                    mDesiredO = mDesiredO *
                        QFromYRot(CollisionAngle<RightRay>());
                } else if (CollisionAngle<RightRay>() == 0 &&
                           CollisionAngle<LeftRay>() != 0 &&
                           CollisionAngle<BackRay>() == 0) {
                    mDesiredO = mDesiredO *
                        QFromYRot(CollisionAngle<LeftRay>());
                }
            }
        }
    } else {
        mStoppedOValid = false;
        mStoppedExtraYRot = 0;
    }

    if (mStoppedExtraYRot != 0) {
        mDesiredO *= QFromYRot(mStoppedExtraYRot);
    }
}

#undef CAMERA_SET_LEFT_RAY

/**
 * Move the camera toward its collision-adjusted desired position.
 *
 * Address:   0x8007B284
 * CCamera::MoveToDesiredPos(unsigned int)
 *
 * @param normal_slerp  Orientation interpolation used outside special modes.
 */
void CCamera::MoveToDesiredPos(unsigned int normal_slerp) {
    mPrevO = mO;

    if (mTripod == 0) {
        CVector U;
        CVector V;
        CVector N;
        int dot;

        Utils_CalcUnit(N, mFocusPos - mTripodPos);

        setVector(&V, 0, ONE, 0);
        dot = CAMERA_ABS_DOT(N, V);

        if (dot >= SteepViewDot) {
            setVector(&U, ONE, 0, 0);

            gte_ldopv1(&N);
            gte_ldopv2(&U);
            gte_op0();
            gte_stlvnl(&V);
            V.vx >>= 12;
            V.vy >>= 12;
            V.vz >>= 12;

            gte_ldopv1(&V);
            gte_ldopv2(&N);
            gte_op0();
            gte_stlvnl(&U);
            U.vx >>= 12;
            U.vy >>= 12;
            U.vz >>= 12;
        } else {
            gte_ldopv1(&V);
            gte_ldopv2(&N);
            gte_op0();
            gte_stlvnl(&U);
            U.vx >>= 12;
            U.vy >>= 12;
            U.vz >>= 12;

            gte_ldopv1(&N);
            gte_ldopv2(&U);
            gte_op0();
            gte_stlvnl(&V);
            V.vx >>= 12;
            V.vy >>= 12;
            V.vz >>= 12;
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

        if (new_focus != 0) {
            mO = tempO;
            new_focus = 0;
        } else {
            Quat_Slerp(
                mPrevO, tempO, TripodBlend, mO);
        }

        mPos = mTripodPos;
        return;
    }

    CVector old_pos;
    CVector Dist;
    int Spd;
    int Frames;
    int mph;
    VECTOR v1;
    VECTOR v2;
    int speed_lag_dist;
    int temptime;

    old_pos = mPos;
    Dist = mTripod->mVel;

    if (Camera_Skater(mTripod).mPhysicsState ==
            PHYSICS_ON_GROUND ||
        Camera_Skater(mTripod).mPhysicsState ==
            PHYSICS_ON_RAIL) {
        for (int i = 5; i > 0; i--) {
            mSpeedBuffer[i] = mSpeedBuffer[i - 1];
        }
        // Only the magnitude enters the speed history.
        const int MaxSpeed = 100;
        if (Dist.Length() > MaxSpeed) {
            setVector(&Dist, MaxSpeed * ONE, 0, 0);
        }
        mSpeedBuffer[0] = FixedVectorLength(Dist);
    }

    Spd = 0;
    for (int i = 0; i < 6; i++) {
        Spd += mSpeedBuffer[i];
    }

    Spd /= 6;
    Frames = 2;
    mph = Spd / 34 * 60 / Frames * 3600 / 5278;
    mph >>= 12;
    mSpeed = mph;

    v1.vx = 0;
    v1.vy = 0;
    speed_lag_dist =
        (Camera_CamDist + mph * 4 + prev_speed_lag_dist) >> 1;
    prev_speed_lag_dist = speed_lag_dist;
    v1.vz = Camera_BackOffset(speed_lag_dist);

    if (turn_delay_timer >= 4) {
        CQuat wouldbeO = mDesiredO * QFromXRot(-450);
        MATRIX m;
        VECTOR v;
        VECTOR vCheck;
        SLineInfo line_info;

        v.vx = 0;
        v.vy = 0;
        v.vz = Camera_BackOffset(Camera_CamDist);
        QToM(wouldbeO, m);
        ApplyMatrixLV(&m, &v, &vCheck);

        copyVector(&line_info.StartCoords, &mTripodPos);
        setVector(&line_info.EndCoords,
            mTripodPos.vx + vCheck.vx,
            mTripodPos.vy + vCheck.vy,
            mTripodPos.vz + vCheck.vz);
        M3dColij_InitLineInfo(&line_info);
        line_info.RecordTriggerZoneHits = 0;
        CameraCollisionCheck = 1;
        M3dZone_LineToItem(&line_info, 1);
        CameraCollisionCheck = 0;

        if (line_info.pItem == 0) {
            mDesiredO = wouldbeO;
        }
    }

    if (Mick_CameraTweak == 0 &&
        ((big_air != 0 &&
          Camera_Skater(mTripod).mDoingATrick != 0) ||
         big_air_timer > 0)) {
        ReactToCollision();

        if (big_air_timer == 0) {
            big_air_mph = mph;
        }
        if (big_air_mph > 30) {
            big_air_mph = 30;
        }

        if (big_air == 0) {
            temptime = big_air_timer;
            if (temptime <= 0) {
                temptime = 0;
            } else if (big_air_end_timer == 0) {
                if (temptime >= 8) {
                    temptime = 7;
                }
                big_air_end_timer = temptime + 1;
            } else {
                temptime = big_air_end_timer - 1;
            }

            if (temptime == 0) {
                big_air_end_timer = 1;
                big_air_timer = -1;
                new_hang_time = 0;
            }
            temptime = temptime * temptime;
            --big_air_end_timer;
            int camera_lift = big_air_mph * 8000;
            Camera_CamOffset.vy +=
                (temptime * camera_lift) / 30;
            int scaled_time = temptime * 75;
            v1.vz += (big_air_mph * 8) * scaled_time;
        } else {
            big_air_end_timer = 0;
            if (big_air_timer >= 7) {
                temptime = 49;
                int camera_lift = big_air_mph * 8000;
                Camera_CamOffset.vy +=
                    (temptime * camera_lift) / 30;
                int scaled_time = temptime * 600;
                v1.vz += scaled_time * big_air_mph;
                ++new_hang_time;
            } else if (big_air_timer >= 0) {
                new_hang_time = 0;
                temptime = big_air_timer * big_air_timer;
                int camera_lift = big_air_mph * 8000;
                Camera_CamOffset.vy +=
                    (temptime * camera_lift) / 30;
                int scaled_time = temptime * 75;
                v1.vz += (big_air_mph * 8) * scaled_time;
            }
        }

        Quat_Slerp(
            mPrevO, mDesiredO, BigAirBlend, mO);
        ++big_air_timer;
    } else {
        bool loosen_up = false;
        if (loose_cam_timer > 0) {
            loosen_up = true;
            --loose_cam_timer;
        }

        mDesiredO = mDesiredO * QFromXRot(Camera_CamPitch);
        ReactToCollision();

        if (Camera_Skater(mTripod).mManIsJumping != 0) {
            if (Camera_Skater(mTripod).mPhysicsState ==
                PHYSICS_IN_AIR_STICK_TO) {
                loosen_up = true;
                loose_cam_timer = 20;
            } else if (
                Camera_Skater(mTripod).mPhysicsState ==
                PHYSICS_IN_AIR) {
                mDesiredO = mDesiredO * QFromXRot(200);
            }
        }

        if (in_pool_timer >= 2 && in_pool_timer < 20) {
            Quat_Slerp(
                mPrevO, mDesiredO, FollowBlend, mO);
        } else {
            if (loosen_up) {
                int loosen_slerp =
                    (20 - loose_cam_timer) * 13 + 51;
                Quat_Slerp(
                    mPrevO, mDesiredO, loosen_slerp, mO);
            } else {
                Quat_Slerp(
                    mPrevO, mDesiredO, normal_slerp,
                    mO);
            }
        }
    }

    if (mTimer < 12) {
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
 * Address:   0x8007BFAC
 * CCamera::SetCamAngle(short, unsigned short)
 *
 * @param y  Requested Y-axis camera angle.
 * @param frames  Number of frames over which to turn.
 */
void CCamera::SetCamAngle(Sint16 y, Uint16 frames) {
}

/**
 * Moves the camera to a horizontal distance over a number of frames; not
 * implemented, so this does nothing.
 *
 * Address:   0x8007BFB4
 * CCamera::SetCamXZDistance(unsigned short, unsigned short)
 *
 * @param dist Requested horizontal camera distance.
 * @param frames  Frame count.
 */
void CCamera::SetCamXZDistance(Uint16 dist, Uint16 frames) {
}

/**
 * Moves the camera to a vertical distance over a number of frames; not
 * implemented, so this does nothing.
 *
 * Address:   0x8007BFBC
 * CCamera::SetCamYDistance(short, unsigned short)
 *
 * @param dist Requested vertical camera distance.
 * @param frames  Frame count.
 */
void CCamera::SetCamYDistance(Sint16 dist, Uint16 frames) {
}

/**
 * Slides the camera to a horizontal offset over a number of frames; not
 * implemented, so this does nothing.
 *
 * Address:   0x8007BFC4
 * CCamera::SetCamXOffset(short, unsigned short)
 *
 * @param offset Requested horizontal camera offset.
 * @param frames  Frame count.
 */
void CCamera::SetCamXOffset(Sint16 offset, Uint16 frames) {
}

/**
 * Slides the camera to a vertical offset over a number of frames; not
 * implemented, so this does nothing.
 *
 * Address:   0x8007BFCC
 * CCamera::SetCamYOffset(short, unsigned short)
 *
 * @param offset Requested vertical camera offset.
 * @param frames  Frame count.
 */
void CCamera::SetCamYOffset(Sint16 offset, Uint16 frames) {
}

/**
 * Slides the camera to a depth offset over a number of frames; not
 * implemented, so this does nothing.
 *
 * Address:   0x8007BFD4
 * CCamera::SetCamZOffset(short, unsigned short)
 *
 * @param offset Requested depth camera offset.
 * @param frames  Frame count.
 */
void CCamera::SetCamZOffset(Sint16 offset, Uint16 frames) {
}

/**
 * Store a new zoom target immediately, or compute a per-frame zoom delta.
 *
 * Address:   0x8007BFDC
 * CCamera::SetZoom(unsigned short, unsigned short)
 *
 * @param zoom Target fixed-point projection zoom.
 * @param time Number of frames over which to interpolate.
 */
void CCamera::SetZoom(Uint16 zoom, Uint16 time) {
    mZoomTime = time;
    if (mZoomTime != 0) {
        mZoomIncrement = (zoom - mZoom) / mZoomTime;
    } else {
        mZoom = zoom;
    }
}

/**
 * Returns the camera's current projection zoom.
 *
 * Address:   0x8007C014
 * CCamera::GetZoom(void)
 *
 * @return Current fixed-point projection zoom.
 */
int CCamera::GetZoom() {
    return mZoom;
}

/** The tweak menu uses the same row order for input, labels and both poses. */
enum {
    TweakTripod, TweakTripodX, TweakTripodY, TweakTripodZ,
    TweakBlank, TweakOrientation, TweakStickLength, TweakStickOffset,
    TweakOffsetX, TweakOffsetY, TweakOffsetZ
};

/**
 * Draws the camera tweak menu and handles its controls on the second pad.
 * The two camera poses, Pos A and Pos B, are displayed side by side; Left and
 * Right pick a pose and Up and Down move between the adjustable rows.  On
 * the stick orientation row, Triangle/X, Square/Circle and R1/R2 turn the
 * selected pose's stick about X, Y and Z. On the stick length row, Triangle
 * shortens it and X lengthens it.
 *
 * Address:   0x8007C020
 * CCamera::TweakMenu(void)
 */
void CCamera::TweakMenu() {
    enum { PoseA, PoseB };
    enum { LabelsX = 100, PoseAX = 200, PoseBX = 300, TitleY = 40, ValuesY = 50 };
    enum { StickAngleStep = 10, StickLengthStep = 10 };
    const Uint8 gray = 200;

    CamPos::DisplayLabels(LabelsX, ValuesY, gray, gray, gray);
    Font_String(PoseAX, TitleY, CameraPoseAText, gray, gray, gray, 0);
    mPosA.Display(PoseAX, ValuesY, 80, 0, 0);
    Font_String(PoseBX, TitleY, CameraPoseBText, gray, gray, gray, 0);
    mPosB.Display(PoseBX, ValuesY, 80, 0, 0);

    // Move between poses with the second pad.
    if (Pad[1].Right.Triggered != 0) {
        switch (TweakCol) {
        case PoseA: TweakCol = PoseB; break;
        case PoseB: TweakCol = PoseB; break;
        }
        Pad[1].Right.Triggered = 0;
    }
    if (Pad[1].Left.Triggered != 0) {
        switch (TweakCol) {
        case PoseA: TweakCol = PoseA; break;
        case PoseB: TweakCol = PoseA; break;
        }
        Pad[1].Left.Triggered = 0;
    }

    // Skip the blank row and the Stick Offset heading.
    if (Pad[1].Down.Triggered != 0) {
        switch (TweakRow) {
        case TweakTripod: TweakRow = TweakTripodX; break;
        case TweakTripodX: TweakRow = TweakTripodY; break;
        case TweakTripodY: TweakRow = TweakTripodZ; break;
        case TweakTripodZ: TweakRow = TweakOrientation; break;
        case TweakBlank: break;
        case TweakOrientation: TweakRow = TweakStickLength; break;
        case TweakStickLength: TweakRow = TweakOffsetX; break;
        case TweakStickOffset: break;
        case TweakOffsetX: TweakRow = TweakOffsetY; break;
        case TweakOffsetY: TweakRow = TweakOffsetZ; break;
        case TweakOffsetZ: TweakRow = TweakTripod; break;
        }
        Pad[1].Down.Triggered = 0;
    }

    if (Pad[1].Up.Triggered != 0) {
        switch (TweakRow) {
        case TweakTripod: TweakRow = TweakOffsetZ; break;
        case TweakTripodX: TweakRow = TweakTripod; break;
        case TweakTripodY: TweakRow = TweakTripodX; break;
        case TweakTripodZ: TweakRow = TweakTripodY; break;
        case TweakBlank: break;
        case TweakOrientation: TweakRow = TweakTripodZ; break;
        case TweakStickLength: TweakRow = TweakOrientation; break;
        case TweakStickOffset: break;
        case TweakOffsetX: TweakRow = TweakStickLength; break;
        case TweakOffsetY: TweakRow = TweakOffsetX; break;
        case TweakOffsetZ: TweakRow = TweakOffsetY; break;
        }
        Pad[1].Up.Triggered = 0;
    }

    // The column starts at PoseA. Only the two switches above change it.
    CamPos *cp;
    switch (TweakCol) {
    case PoseA:
        cp = &mPosA;
        break;
    case PoseB:
        cp = &mPosB;
        break;
    }
    if (Pad[1].Triangle.Pressed != 0) {
        switch (TweakRow) {
        case TweakOrientation:
            cp->mStickO = cp->mStickO * QFromXRot(StickAngleStep);
            break;
        case TweakStickLength:
            cp->mStickLength -= StickLengthStep;
            break;
        }
    }

    if (Pad[1].X.Pressed != 0) {
        switch (TweakRow) {
        case TweakOrientation:
            cp->mStickO = cp->mStickO * QFromXRot(-StickAngleStep);
            break;
        case TweakStickLength:
            cp->mStickLength += StickLengthStep;
            break;
        }
    }

    if (Pad[1].Square.Pressed != 0 && TweakRow == TweakOrientation) {
        cp->mStickO = cp->mStickO * QFromYRot(-StickAngleStep);
    }

    if (Pad[1].Circle.Pressed != 0 && TweakRow == TweakOrientation) {
        cp->mStickO = cp->mStickO * QFromYRot(StickAngleStep);
    }

    if (Pad[1].RightOne.Pressed != 0 && TweakRow == TweakOrientation) {
        cp->mStickO = cp->mStickO * QFromZRot(StickAngleStep);
    }

    if (Pad[1].RightTwo.Pressed != 0 && TweakRow == TweakOrientation) {
        cp->mStickO = cp->mStickO * QFromZRot(-StickAngleStep);
    }
}

// Globals

/*
 * Initial camera pitch, distance and offset, and camera-list state.
 */
int Camera_CamPitch = 54;
int Camera_CamDist = 850;
CVector Camera_CamOffset;
int NumCameras = 0;
CBody *CameraList = 0;
unsigned int Camera_CurrentMikeCamera = 0;

/** Camera-mode diagnostic labels. */
static char CameraBigAirOverText[] = "big air over";
static char CameraBigAirText[] = "big air";
static char CameraResettingText[] = "reseting";
static char CameraRampingText[] = "ramping";
static char CameraNormalText[] = "normal";
static char CameraLooseText[] = "loose cam";

/** Nonzero while the camera tweak controls are enabled. */
int CCamera::Tweaking = 0;
/** Row and column of the tweak-menu cursor. */
unsigned short CCamera::TweakRow = 0;
unsigned short CCamera::TweakCol = 0;

/** Headings used by CCamera and CamPos's debug displays. */
static char CameraPoseAText[] = "Pos A";
static char CameraPoseBText[] = "Pos B";

/* State of CCamera::AI's debug camera tweak. */
namespace {
static int Released = 1;
static int Mick_DisplayCameraValues = 1;
static int old_GlobalZoom = UnitZoom;
static int Mick_Select_Triggered = 0;
static int Mick_Select_Released = 0;
}

/** Camera angles wrap after one turn of the 4096-entry sine table. */
enum { CameraAngleMask = 4096 - 1 };

/** Convert one axis of camera shake to a rotation at the current tick. */
static inline int Camera_ShakeAngle(Sint16 amplitude, Sint16 speed, Uint32 ticks) {
    const Uint32 phase = speed * ticks;
    return amplitude * SinCosTable[phase & CameraAngleMask].Sin / ONE;
}

/**
 * Update the active camera's tracking, tweak controls, and shake response.
 *
 * Address:   0x8007C6C4
 * CCamera::AI(void)
 */
void CCamera::AI() {
    static int old_camYOffset;
    static int old_camDist;
    static int old_camPitch;

    Camera_CurrentMikeCamera = mMikeIndex;

    if (mCalcTripod != 0) {
        mOldTripodPos = mTripodPos;
        if (new_focus != 0) {
            mTripodPos = mTripod->mPos;
        } else {
            mTripodPos =
                ((mTripod->mPos << 1) + mOldTripodPos) / 3;
        }
    }

    if (mCalcFocus != 0) {
        mOldFocusPos = mFocusPos;
        if (new_focus != 0) {
            mFocusPos = mFocus->mPos;
        } else {
            mFocusPos =
                ((mFocus->mPos << 1) + mOldFocusPos) / 3;
        }
    }

    if (Pad[0].Select.Pressed != 0) {
        if (Mick_Select_Released != 0) {
            Mick_Select_Triggered = 1;
        }
        Mick_Select_Released = 0;
    } else {
        Mick_Select_Released = 1;
    }

    if (Cheat_ScreenShots != 0 &&
        Mick_Select_Triggered != 0 &&
        Pad[0].Select.Pressed != 0) {
        Pad[1].RightOne.Triggered = 0;
        Pad[1].RightTwo.Triggered = 0;
        Mick_DisplayCameraValues = 0;
        Pad[0].LeftTwo.Triggered = 0;
        Mick_Select_Triggered = 0;
        Pad[0].Select.Triggered = 0;
        Pad[0].Start.Triggered = 0;
        Mick_CameraTweak ^= 1;
        GameFrozen = Mick_CameraTweak;

        if (Mick_CameraTweak != 0) {
            old_camYOffset = camYOffset;
            old_camDist = camDist;
            old_camPitch = camPitch;
            old_GlobalZoom = mZoom;
        }
    }

    if (Mick_CameraTweak != 0) {
        if (Pad[1].Start.Pressed != 0) {
            camYOffset = old_camYOffset;
            camDist = old_camDist;
            camPitch = old_camPitch;
            mZoom = old_GlobalZoom;
        }
        if (Pad[0].Square.Pressed != 0) {
            --mZoom;
        }
        if (Pad[0].Circle.Pressed != 0) {
            ++mZoom;
        }
        if (Pad[0].Triangle.Pressed != 0) {
            mZoom = UnitZoom;
        }
        if (Pad[1].Square.Pressed != 0) {
            extra_YRot -= 10;
        }
        if (Pad[1].Circle.Pressed != 0) {
            extra_YRot += 10;
        }
        if (Pad[1].Left.Pressed != 0) {
            camDist -= Pad[1].Select.Pressed != 0 ? 32 : 8;
        }
        if (Pad[1].Right.Pressed != 0) {
            camDist += Pad[1].Select.Pressed != 0 ? 32 : 8;
        }
        if (Pad[1].Up.Pressed != 0) {
            camPitch -= Pad[1].Select.Pressed != 0 ? 32 : 8;
        }
        if (Pad[1].Down.Pressed != 0) {
            camPitch += Pad[1].Select.Pressed != 0 ? 32 : 8;
        }
        camPitch &= CameraAngleMask;
        if (Pad[1].LeftOne.Pressed != 0) {
            camYOffset -= Pad[1].Select.Pressed != 0 ? 32 : 8;
        }
        if (Pad[1].LeftTwo.Pressed != 0) {
            camYOffset += Pad[1].Select.Pressed != 0 ? 32 : 8;
        }
    }

    Camera_CamDist = camDist;
    Camera_CamPitch = camPitch;
    setVector(&Camera_CamOffset, 0, Sint32(Uint32(camYOffset) * ONE), 0);

    if (GamePaused != 0) {
        if (Mick_CameraTweak == 0) {
            return;
        }
        CM_Normal();
        MoveToDesiredPos(FollowBlend);
        return;
    }

    ++mTimer;
    if (mZoomTime != 0) {
        --mZoomTime;
        mZoom += mZoomIncrement;
    }
    pCurrentViewport->Zoom = mZoom;

    Utils_CalcAim(mAngles, mPos, mFocusPos);

    if (Camera_Skater(mTripod).mInAirTimer != 0 &&
        mTripodPosYDamper != 0) {
        // The executable retains this diagnostic label with no code references.
        static const char jumpCompensation[] = "jump compensation";

        if (mTripod->mVel.vy < 0) {
            ++jump_uptimer;
        } else {
            --jump_uptimer;
        }
        jump_acc +=
            ((-mTripod->mVel.vy >> 12) *
             mTripodPosYDamper);
        if (jump_uptimer > 0) {
            mTripodPos.vy += jump_acc;
        }
    } else {
        jump_acc = 0;
        jump_uptimer = 0;
    }

    if (mPitchDamper != 0) {
        if (mTripod->mVel.vy < 0) {
            Camera_CamPitch -= mPitchDamper;
        }
        if (mTripod->mVel.vy > 0) {
            Camera_CamPitch -= mPitchDamper >> 1;
        }
        Camera_CamPitch &= CameraAngleMask;
    }

    switch (mCameraMode) {
    case CAMERAMODE_NORMAL:
        CM_Normal();
        break;
    case CAMERAMODE_NO_BIG_AIR:
        CM_NoBigAir();
        break;
    case CAMERAMODE_COMPETITIONINTRO:
        CM_CompetitionIntro();
        LoadIntoMikeCamera();
        return;
    default:
        break;
    }

    if (Camera_Skater(mTripod).mInBail == 0) {
        if (mTripodPos == mOldTripodPos) {
            MoveToDesiredPos(SettledBlend);
        } else if (mSpeed < StoppedSpeedLimit) {
            MoveToDesiredPos(SettledBlend);
        } else if (Camera_Skater(mTripod).mPhysicsState !=
                   PHYSICS_IN_AIR) {
            MoveToDesiredPos(FollowBlend);
        } else if (mTimer < 18) {
            MoveToDesiredPos(FollowBlend);
        } else {
            MoveToDesiredPos(SettledBlend);
        }
    } else {
        MoveToDesiredPos(FollowBlend);
    }
    Utils_CalcAim(mAngles, mPos, mFocusPos);

    if (mShakeAmplitude.vx != 0 ||
        mShakeAmplitude.vy != 0 ||
        mShakeAmplitude.vz != 0) {
        mO = QFromYRot(Camera_ShakeAngle(mShakeAmplitude.vy, mShakeSpeed.vy, TTime)) *
             mO *
             QFromXRot(Camera_ShakeAngle(mShakeAmplitude.vx, mShakeSpeed.vx, TTime)) *
             QFromZRot(Camera_ShakeAngle(mShakeAmplitude.vz, mShakeSpeed.vz, TTime));

        CSVector oldamp = mShakeAmplitude;
        if (mShakeAmplitude.vx < 0) {
            mShakeAmplitude.vx += mShakeDecay.vx;
        } else {
            mShakeAmplitude.vx -= mShakeDecay.vx;
        }
        if (mShakeAmplitude.vy < 0) {
            mShakeAmplitude.vy += mShakeDecay.vy;
        } else {
            mShakeAmplitude.vy -= mShakeDecay.vy;
        }
        if (mShakeAmplitude.vz < 0) {
            mShakeAmplitude.vz += mShakeDecay.vz;
        } else {
            mShakeAmplitude.vz -= mShakeDecay.vz;
        }

        // Clamp each component when decay carries it past zero.
        enum { SignBit = 0x8000 };
        if ((oldamp.vx ^ mShakeAmplitude.vx) & SignBit) {
            mShakeAmplitude.vx = 0;
        }
        if ((oldamp.vy ^ mShakeAmplitude.vy) & SignBit) {
            mShakeAmplitude.vy = 0;
        }
        if ((oldamp.vz ^ mShakeAmplitude.vz) & SignBit) {
            mShakeAmplitude.vz = 0;
        }
    }

    LoadIntoMikeCamera();
}

/**
 * Computes the desired orientation for the normal follow camera.  The view
 * direction follows the skater's direction of travel, but is left alone
 * while the skater barely moves or travels mostly along its up vector.  On a
 * steep surface in the invisible-surface or handplant state the camera enters
 * big air: a jump there counts a big air for the skater, and after four
 * frames the view turns to look along the world Y axis.  The direction is
 * averaged with last frame's while the tripod moves, and for the first 12
 * frames it is taken from the first skater's facing vector.  The orientation
 * is built from the direction and the skater's up vector, then turned by
 * extra_YRot.
 *
 * Address:   0x8007D138
 * CCamera::CM_Normal(void)
 */
void CCamera::CM_Normal() {
    CVector vUp;
    CVector vRight;
    CSVector ang1;
    int dot_up;
    int dot_front;
    CVector temp_vel = mTripodPos - mOldTripodPos;

    vUp = Camera_Skater(mTripod).mUp;

    CVector Down(0, ONE, 0);
    CVector Zero(0, 0, 0);

    dot_up = CAMERA_ABS_DOT(Down, vUp);

    Utils_CalcAim(ang1, Zero, temp_vel);
    CVector temp_front;
    Utils_GetVecFromMagDir(temp_front, ONE, ang1);
    dot_front = CAMERA_ABS_DOT(temp_front, vUp);

    ++in_pool_timer;
    if (dot_up < PoolDotLimit &&
        (Camera_Skater(mTripod).mPhysicsState == PHYSICS_ON_INVISIBLE ||
         Camera_Skater(mTripod).mPhysicsState == PHYSICS_IN_HANDPLANT)) {
        if (big_air == 0 &&
            Camera_Skater(mTripod).mManIsJumping != 0) {
            ++Camera_Skater(mTripod).mBigAirs;
        }

        ++turn_delay_timer;
        if (turn_delay_timer >= 4) {
            CVector U(0, ONE * ONE, 0);
            vFront = U;
        } else {
            Utils_GetVecFromMagDir(
                vFront, ONE, ang1);
        }
        big_air = true;
        in_pool_timer = 0;
    } else if ((dot_front >> 12) > FrontDotLimit ||
               temp_vel.Length() < 5) {
        turn_delay_timer = 0;
        if (dot_up < PoolDotLimit && big_air == true) {
            in_pool_timer = 0;
        }
        big_air = 0;
    } else {
        turn_delay_timer = 0;
        Utils_GetVecFromMagDir(
            vFront, ONE, ang1);
        if (dot_up < PoolDotLimit && big_air == true) {
            in_pool_timer = 0;
        }
        big_air = 0;
    }

    mOldVFront = mVFront;
    if (mTripodPos == mOldTripodPos) {
        mVFront = mOldVFront;
    } else {
        mVFront = (mOldVFront + vFront) >> 1;
    }

    if (mTimer < 12) {
        mVFront = -GSkater[0]->mFront << 12;
        mOldVFront = mVFront;
        vFront = mOldVFront;
    }

    vFront = mVFront;
    CVector U;
    CVector V;
    CVector N;
    N = vFront >> 12;
    V.vx = -vUp.vx;
    V.vy = -vUp.vy;
    V.vz = -vUp.vz;

    gte_ldopv1(&V);
    gte_ldopv2(&N);
    gte_op0();
    gte_stlvnl(&U);
    U.vx >>= 12;
    U.vy >>= 12;
    U.vz >>= 12;

    gte_ldopv1(&U);
    gte_ldopv2(&V);
    gte_op0();
    gte_stlvnl(&N);
    N.vx >>= 12;
    N.vy >>= 12;
    N.vz >>= 12;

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
 *
 * Address:   0x8007D708
 * CCamera::StartCompetitionIntro(void)
 */
void CCamera::StartCompetitionIntro() {
    mCompIntroTimer = 0;
    mCameraMode = CAMERAMODE_COMPETITIONINTRO;
    Competition_ResetMarquee();
}

/**
 * Advance the competition-intro camera and, when the intro ends, start
 * recording the run.
 *
 * Address:   0x8007D730
 * CCamera::CM_CompetitionIntro(void)
 */
void CCamera::CM_CompetitionIntro() {

    if (mCompIntroTimer == 0) {
        VECTOR v1;
        VECTOR v2;
        int speed_lag_dist;
        MATRIX m;

        mCameraMode = CAMERAMODE_NORMAL;
        GSkater[0]->mVel.vx = GSkater[0]->mFront.vx * 20;
        GSkater[0]->mVel.vy = GSkater[0]->mFront.vy * 20;
        GSkater[0]->mVel.vz = GSkater[0]->mFront.vz * 20;

        int i = 0;
        do {
            ++i;
            Ob_AI(&CameraList);
        } while (i < 10);

        GSkater[0]->mVel.vx = 0;
        GSkater[0]->mVel.vy = 0;
        speed_lag_dist = Camera_CamDist >> 1;
        GSkater[0]->mVel.vz = 0;
        mCameraMode = CAMERAMODE_COMPETITIONINTRO;

        prev_speed_lag_dist = speed_lag_dist;
        v1.vx = 0;
        v1.vy = 0;
        v1.vz = Camera_BackOffset(speed_lag_dist);

        QToM(mO, m);
        ApplyMatrixLV(&m, &v1, &v2);
        v1.vx = Camera_CamOffset.vx;
        v1.vy = Camera_CamOffset.vy;
        v1.vz = Camera_CamOffset.vz;
        ApplyMatrixLV(&m, &v1, &real_cam_offset);

        mPos.vx = mTripodPos.vx + v2.vx;
        mPos.vy = mTripodPos.vy + v2.vy;
        mCompIntroEndPos.vx = mPos.vx;
        mPos.vz = mTripodPos.vz + v2.vz;
        mCompIntroEndPos.vy = mPos.vy;
        mCompIntroEndPos.vz = mPos.vz;
    }

    /* Interpolate the orientation and position from the level's intro start
     * pose toward the end pose over the intro timer.
     */
    CQuat begin_o;
    CQuat end_o;
    CVector begin_pos;
    end_o = mDesiredO;
    begin_o = QFromYRot(Levels[GLevel].IntroStartAngY)
            * QFromXRot(Levels[GLevel].IntroStartAngX)
            * QFromZRot(Levels[GLevel].IntroStartAngZ);

    int slerp_time =
        (int)((mCompIntroTimer << 12) / 130u);
    Quat_Slerp(begin_o, end_o, slerp_time, mO);

    if (mCompIntroTimer >= 131u) {
        Video_Start(
            GSkater[0],
            VIDEO_RECORD, 1, VideoNoEndFrame);
        mCameraMode = CAMERAMODE_NORMAL;
        return;
    }

    Competition_MarqueeDisplay();
    begin_pos.vx =
        Levels[GLevel].IntroStartPosX << 12;
    begin_pos.vy =
        Levels[GLevel].IntroStartPosY << 12;
    begin_pos.vz =
        Levels[GLevel].IntroStartPosZ << 12;
    CVector offset_inc;
    offset_inc = (begin_pos - mCompIntroEndPos) / 130;
    CVector offset =
        (offset_inc * 130) -
        (mCompIntroTimer * offset_inc);

    mPos.vx = mCompIntroEndPos.vx + offset.vx;
    mPos.vy = mCompIntroEndPos.vy + offset.vy;
    mPos.vz = mCompIntroEndPos.vz + offset.vz;

    int activated = 0;
    if (Pad[0].X.Pressed != 0 || Pad[1].X.Pressed != 0) {
        activated = 1;
    }
    if (activated) {
        mSpeedUpIntro = true;
    }

    if (mSpeedUpIntro != 0) {
        mCompIntroTimer += 6;
    } else {
        mCompIntroTimer += 1;
    }
}

/**
 * Reports whether the camera is playing the competition intro.
 *
 * Address:   0x8007DC78
 * CCamera::InCompetitionIntro(void)
 *
 * @return Nonzero while competition-intro mode is active.
 */
bool CCamera::InCompetitionIntro() {
    return mCameraMode == CAMERAMODE_COMPETITIONINTRO;
}

/**
 * Computes the desired orientation for the follow camera without big-air
 * handling.  The view direction follows the tripod's direction of travel
 * unless it barely moves or travels mostly along its up vector, and is
 * averaged with last frame's while the tripod moves.  The orientation is
 * built from that direction and the tripod body's up vector (world up when
 * there is no tripod body), then turned by extra_YRot.
 *
 * Address:   0x8007DC8C
 * CCamera::CM_NoBigAir(void)
 */
void CCamera::CM_NoBigAir() {
    CVector vUp;
    CVector vRight;
    CSVector ang1;
    int dot_front;
    CVector temp_vel = mTripodPos - mOldTripodPos;

    if (mTripod == 0) {
        vUp = CVector(0, -ONE, 0);
    } else {
        vUp = Camera_Skater(mTripod).mUp;
    }

    CVector Down(0, ONE, 0);
    CVector Zero(0, 0, 0);

    int dot_up = CAMERA_ABS_DOT(Down, vUp) >> 12;

    Utils_CalcAim(ang1, Zero, temp_vel);
    CVector temp_front;
    Utils_GetVecFromMagDir(temp_front, ONE, ang1);
    dot_front = CAMERA_ABS_DOT(temp_front, vUp) >> 12;

    if (dot_front > FrontDotLimit) {
        big_air = 0;
    } else if (temp_vel.Length() < 5) {
        big_air = 0;
    } else {
        big_air = 0;
        Utils_GetVecFromMagDir(
            vFront, ONE, ang1);
    }

    mOldVFront = mVFront;
    if (mTripodPos == mOldTripodPos) {
        mVFront = mOldVFront;
    } else {
        mVFront = (mOldVFront + vFront) >> 1;
    }

    vFront = mVFront;
    CVector U;
    CVector V;
    CVector N;
    N = vFront >> 12;
    V.vx = -vUp.vx;
    V.vy = -vUp.vy;
    V.vz = -vUp.vz;

    gte_ldopv1(&V);
    gte_ldopv2(&N);
    gte_op0();
    gte_stlvnl(&U);
    U.vx >>= 12;
    U.vy >>= 12;
    U.vz >>= 12;

    gte_ldopv1(&U);
    gte_ldopv2(&V);
    gte_op0();
    gte_stlvnl(&N);
    N.vx >>= 12;
    N.vy >>= 12;
    N.vz >>= 12;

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
    big_air = 0;
}

#undef CAMERA_ABS_DOT

/**
 * Construct a camera-pose record and its embedded quaternion values.
 *
 * Address:   0x8007E0E8
 * CamPos::(void)
 */
CamPos::CamPos() {}

/**
 * Destroy a camera-pose record and its embedded quaternion values.
 *
 * Address:   0x8007E148
 * CamPos::~CamPos()
 */
CamPos::~CamPos() {}

/** Vertical pixel offsets shared by the pose labels and the two value columns. */
enum {
    PoseRowHeight = 8,
    PoseTripodXRow = TweakTripodX * PoseRowHeight,
    PoseTripodYRow = TweakTripodY * PoseRowHeight,
    PoseTripodZRow = TweakTripodZ * PoseRowHeight,
    PoseOrientationRow = TweakOrientation * PoseRowHeight,
    PoseStickLengthRow = TweakStickLength * PoseRowHeight,
    PoseStickOffsetRow = TweakStickOffset * PoseRowHeight,
    PoseOffsetXRow = TweakOffsetX * PoseRowHeight,
    PoseOffsetYRow = TweakOffsetY * PoseRowHeight,
    PoseOffsetZRow = TweakOffsetZ * PoseRowHeight
};

/**
 * Draw this camera-pose record's tracked tripod and stick values.
 * The heading reads "Follow" with the tripod body's position when the pose
 * tracks a body, or "Fixed" with its stored tripod position otherwise,
 * followed by the word "quaternion", the stick length and the stick offset.
 *
 * Address:   0x8007E18C
 * CamPos::Display(unsigned short, unsigned short, unsigned char, unsigned char, unsigned char)
 *
 * @param x  X coordinate.
 * @param y  Y coordinate of the first line.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CamPos::Display(Uint16 x, Uint16 y, Uint8 r, Uint8 g, Uint8 b) {
    if (calc_mTripod != 0) {
        Font_String(
            x, y, CameraFollowText, r, g, b, 0);
        Font_Number(
            x, y + PoseTripodXRow, mTripod->mPos.vx >> 12,
            r, g, b, 0);
        Font_Number(
            x, y + PoseTripodYRow, mTripod->mPos.vy >> 12,
            r, g, b, 0);
        Font_Number(
            x, y + PoseTripodZRow, mTripod->mPos.vz >> 12,
            r, g, b, 0);
    } else {
        Font_String(
            x, y, CameraFixedText, r, g, b, 0);
        Font_Number(
            x, y + PoseTripodXRow, mTripodPos.vx >> 12, r, g, b, 0);
        Font_Number(
            x, y + PoseTripodYRow, mTripodPos.vy >> 12, r, g, b, 0);
        Font_Number(
            x, y + PoseTripodZRow, mTripodPos.vz >> 12, r, g, b, 0);
    }
    Font_String(
        x, y + PoseOrientationRow, CameraQuaternionText, r, g, b, 0);
    Font_Number(
        x, y + PoseStickLengthRow, mStickLength, r, g, b, 0);
    Font_Number(
        x, y + PoseOffsetXRow, mStickOffset.vx >> 12, r, g, b, 0);
    Font_Number(
        x, y + PoseOffsetYRow, mStickOffset.vy >> 12, r, g, b, 0);
    Font_Number(
        x, y + PoseOffsetZRow, mStickOffset.vz >> 12, r, g, b, 0);
}

/**
 * Draw the static headings for the camera position debug readout;
 * CamPos::Display prints the matching numeric values.
 *
 * Address:   0x8007E3E8
 * CamPos::DisplayLabels(unsigned short, unsigned short, unsigned char, unsigned char, unsigned char)
 *
 * @param x  X coordinate.
 * @param y  Y coordinate.
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
void CamPos::DisplayLabels(Uint16 x, Uint16 y, Uint8 r, Uint8 g, Uint8 b) {
    Font_String(x, y, CameraTripodText, r, g, b, 0);
    const Uint16 x2 = x + 20;
    Font_String(x2, y + PoseTripodXRow, CameraXText, r, g, b, 0);
    Font_String(x2, y + PoseTripodYRow, CameraYText, r, g, b, 0);
    Font_String(x2, y + PoseTripodZRow, CameraZText, r, g, b, 0);
    Font_String(x, y + PoseOrientationRow, CameraStickOrientationText, r, g, b, 0);
    Font_String(x, y + PoseStickLengthRow, CameraStickLengthText, r, g, b, 0);
    Font_String(x, y + PoseStickOffsetRow, CameraStickOffsetText, r, g, b, 0);
    Font_String(x2, y + PoseOffsetXRow, CameraXText, r, g, b, 0);
    Font_String(x2, y + PoseOffsetYRow, CameraYText, r, g, b, 0);
    Font_String(x2, y + PoseOffsetZRow, CameraZText, r, g, b, 0);
}

short yangle = 0;

static char CameraFollowText[] = "Follow";
static char CameraFixedText[] = "Fixed";
static char CameraQuaternionText[] = "quaternion";
static char CameraTripodText[] = "Tripod";
static char CameraXText[] = "x";
static char CameraYText[] = "y";
static char CameraZText[] = "z";
static char CameraStickOrientationText[] = "Stick O";
static char CameraStickLengthText[] = "Stick Length";
static char CameraStickOffsetText[] = "Stick Offset";

// Destroys the file's static objects.
// Address:   0x8007E5EC
