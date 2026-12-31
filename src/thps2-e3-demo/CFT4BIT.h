// The transient particle that is a textured quad.
#ifndef THPS2_CFT4BIT_H
#define THPS2_CFT4BIT_H

#include "TYPES.h"
#include "CBIT.h"
#include "SANIMFRAME.h"

/** Textured-quad (POLY_FT4) particle with animation, tint and scale state. */
struct CFT4Bit : CBit
{
    /** What Fade takes from each color part, and Shrink from the scale. */
    Sint16 mTransDecay;
    Sint16 mScaleDecay;
    Uint32 mCodeBGR;
    SAnimFrame *mpPSXAnim;
    SAnimFrame *mpPSXFrame;
    Uint8 mBitFlags;
    Uint8 mNumFrames;
    /** Position in the animation and its speed, both in 256ths of a frame. */
    Sint8 mFrame;
    Uint8 mFrameFrac;
    Sint16 mAnimSpeed;
    Sint16 mScale;

    /** Set the usual animation speed, scale and gray. */
    CFT4Bit();
    /** Destroy a textured bit. */
    ~CFT4Bit();
    /** Assign the particle's fixed-point display scale. */
    void SetScale(Uint16 s);
    /** Enable semi-transparent primitive rendering. */
    void SetSemiTransparent();
    /** Assign the particle's RGB tint. */
    void SetTint(Uint8 r, Uint8 g, Uint8 b);
    /** Set how much Fade takes from each color part. */
    void SetTransDecay(Sint32 decay);
    /** Select an animation by name. */
    void SetAnim(char *pName);
    /** Return the current animation frame. */
    Sint32 GetFrame() { return mFrame; }
    /** Select one animation frame and reset its fractional step. */
    void SetFrame(Sint32 frame);
    /** Advance the animation by its speed, without a limit. */
    void IncFrame();
    /** Advance the animation by its speed and start over after its end. */
    void IncFrameWithWrap();
    /** Select a random frame from the current animation. */
    void ChooseRandomFrame();
    /** Reduce the scale; return 1 once it is zero, and die then if asked. */
    Sint32 Shrink(Sint32 die);
    /** Darken the tint; return 1 once it is black, and die then if asked. */
    Sint32 Fade(Sint32 die);
};

#endif // THPS2_CFT4BIT_H
