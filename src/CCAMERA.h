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
    unsigned int *mTimer;
    T mParam;
    /** Bind the owning timer and default-construct the animated value. */
    AnimParam(unsigned int *t) : mTimer(t), mParam() {}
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
    short mStickLength;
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
    void Display(unsigned short x, unsigned short y, unsigned char r,
                 unsigned char g, unsigned char b);
    /** Draw the shared headings for camera-pose debug values. */
    static void DisplayLabels(unsigned short x, unsigned short y,
                              unsigned char r, unsigned char g,
                              unsigned char b);
};

/**
 * The gameplay camera: a body that follows a tripod body and a focus body,
 * with the collision, shake, zoom and mode state its per-frame update needs.
 * The methods are implemented in CAMERA.cpp.
 */
struct CCamera : CBody {
    /** Enables the camera's tweak controls. */
    static int Tweaking;
    /** Selected row in the camera tweak menu. */
    static unsigned short TweakRow;
    /** Selected camera-position column in the camera tweak menu. */
    static unsigned short TweakCol;

    unsigned short mMikeIndex;
    CamPos mPosA;
    CamPos mLastPos;
    CamPos mCurrentPos;
    CamPos mPosB;
    unsigned int mCamPosDelta;
    unsigned int mCamPosRate;
    CBody *mTripod;
    CBody *mOldTripod;
    /** Whether the camera should calculate its tripod position. */
    bool mCalcTripod;
    CVector mOldTripodPos;
    /** Whether the focus target changed during this update. */
    bool new_focus;
    CVector mTripodPos;
    CVector mTripodPosIncrement;
    unsigned int mTripodTime;
    CBody *mFocus;
    /** Whether the camera should calculate its focus position. */
    bool mCalcFocus;
    CVector mOldFocusPos;
    CVector mFocusPos;
    CVector mFocusPosIncrement;
    unsigned int mFocusTime;
    int mZoom;
    unsigned short mZoomTime;
    int mZoomIncrement;
    /** Whether the camera is following a rail. */
    bool mOnRail;
    CVector mRailStart;
    CVector mRailEnd;
    short mPitchDamper;
    short mTripodPosYDamper;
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
    int mCollisionRayLR;
    int mCollisionRayBack;
    short mCollisionAngLR;
    short mCollisionAngBack;
    short mCollisionBack;
    int saved_mCollisionRayLR;
    int saved_mCollisionRayBack;
    short saved_mCollisionAngLR;
    short saved_mCollisionAngBack;
    short saved_mCollisionBack;
    CSVector mShakeAmplitude;
    CFriction mShakeDecay;
    CSVector mShakeSpeed;
    ECameraMode mCameraMode;
    ECameraModeIncDir mCameraModeIncDir;
    int mBossCamSpinRate;
    unsigned int mTimer;
    AnimParam<CQuat> testQuat;
    short mColAngBuffer[8];
    short mPrevColAngBuffer[8];
    unsigned char mColCheckIndex;
    unsigned int mColCheckCycleCounter;
    int mDownDist;
    int mCompIntroTimer;
    /** Whether the competition-intro camera should run at increased speed. */
    bool mSpeedUpIntro;
    CVector mCompIntroEndPos;
    int extra_YRot;
    CVector mVFront;
    CVector mOldVFront;
    int prev_speed_lag_dist;
    /** Whether the camera is handling a big-air transition. */
    bool big_air;
    int big_air_timer;
    int big_air_end_timer;
    int big_air_mph;
    int new_hang_time;
    int in_pool_timer;
    int jump_acc;
    int jump_uptimer;
    int max_jump_dist;
    int max_jump_dist2;
    int jump_timer;
    int max_timer;
    int landing_timer;
    int landing_pos;
    int turn_delay_timer;
    CVector vFront;
    unsigned int mSpeed;
    int mSpeedBuffer[6];
    short mStoppedExtraYRot;
    VECTOR real_cam_offset;
    CQuat old_orientation;
    VECTOR old_offset;
    int loose_cam_timer;

    /** Attach a camera to its tripod body and register it with a mike. */
    CCamera(CBody *tripod, unsigned short mike_index);
    /** Detach from the camera list and release this camera's slot. */
    virtual ~CCamera();
    /** Set the side collision-ray setting; zero turns the side probes off. */
    void SetCollisionRayLR(int ray);
    /** Store the rear collision-ray setting. */
    void SetCollisionRayBack(int ray);
    /** Set the left/right collision response angle. */
    void SetCollisionAngLR(short angle);
    /** Set the rear collision response angle. */
    void SetCollisionAngBack(short angle);
    /** Apply a camera-shake envelope from a world-space source. */
    void Shake(const CVector &position, EShakeType magnitude);
    /** Select a complex camera mode; not implemented. */
    void SetComplexMode(unsigned short mode);
    /** Copy this camera into the active render-camera record. */
    void LoadIntoMikeCamera();
    /** Rebuild tracking orientation from the followed body. */
    void ResetOrientation();
    /** Pull the camera in front of any surface between it and its focus. */
    void ReactToCollision();
    /** Move toward the desired position, slerping the orientation. */
    void MoveToDesiredPos(unsigned int normal_slerp);
    /** Set the camera angle over a frame count; not implemented. */
    void SetCamAngle(short angle, unsigned short frames);
    /** Set the horizontal camera distance over time; not implemented. */
    void SetCamXZDistance(unsigned short distance, unsigned short frames);
    /** Set the vertical camera distance over a frame count; not implemented. */
    void SetCamYDistance(short distance, unsigned short frames);
    /** Set the horizontal camera offset over a frame count; not implemented. */
    void SetCamXOffset(short offset, unsigned short frames);
    /** Set the vertical camera offset over a frame count; not implemented. */
    void SetCamYOffset(short offset, unsigned short frames);
    /** Set the depth camera offset over a frame count; not implemented. */
    void SetCamZOffset(short offset, unsigned short frames);
    /** Set the projection zoom over the requested frame count. */
    void SetZoom(unsigned short zoom, unsigned short time);
    /** Return the current fixed-point projection zoom. */
    int GetZoom();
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
    short CollisionAngle() const {
        return (mPrevColAngBuffer[ray] + mColAngBuffer[ray]) >> 1;
    }
};

#endif // THPS2_CCAMERA_H
