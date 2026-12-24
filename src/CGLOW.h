// Shared declaration of one radial glow effect.
#ifndef CGLOW_INC_H
#define CGLOW_INC_H

#include "TYPES.h"
#include "CBIT.h"

/** One radial band in a glow effect. */
struct SSection {
    u32 Radius;
    u32 PadBGR;
};

/** One outer fringe band in a glow effect. */
struct SFringeQuad {
    u32 Width;
    u32 CodeBGR;
};

/** Radial glow geometry and colour state. */
struct CGlow : CBit {
    SSection *mpSections;
    SFringeQuad *mpFringes;
    u32 mNumSections;
    u32 mNumFringes;
    u32 mCentreCodeBGR;
    s16 mStepAngle;
    u8 mSkipTriangles;
    s16 mAngle;
    u32 mMask;

    /** Construct a glow with caller-selected section and fringe counts. */
    CGlow(u32 NumPoints, u32 NumFringes);
    /** Construct a fixed glow from its position, radii, and colours. */
    CGlow(const CVector &Pos, s32 InnerRadius, s32 FringeRadius,
          u8 r0, u8 g0, u8 b0,
          u8 r1, u8 g1, u8 b1);
    /** Destroy the allocated geometry and unlink the glow. */
    ~CGlow();
    /** Update a plain glow; the base implementation is empty. */
    void Move() {}
    /** Set every radial-section radius. */
    void SetRadius(s32 Radius);
    /** Set every segment width in one fringe ring. */
    void SetFringeWidth(u32 Fringe, u32 Width);
    /** Set the packed centre colour. */
    void SetCentreRGB(u8 r, u8 g, u8 b);
    /** Set every radial-section colour. */
    void SetRGB(u8 r, u8 g, u8 b);
    /** Set every segment colour in one fringe ring. */
    void SetFringeRGB(
        u32 Fringe, u8 r,
        u8 g, u8 b);
    /** Set one radial spoke and its corresponding fringe colours. */
    void SetRadialRGB(
        s32 Spoke, u8 r, u8 g, u8 b);
};

#endif // CGLOW_INC_H
