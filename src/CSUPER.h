#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "CBODY.h"
#include "MODELJOINTS.h"

#ifndef THPS2_CSUPER_H
#define THPS2_CSUPER_H

/**
 * Body with animation playback state and pose, joint and link buffers; the
 * methods are implemented in OB.cpp.
 */
struct CSuper : CBody {
    /** Model transforms selected by mExtraFlags. */
    enum ExtraFlag {
        UseSkaterRotation = 1 << 0, // Use CBruce's rotation matrix.
        Mirrored = 1 << 1           // Reverse the model's X axis.
    };
    /** Playback modes used by the CSuper frame clock. */
    enum AnimationMode {
        AnimRunToTarget,
        AnimCycle,
        AnimHold,
        AnimPingPong,
        AnimBounce
    };

    /** One frame in the 16.16 animation clock. */
    enum { AnimationFrameUnit = 1 << 16 };

    u32 mExtraFlags;
    u16 *mpCalculationOrder;
    SMatrix *mpDecompressedFrame;
    u16 mRoot;
    u8 mDecompressedAnim;
    s8 mDecompressedFrame;
    s16 mFrame;
    u16 mAnim;
    u8 mAnimMode;
    s16 mPingPongStart;
    s16 mPingPongEnd;
    s16 mPingPongFrame;
    /** Playback direction: -1, 0 or 1. */
    s8 mAnimDir;
    /** Frame at which the bounded animation stops or reverses. */
    s8 mTargetFrame;
    /** Second target frame, or -1 when the animation does not reverse. */
    s8 mTargetFrame2;
    u16 mFrameFrac;
    u8 mNumFrames;
    u8 mAnimFinished;
    s32 mAnimSpeed;
    s16 mOldFrame;
    s16 mNewFrame;
    u8 mOldAnim;
    s8 mOldAnimDir;
    s16 mStartFrame;
    u8 mShadowLights;
    struct SVECTOR *mpShadowSource;
    struct CVECTOR *mpShadowRGB;
    struct MATRIX mTransform;
    SMatrix *mpPoseBuffer;
    SJoint *mpJoints;
    SLink *mpLinks;
    s16 *mpHierarchy;
    u32 mSubObjectDisplayMask;
    u32 mUseAnimOrder;
    u8 mAnimOrder[19];
    /** Initialize the body base and animation defaults. */
    CSuper();
    /** Release the animation buffers. */
    virtual ~CSuper();
    /** Start a bounded animation sequence. */
    void RunAnim(s32 anim, s32 from, s32 to, s32 to2);
    /** Start a looping animation in the requested playback direction. */
    void CycleAnim(s32 animation, s8 direction);
    /** Set the animation step in 16.16 frames per tick. */
    void SetAnimSpeed(s32 speed) { mAnimSpeed = speed; }
    /** Save the frame reached before running the body's AI. */
    void SaveNewFrame() { mNewFrame = mFrame; }
    /** Remember the animation state left by the AI for the next update. */
    void SaveOldFrame() {
        mOldFrame = mFrame;
        mOldAnim = mAnim;
        mOldAnimDir = mAnimDir;
    }
    /** Advance the active animation by one scaled frame step. */
    void UpdateFrame();
    /** Assign one model hierarchy slot to an animation hierarchy slot. */
    void SetAnimOrder(u8 modelId, u8 animOrder);
    /** Build the animation-order table by matching hierarchy names. */
    void CalculateAnimOrder(char **animHierarchy, s32 animPartCount,
                            char **modelHierarchy, s32 modelPartCount);
};

#endif // THPS2_CSUPER_H
