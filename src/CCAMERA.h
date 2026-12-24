#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "CVECTOR.h"
#include "CSVECTOR.h"
#include "CBODY.h"
#include "QUAT.h"

#ifndef THPS2_CCAMERA_H
#define THPS2_CCAMERA_H

/** Behaviors a camera can run each frame. */
enum ECameraMode
{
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
};

/** Direction used when cycling through camera modes. */
enum ECameraModeIncDir
{
    ASCENDING = 0,
    DESCENDING = 1,
};

/** Camera-shake magnitudes. */
enum EShakeType
{
    CAMERASHAKE_BIG = 0,
    CAMERASHAKE_MEDIUM = 1,
    CAMERASHAKE_SMALL = 2,
};

/** An animated value whose progress is read from an owning timer. */
template<class T> struct AnimParam : CClass {
    u32 *mTimer;
    T mParam;
    /** Bind the owning timer and default-construct the animated value. */
    AnimParam(u32 *t) : mTimer(t), mParam() {}
    /** Destroy the animated value, then the CClass base. */
    virtual ~AnimParam() {}
};

/** Camera tripod, lens, and focus snapshot. */
struct CamPos : CClass {
    /** Whether to derive the tripod position from the tracked body. */
    bool calc_mTripod;
    CBody *mTripod;
    CVector mTripodPos;
    /** Whether to retain the current stick orientation. */
    bool lock_mStickO;
    CQuat mStickO;
    CVector mStickOffset;
    s16 mStickLength;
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

    CamPos();
    ~CamPos();
    /** Draw this camera-pose record's tracked values. */
    void Display(u16 x, u16 y, u8 r,
                 u8 g, u8 b);
    /** Draw the shared headings for camera-pose debug values. */
    static void DisplayLabels(u16 x, u16 y,
                              u8 r, u8 g,
                              u8 b);
};

/**
 * The gameplay camera: a body that follows a tripod body and a focus body,
 * with the collision, shake, zoom and mode state its per-frame update needs.
 * The methods are implemented in CAMERA.cpp.
 */
struct CCamera : CBody {
    /** Enables the camera's tweak controls. */
    static s32 Tweaking;
    /** Selected row in the camera tweak menu. */
    static u16 TweakRow;
    /** Selected camera-position column in the camera tweak menu. */
    static u16 TweakCol;

    u16 mMikeIndex;
    CamPos mPosA;
    CamPos mLastPos;
    CamPos mCurrentPos;
    CamPos mPosB;
    u32 mCamPosDelta;
    u32 mCamPosRate;
    CBody *mTripod;
    CBody *mOldTripod;
    /** Whether the camera should calculate its tripod position. */
    bool mCalcTripod;
    CVector mOldTripodPos;
    /** Whether the focus target changed during this update. */
    bool new_focus;
    CVector mTripodPos;
    CVector mTripodPosIncrement;
    u32 mTripodTime;
    CBody *mFocus;
    /** Whether the camera should calculate its focus position. */
    bool mCalcFocus;
    CVector mOldFocusPos;
    CVector mFocusPos;
    CVector mFocusPosIncrement;
    u32 mFocusTime;
    s32 mZoom;
    u16 mZoomTime;
    s32 mZoomIncrement;
    /** Whether the camera is following a rail. */
    bool mOnRail;
    CVector mRailStart;
    CVector mRailEnd;
    s16 mPitchDamper;
    s16 mTripodPosYDamper;
    CVector mUp;
    CQuat mO;
    CQuat mDesiredO;
    CQuat mPrevO;
    CQuat mPreFocusO;
    CQuat mStoppedO;
    /** Whether mStoppedO contains a usable stopped orientation. */
    bool mStoppedOValid;
    CSVector mCamAngles;
    CVector mPosOffset;
    CVector mDesiredPos;
    CVector mDesiredFocusPos;
    s32 mCollisionRayLR;
    s32 mCollisionRayBack;
    s16 mCollisionAngLR;
    s16 mCollisionAngBack;
    s16 mCollisionBack;
    s32 saved_mCollisionRayLR;
    s32 saved_mCollisionRayBack;
    s16 saved_mCollisionAngLR;
    s16 saved_mCollisionAngBack;
    s16 saved_mCollisionBack;
    CSVector mShakeAmplitude;
    CFriction mShakeDecay;
    CSVector mShakeSpeed;
    ECameraMode mCameraMode;
    ECameraModeIncDir mCameraModeIncDir;
    s32 mBossCamSpinRate;
    u32 mTimer;
    AnimParam<CQuat> testQuat;
    s16 mColAngBuffer[8];
    s16 mPrevColAngBuffer[8];
    u8 mColCheckIndex;
    u32 mColCheckCycleCounter;
    s32 mDownDist;
    s32 mCompIntroTimer;
    /** Whether the competition-intro camera should run at increased speed. */
    bool mSpeedUpIntro;
    CVector mCompIntroEndPos;
    s32 extra_YRot;
    CVector mVFront;
    CVector mOldVFront;
    s32 prev_speed_lag_dist;
    /** Whether the camera is handling a big-air transition. */
    bool big_air;
    s32 big_air_timer;
    s32 big_air_end_timer;
    s32 big_air_mph;
    s32 new_hang_time;
    s32 in_pool_timer;
    s32 jump_acc;
    s32 jump_uptimer;
    s32 max_jump_dist;
    s32 max_jump_dist2;
    s32 jump_timer;
    s32 max_timer;
    s32 landing_timer;
    s32 landing_pos;
    s32 turn_delay_timer;
    CVector vFront;
    u32 mSpeed;
    s32 mSpeedBuffer[6];
    s16 mStoppedExtraYRot;
    VECTOR real_cam_offset;
    CQuat old_orientation;
    VECTOR old_offset;
    s32 loose_cam_timer;

