// Shared transient-particle class declaration.
#ifndef THPS2_CFT4BIT_H
#define THPS2_CFT4BIT_H

#include "TYPES.h"
#include "CBIT.h"
#include "SANIMFRAME.h"

/** Textured-quad (POLY_FT4) particle with animation, tint and scale state. */
struct CFT4Bit : CBit {
    s16 mTransDecay;
    s16 mScaleDecay;
    u32 mCodeBGR;
    SAnimFrame *mpPSXAnim;
    SAnimFrame *mpPSXFrame;
    u8 mBitFlags;
    u8 mNumFrames;
    char mFrame;
    u8 mFrameFrac;
    s16 mAnimSpeed;
    s16 mScale;

    /** Construct the shared textured-bit state. */
    CFT4Bit();
    ~CFT4Bit();
    /** Assign the particle's fixed-point display scale. */
    void SetScale(u16 scale);
    /** Enable semi-transparent primitive rendering. */
    void SetSemiTransparent();
    /** Assign the particle's RGB tint. */
    void SetTint(u8 r, u8 g, u8 b);
    /** Assign the per-frame transparency decay. */
    void SetTransDecay(s32 decay);
    /** Select an animation by name. */
    void SetAnim(char *name);
    /** Select one animation frame and reset its fractional step. */
    void SetFrame(s32 frame);
    /** Advance one animation frame without wrapping. */
    void IncFrame();
    /** Advance one animation frame and wrap at the animation end. */
    void IncFrameWithWrap();
    /** Select a random frame from the current animation. */
    void ChooseRandomFrame();
    /** Reduce the display scale and optionally retire the particle. */
    s32 Shrink(s32 die);
    /** Fade the particle tint and optionally retire the particle. */
    s32 Fade(s32 die);
};

#endif // THPS2_CFT4BIT_H
