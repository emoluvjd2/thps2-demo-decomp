#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "CVECTOR.h"
#include "CSVECTOR.h"
#include "CBODY.h"
#include "CAMERALIST.h"
#include "QUAT.h"

#ifndef THPS2_CCAMERA_H
#define THPS2_CCAMERA_H

/** Behaviors a camera can run each frame. */
enum ECameraMode {
    CAMERAMODE_NOTHING = 0,
    CAMERAMODE_NORMAL = 1,
    CAMERAMODE_NO_BIG_AIR = 2,
    CAMERAMODE_DEMO = 3,
    CAMERAMODE_START = 4,
    CAMERAMODE_FAR = 5,
    CAMERAMODE_OVERHEAD = 6,
    CAMERAMODE_FRONT = 7,
    CAMERAMODE_IDLE = 8,
    CAMERAMODE_FLYING = 9,
    CAMERAMODE_FUNKYFLYING = 10,
    CAMERAMODE_ROLLERCOASTER = 11,
    CAMERAMODE_PAN = 12,
    CAMERAMODE_ITSYLOOKDOWN = 13,
    CAMERAMODE_ITSYLOOKUP = 14,
    CAMERAMODE_LOOSE = 15,
    CAMERAMODE_USER = 16,
    CAMERAMODE_LOOKAROUND = 17,
    CAMERAMODE_UPSIDETEST = 18,
    CAMERAMODE_BOSSBEAST = 19,
    CAMERAMODE_BOSSWAR = 20,
    CAMERAMODE_BOSSTANK = 21,
    CAMERAMODE_DEBUG = 22,
    CAMERAMODE_COMPETITIONINTRO = 23,
    CAMERAMODE_DEATH = 24,
    CAMERAMODE_INVERTED_AIR = 25,
};

/** Direction used when cycling through camera modes. */
enum ECameraModeIncDir {
    ASCENDING = 0,
    DESCENDING = 1,
};

/** Camera-shake magnitudes. */
enum EShakeType {
    CAMERASHAKE_BIG = 0,
    CAMERASHAKE_MEDIUM = 1,
    CAMERASHAKE_SMALL = 2,
};

/** An animated value whose progress is read from an owning timer. */
template <class T>
struct AnimParam : CClass
{
    Uint32 *mTimer;
    T mParam;
    /** Bind the owning timer and default-construct the animated value. */
    AnimParam(Uint32 *t) : mTimer(t), mParam() {}
    /** Destroy the animated value, then the CClass base. */
    virtual ~AnimParam() {}
};

/** Camera tripod, lens, and focus snapshot. */
struct CamPos : CClass
{
    /** Whether to derive the tripod position from the tracked body. */
    bool calc_mTripod;
    CBody *mTripod;
    CVector mTripodPos;
    /** Whether to retain the current stick orientation. */
    bool lock_mStickO;
    CQuat mStickO;
    CVector mStickOffset;
    Sint16 mStickLength;
    /** Whether to calculate the lens orientation. */
    bool calc_mLenseO;
    CQuat mLenseO;
    CVector mLenseOffset;
    /** Whether to calculate the tracked focus position. */
    bool calc_mFocusPos;
    CBody *mFocus;
    CVector mFocusPos;
    CQuat mWorldO;
    CVector mWorldPos;
    MATRIX mTrans;

    /** Create a camera pose with nothing set. */
    CamPos();
    /** A camera pose has nothing to release. */
    ~CamPos();
    /** Would show the values of the pose; does nothing. */
    void Display(Uint16 x, Uint16 y, Uint8 r, Uint8 g, Uint8 b);
    /** Would show the headings of the values; does nothing. */
    static void DisplayLabels(Uint16 x, Uint16 y, Uint8 r, Uint8 g, Uint8 b);
};

/**
 * The gameplay camera: a body that follows a tripod body and a focus body,
 * with the collision, shake, zoom and mode state its per-frame update needs.
 * The methods are implemented in CAMERA.cpp.
 */
struct CCamera : CBody
{
    /** Enables the camera's tweak controls. */
    static Sint32 Tweaking;
    /** Selected row in the camera tweak menu. */
    static Uint16 TweakRow;
    /** Selected camera-position column in the camera tweak menu. */
    static Uint16 TweakCol;

