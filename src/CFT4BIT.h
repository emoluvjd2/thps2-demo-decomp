// Shared transient-particle class declaration.
#ifndef THPS2_CFT4BIT_H
#define THPS2_CFT4BIT_H

#include "TYPES.h"
#include "CBIT.h"
#include "SANIMFRAME.h"

/** Textured-quad (POLY_FT4) particle with animation, tint and scale state. */
struct CFT4Bit : CBit {
    Sint16 mTransDecay;
    Sint16 mScaleDecay;
    Uint32 mCodeBGR;
    SAnimFrame *mpPSXAnim;
    SAnimFrame *mpPSXFrame;
    Uint8 mBitFlags;
    Uint8 mNumFrames;
    char mFrame;
    Uint8 mFrameFrac;
    Sint16 mAnimSpeed;
    Sint16 mScale;

    /** Construct the shared textured-bit state. */
    CFT4Bit();
    ~CFT4Bit();
    /** Assign the particle's fixed-point display scale. */
    void SetScale(Uint16 scale);
    /** Enable semi-transparent primitive rendering. */
    void SetSemiTransparent();
    /** Assign the particle's RGB tint. */
    void SetTint(Uint8 r, Uint8 g, Uint8 b);
    /** Assign the per-frame transparency decay. */
    void SetTransDecay(Sint32 decay);
    /** Select an animation by name. */
    void SetAnim(char *name);
    /** Select one animation frame and reset its fractional step. */
    void SetFrame(Sint32 frame);
    /** Advance one animation frame without wrapping. */
    void IncFrame();
    /** Advance one animation frame and wrap at the animation end. */
    void IncFrameWithWrap();
    /** Select a random frame from the current animation. */
    void ChooseRandomFrame();
    /** Reduce the display scale and optionally retire the particle. */
    Sint32 Shrink(Sint32 die);
    /** Fade the particle tint and optionally retire the particle. */
    Sint32 Fade(Sint32 die);
};

#endif // THPS2_CFT4BIT_H
