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
struct CSuper : CBody
{
    /** Model transforms selected by mExtraFlags. */
    enum ExtraFlag {
        EXTRAFLAGS_USEMATRIX = 1 << 0, // Use CBruce's rotation matrix.
        EXTRAFLAGS_FLIPANIM = 1 << 1   // Reverse the model's X axis.
    };
    /** Playback modes used by the CSuper frame clock. */
    enum AnimationMode {
        ANIM_RUNSTOP,  // To the target frame, or back from it to a second one.
        CYCLE,         // Through all frames, again and again.
        ANIM_PAUSED,   // Stays at its frame.
        ANIM_PINGPONG, // Back and forth by the clock of the game.
        ANIM_LOOP      // Back and forth between the first frame and the target.
    };

    /** One frame in the 16.16 animation clock. */
    enum { AnimationFrameUnit = 1 << 16 };

    /** Nothing uses these 16 bytes. */
    Sint32 mReserved[4];
    Uint32 mExtraFlags;
    Uint8 mShadowLights;
    SVECTOR *mpShadowSource;
    CVECTOR *mpShadowRGB;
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
    /** Second target frame; the animation only turns back when it is above 0. */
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
    MATRIX mTransform;
    SMatrix *mpPoseBuffer;
    SJoint *mpJoints;
    SLink *mpLinks;
    Sint16 *mpHierarchy;
    Uint32 mSubObjectDisplayMask;
    Uint32 mUseAnimOrder;
    Uint8 mAnimOrder[19];
    /**
     * The Mirrored bit in the skater's natural stance; riding switch is any
     * time the current bit differs.
     */
    Sint32 mNaturalStance;
    /** Initialize the body base and animation defaults. */
    CSuper();
    /** Release the animation buffers. */
    virtual ~CSuper();
    /** Weight in percent with which a skater keeps his own body. */
    enum { NormalWeight = 100 };
    /** Change how thick each part of the body is, or take the change back. */
    void Fatten(Sint32 weight, Sint32 undo, Sint32 build);
    /** Frames for RunAnim: the last one, and no frame to turn back to. */
    enum { END = -1, NO_TURN_BACK = -1 };
    /** Start a bounded animation sequence. */
    void RunAnim(Sint32 anim, Sint32 from, Sint32 to, Sint32 to2);
    /** Start a looping animation in the requested playback direction. */
    void CycleAnim(Sint32 anim, Sint8 animdir);
    /** Set how many frames each update moves on at normal speed, in 16.16. */
    void SetAnimSpeed(Sint32 speed) { mAnimSpeed = speed; }
    /** Advance the active animation by one scaled frame step. */
    void UpdateFrame();
    /** Assign one model hierarchy slot to an animation hierarchy slot. */
    void SetAnimOrder(Uint8 modelId, Uint8 animOrder);
    /** Build the animation-order table by matching hierarchy names. */
    void CalculateAnimOrder(char **pAnimHierarchy, Sint32 animPartCount, char **pModelHierarchy, Sint32 modelPartCount);
};

#endif // THPS2_CSUPER_H
