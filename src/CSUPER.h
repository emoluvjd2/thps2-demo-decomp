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

    Uint32 mExtraFlags;
    Uint16 *mpCalculationOrder;
    SMatrix *mpDecompressedFrame;
    Uint16 mRoot;
    Uint8 mDecompressedAnim;
    Sint8 mDecompressedFrame;
    Sint16 mFrame;
    Uint16 mAnim;
    Uint8 mAnimMode;
    Sint16 mPingPongStart;
    Sint16 mPingPongEnd;
    Sint16 mPingPongFrame;
    /** Playback direction: -1, 0 or 1. */
    Sint8 mAnimDir;
    /** Frame at which the bounded animation stops or reverses. */
    Sint8 mTargetFrame;
    /** Second target frame, or -1 when the animation does not reverse. */
    Sint8 mTargetFrame2;
    Uint16 mFrameFrac;
    Uint8 mNumFrames;
    Uint8 mAnimFinished;
    Sint32 mAnimSpeed;
    Sint16 mOldFrame;
    Sint16 mNewFrame;
    Uint8 mOldAnim;
    Sint8 mOldAnimDir;
    Sint16 mStartFrame;
    Uint8 mShadowLights;
    struct SVECTOR *mpShadowSource;
    struct CVECTOR *mpShadowRGB;
    struct MATRIX mTransform;
    SMatrix *mpPoseBuffer;
    SJoint *mpJoints;
    SLink *mpLinks;
    Sint16 *mpHierarchy;
    Uint32 mSubObjectDisplayMask;
    Uint32 mUseAnimOrder;
    Uint8 mAnimOrder[19];
    /** Initialize the body base and animation defaults. */
    CSuper();
    /** Release the animation buffers. */
    virtual ~CSuper();
    /** Start a bounded animation sequence. */
    void RunAnim(Sint32 anim, Sint32 from, Sint32 to, Sint32 to2);
    /** Start a looping animation in the requested playback direction. */
    void CycleAnim(Sint32 animation, Sint8 direction);
    /** Set the animation step in 16.16 frames per tick. */
    void SetAnimSpeed(Sint32 speed) { mAnimSpeed = speed; }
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
    void SetAnimOrder(Uint8 modelId, Uint8 animOrder);
    /** Build the animation-order table by matching hierarchy names. */
    void CalculateAnimOrder(char **animHierarchy, Sint32 animPartCount,
                            char **modelHierarchy, Sint32 modelPartCount);
};

#endif // THPS2_CSUPER_H