    Uint16 mMikeIndex;
    CamPos mPosA;
    CamPos mLastPos;
    CamPos mCurrentPos;
    CamPos mPosB;
    Uint32 mCamPosDelta;
    Uint32 mCamPosRate;
    CBody *mTripod;
    CBody *mOldTripod;
    /** Whether the camera should calculate its tripod position. */
    bool mCalcTripod;
    CVector mOldTripodPos;
    /** Whether the focus target changed during this update. */
    bool new_focus;
    CVector mTripodPos;
    CVector mTripodPosIncrement;
    Uint32 mTripodTime;
    CBody *mFocus;
    /** Whether the camera should calculate its focus position. */
    bool mCalcFocus;
    CVector mOldFocusPos;
    CVector mFocusPos;
    CVector mFocusPosIncrement;
    Uint32 mFocusTime;
    Sint32 mZoom;
    Uint16 mZoomTime;
    Sint32 mZoomIncrement;
    /** Whether the skater is still in the air since it entered big air. */
    bool mHangtime;
    /** Whether the camera is following a rail. */
    bool mOnRail;
    CVector mRailStart;
    CVector mRailEnd;
    Sint16 mPitchDamper;
    Sint16 mTripodPosYDamper;
    CVector mUp;
    CQuat mO;
    CQuat mDesiredO;
    CQuat mPrevO;
    CQuat mPreFocusO;
    CQuat mStoppedO;
    /** Whether mStoppedO contains a usable stopped orientation. */
    bool mStoppedOValid;
    /** Whether the view goes to where the skater faces instead of moves. */
    bool mStoppedOValidSafe;
    CSVector mCamAngles;
    CVector mPosOffset;
    CVector mDesiredPos;
    CVector mDesiredFocusPos;
    Sint32 mCollisionRayLR;
    Sint32 mCollisionRayBack;
    Sint16 mCollisionAngLR;
    Sint16 mCollisionAngBack;
    Sint16 mCollisionBack;
    Sint32 saved_mCollisionRayLR;
    Sint32 saved_mCollisionRayBack;
    Sint16 saved_mCollisionAngLR;
    Sint16 saved_mCollisionAngBack;
    Sint16 saved_mCollisionBack;
    CSVector mShakeAmplitude;
    CFriction mShakeDecay;
    CSVector mShakeSpeed;
    ECameraMode mCameraMode;
    ECameraModeIncDir mCameraModeIncDir;
    Sint32 mBossCamSpinRate;
    Uint32 mTimer;
    AnimParam<CQuat> testQuat;
    Sint16 mColAngBuffer[8];
    Sint16 mPrevColAngBuffer[8];
    Uint8 mColCheckIndex;
    Uint32 mColCheckCycleCounter;
    Sint32 mDownDist;
    Sint32 mCompIntroTimer;
    /** Whether the competition-intro camera should run at increased speed. */
    bool mSpeedUpIntro;
    CVector mCompIntroEndPos;
    /** Frames since the death camera started. */
    Sint32 mDeathCamTimer;
    /** Pose the death camera starts from. */
    CVector mDeathOldPos;
    CQuat mDeathOldO;
    /** Pose the death camera moves to. */
    CVector mDeathNewPos;
    CQuat mDeathNewO;
    Sint32 extra_YRot;
    CVector mVFront;
    CVector mOldVFront;
    Sint32 prev_speed_lag_dist;
    /** Whether the camera is handling a big-air transition. */
    bool big_air;
    Sint32 big_air_timer;
    Sint32 big_air_end_timer;
    Sint32 big_air_mph;
    Sint32 new_hang_time;
    Sint32 in_pool_timer;
    Sint32 jump_acc;
    Sint32 jump_uptimer;
    Sint32 max_jump_dist;
    Sint32 max_jump_dist2;
    Sint32 jump_timer;
    Sint32 max_timer;
    Sint32 landing_timer;
    Sint32 landing_pos;
    Sint32 turn_delay_timer;
    CVector vFront;
    Uint32 mSpeed;
    enum { SpeedSampleCount = 6 };
    Sint32 mSpeedBuffer[SpeedSampleCount];
    Sint16 mStoppedExtraYRot;
    VECTOR real_cam_offset;
    CQuat old_orientation;
    VECTOR old_offset;
    Sint32 loose_cam_timer;

