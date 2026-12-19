// Shared transient-particle class declaration.
#ifndef THPS2_CFT4BIT_H
#define THPS2_CFT4BIT_H

#include "CBIT.h"
struct SAnimFrame;

/** Textured-quad (POLY_FT4) particle with animation, tint and scale state. */
struct CFT4Bit : CBit {
    short mTransDecay;
    short mScaleDecay;
    unsigned int mCodeBGR;
    struct SAnimFrame *mpPSXAnim;
    struct SAnimFrame *mpPSXFrame;
    unsigned char mBitFlags;
    unsigned char mNumFrames;
    char mFrame;
    unsigned char mFrameFrac;
    short mAnimSpeed;
    short mScale;

    /** Construct the shared textured-bit state. */
    CFT4Bit();
    ~CFT4Bit();
    /** Assign the particle's fixed-point display scale. */
    void SetScale(unsigned short scale);
    /** Enable semi-transparent primitive rendering. */
    void SetSemiTransparent();
    /** Assign the particle's RGB tint. */
    void SetTint(unsigned char r, unsigned char g, unsigned char b);
    /** Assign the per-frame transparency decay. */
    void SetTransDecay(int decay);
    /** Select an animation by name. */
    void SetAnim(char *name);
    /** Select one animation frame and reset its fractional step. */
    void SetFrame(int frame);
    /** Advance one animation frame without wrapping. */
    void IncFrame();
    /** Advance one animation frame and wrap at the animation end. */
    void IncFrameWithWrap();
    /** Select a random frame from the current animation. */
    void ChooseRandomFrame();
    /** Reduce the display scale and optionally retire the particle. */
    int Shrink(int die);
    /** Fade the particle tint and optionally retire the particle. */
    int Fade(int die);
};

#endif // THPS2_CFT4BIT_H
