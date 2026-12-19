#include <STDDEF.H>
#include <LIBGTE.H>
#include "CBODY.h"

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

    unsigned int mExtraFlags;
    unsigned short *mpCalculationOrder;
    struct SMatrix *mpDecompressedFrame;
    unsigned short mRoot;
    unsigned char mDecompressedAnim;
    signed char mDecompressedFrame;
    short mFrame;
    unsigned short mAnim;
    unsigned char mAnimMode;
    short mPingPongStart;
    short mPingPongEnd;
    short mPingPongFrame;
    /** Playback direction: -1, 0 or 1. */
    signed char mAnimDir;
    /** Frame at which the bounded animation stops or reverses. */
    signed char mTargetFrame;
    /** Second target frame, or -1 when the animation does not reverse. */
    signed char mTargetFrame2;
    unsigned short mFrameFrac;
    unsigned char mNumFrames;
    unsigned char mAnimFinished;
    int mAnimSpeed;
    short mOldFrame;
    short mNewFrame;
    unsigned char mOldAnim;
    signed char mOldAnimDir;
    short mStartFrame;
    unsigned char mShadowLights;
    struct SVECTOR *mpShadowSource;
    struct CVECTOR *mpShadowRGB;
    struct MATRIX mTransform;
    struct SMatrix *mpPoseBuffer;
    struct SJoint *mpJoints;
    struct SLink *mpLinks;
    short *mpHierarchy;
    unsigned int mSubObjectDisplayMask;
    unsigned int mUseAnimOrder;
    unsigned char mAnimOrder[19];
    /** Initialize the body base and animation defaults. */
    CSuper();
    /** Release the animation buffers. */
    virtual ~CSuper();
    /** Start a bounded animation sequence. */
    void RunAnim(int anim, int from, int to, int to2);
    /** Start a looping animation in the requested playback direction. */
    void CycleAnim(int animation, signed char direction);
    /** Advance the active animation by one scaled frame step. */
    void UpdateFrame();
    /** Assign one model hierarchy slot to an animation hierarchy slot. */
    void SetAnimOrder(unsigned char modelId, unsigned char animOrder);
    /** Build the animation-order table by matching hierarchy names. */
    void CalculateAnimOrder(char **animHierarchy, int animPartCount,
                            char **modelHierarchy, int modelPartCount);
};

#endif // THPS2_CSUPER_H