    /** Attach a camera to its tripod body and register it with a mike. */
    CCamera(CBody *tripod, Uint16 mike_index);
    /** Detach from the camera list and release this camera's slot. */
    virtual ~CCamera();
    /** Select a camera mode. */
    void SetMode(ECameraMode mode) { mCameraMode = mode; }
    /** Track a body as the focus of the camera. */
    void SetFocus(CBody *focus)
    {
        mCalcFocus = true;
        mFocus = focus;
        new_focus = true;
    }
    /** Look at the body that the tripod follows. */
    void LookAtTripod() { mFocus = mTripod; }
    /** Follow a body with the camera tripod. */
    void SetTripod(CBody *tripod)
    {
        mCalcTripod = true;
        mTripod = tripod;
    }
    /** Place the tripod at a fixed point and refresh the focus. */
    void SetTripodPosition(const CVector &position)
    {
        mCalcTripod = false;
        mTripodPos = position;
        mTripod = 0;
        new_focus = true;
    }
    /** Set the side collision-ray setting; zero turns the side probes off. */
    void SetCollisionRayLR(Sint32 r);
    /** Store the rear collision-ray setting. */
    void SetCollisionRayBack(Sint32 r);
    /** Set the left/right collision response angle. */
    void SetCollisionAngLR(Sint16 a);
    /** Set the rear collision response angle. */
    void SetCollisionAngBack(Sint16 a);
    /** Apply a camera-shake envelope from a world-space source. */
    void Shake(const CVector &pos, EShakeType ShakeMagnitude);
    /** Select a complex camera mode; not implemented. */
    void SetComplexMode(Uint16 mode);
    /** Copy this camera into the active render-camera record. */
    void LoadIntoMikeCamera();
    /** Rebuild tracking orientation from the followed body. */
    void ResetOrientation();
    /** Pull the camera in front of any surface between it and its focus. */
    void ReactToCollision();
    /** Turn toward the desired orientation and place the camera behind the skater. */
    void MoveToDesiredPos(Uint32 normal_slerp);
    /** Set the camera angle over a frame count; not implemented. */
    void SetCamAngle(Sint16 y, Uint16 frames);
    /** Set the horizontal camera distance over time; not implemented. */
    void SetCamXZDistance(Uint16 dist, Uint16 frames);
    /** Set the vertical camera distance over a frame count; not implemented. */
    void SetCamYDistance(Sint16 dist, Uint16 frames);
    /** Set the horizontal camera offset over a frame count; not implemented. */
    void SetCamXOffset(Sint16 offset, Uint16 frames);
    /** Set the vertical camera offset over a frame count; not implemented. */
    void SetCamYOffset(Sint16 offset, Uint16 frames);
    /** Set the depth camera offset over a frame count; not implemented. */
    void SetCamZOffset(Sint16 offset, Uint16 frames);
    /** Set the projection zoom over the requested frame count. */
    void SetZoom(Uint16 zoom, Uint16 time);
    /** Set how far the pitch turns in a frame while the tripod rises; half as far while it falls. */
    void SetPitchDamper(Sint16 d) { mPitchDamper = d; }
    /** Set how strongly the tripod's rise in a jump is taken back from its height. */
    void SetTripodPosYDamper(Sint16 d) { mTripodPosYDamper = d; }
    /** Return the current fixed-point projection zoom. */
    Sint32 GetZoom();
    /** Update the camera tweak menu. */
    void TweakMenu();
    /** Update tracking, tweak controls, and shake response each frame. */
    virtual void AI();
    /** Update ordinary camera tracking. */
    void CM_Normal();
    /** Enter the competition-intro camera mode. */
    void StartCompetitionIntro();
    /** Put the camera behind a skater that was put back at its safe place. */
    void StartDeathCam();
    /** Turn the death camera to its end orientation while it closes in on the end position. */
    void CM_Death();
    /** Advance the competition-intro camera mode. */
    void CM_CompetitionIntro();
    /** Return whether the competition-intro camera mode is active. */
    bool InCompetitionIntro();
    /** Update the camera without big-air tracking. */
    void CM_NoBigAir();

private:
    // Each ray has a fixed history slot. The two rear probes share one. COLCHECK_VARI goes the
    // way that the camera moves.
    enum CollisionRay { COLCHECK_LEFT, COLCHECK_RIGHT, COLCHECK_DOWN, COLCHECK_BACK, COLCHECK_VARI };

    /** Save the current sample before casting this ray again. */
    void SavePrevColCheck(CollisionRay ray) { mPrevColAngBuffer[ray] = mColAngBuffer[ray]; }

    /** Smooth a ray's correction over its two most recent samples. */
    Sint16 GetAvgColAng(CollisionRay ray) const { return (mPrevColAngBuffer[ray] + mColAngBuffer[ray]) >> 1; }
};

/** First camera of the game, or null before it is made. */
#define CAMERA_FIRST ((CCamera *)CameraList)

#endif // THPS2_CCAMERA_H