    /** Attach a camera to its tripod body and register it with a mike. */
    CCamera(CBody *tripod, u16 mike_index);
    /** Detach from the camera list and release this camera's slot. */
    virtual ~CCamera();
    /** Select a camera mode. */
    void SetMode(ECameraMode mode);
    /** Track a body as the focus of the camera. */
    void SetFocus(CBody *focus);
    /** Follow a body with the camera tripod. */
    void SetTripod(CBody *tripod);
    /** Place the tripod at a fixed point and refresh the focus. */
    void SetTripodPosition(const CVector &position);
    /** Set the side collision-ray setting; zero turns the side probes off. */
    void SetCollisionRayLR(s32 ray);
    /** Store the rear collision-ray setting. */
    void SetCollisionRayBack(s32 ray);
    /** Set the left/right collision response angle. */
    void SetCollisionAngLR(s16 angle);
    /** Set the rear collision response angle. */
    void SetCollisionAngBack(s16 angle);
    /** Apply a camera-shake envelope from a world-space source. */
    void Shake(const CVector &position, EShakeType magnitude);
    /** Select a complex camera mode; not implemented. */
    void SetComplexMode(u16 mode);
    /** Copy this camera into the active render-camera record. */
    void LoadIntoMikeCamera();
    /** Rebuild tracking orientation from the followed body. */
    void ResetOrientation();
    /** Pull the camera in front of any surface between it and its focus. */
    void ReactToCollision();
    /** Move toward the desired position, slerping the orientation. */
    void MoveToDesiredPos(u32 normal_slerp);
    /** Set the camera angle over a frame count; not implemented. */
    void SetCamAngle(s16 angle, u16 frames);
    /** Set the horizontal camera distance over time; not implemented. */
    void SetCamXZDistance(u16 distance, u16 frames);
    /** Set the vertical camera distance over a frame count; not implemented. */
    void SetCamYDistance(s16 distance, u16 frames);
    /** Set the horizontal camera offset over a frame count; not implemented. */
    void SetCamXOffset(s16 offset, u16 frames);
    /** Set the vertical camera offset over a frame count; not implemented. */
    void SetCamYOffset(s16 offset, u16 frames);
    /** Set the depth camera offset over a frame count; not implemented. */
    void SetCamZOffset(s16 offset, u16 frames);
    /** Set the projection zoom over the requested frame count. */
    void SetZoom(u16 zoom, u16 time);
    /** Return the current fixed-point projection zoom. */
    s32 GetZoom();
    /** Update the camera tweak menu. */
    void TweakMenu();
    /** Update tracking, tweak controls, and shake response each frame. */
    virtual void AI();
    /** Update ordinary camera tracking. */
    void CM_Normal();
    /** Enter the competition-intro camera mode. */
    void StartCompetitionIntro();
    /** Advance the competition-intro camera mode. */
    void CM_CompetitionIntro();
    /** Return whether the competition-intro camera mode is active. */
    bool InCompetitionIntro();
    /** Update the camera without big-air tracking. */
    void CM_NoBigAir();

private:
    // Each ray has a fixed history slot. The two rear probes share one.
    enum CollisionRay { LeftRay, RightRay, DownRay, BackRay, VelocityRay };

    /** Save the current sample before casting this ray again. */
    template<CollisionRay ray>
    void SaveCollisionAngle() {
        mPrevColAngBuffer[ray] = mColAngBuffer[ray];
    }

    /** Smooth a ray's correction over its two most recent samples. */
    template<CollisionRay ray>
    s16 CollisionAngle() const {
        return (mPrevColAngBuffer[ray] + mColAngBuffer[ray]) >> 1;
    }
};

inline void CCamera::SetMode(ECameraMode mode)
{
    mCameraMode = mode;
}

inline void CCamera::SetFocus(CBody *focus)
{
    mCalcFocus = true;
    mFocus = focus;
    new_focus = true;
}

inline void CCamera::SetTripod(CBody *tripod)
{
    mCalcTripod = true;
    mTripod = tripod;
}

inline void CCamera::SetTripodPosition(const CVector &position)
{
    mCalcTripod = false;
    mTripodPos = position;
    mTripod = 0;
    new_focus = true;
}

#endif // THPS2_CCAMERA_H
