// Shared declaration of one radial glow effect.
#ifndef CGLOW_INC_H
#define CGLOW_INC_H

#include "TYPES.h"
#include "CBIT.h"

/** One radial band in a glow effect. */
struct SSection {
    Uint32 Radius;
    Uint32 PadBGR;
};

/** One outer fringe band in a glow effect. */
struct SFringeQuad {
    Uint32 Width;
    Uint32 CodeBGR;
};

/** Radial glow geometry and colour state. */
struct CGlow : CBit {
    SSection *mpSections;
    SFringeQuad *mpFringes;
    Uint32 mNumSections;
    Uint32 mNumFringes;
    Uint32 mCentreCodeBGR;
    Sint16 mStepAngle;
    Uint8 mSkipTriangles;
    Sint16 mAngle;
    Uint32 mMask;

    /** Construct a glow with caller-selected section and fringe counts. */
    CGlow(Uint32 NumPoints, Uint32 NumFringes);
    /** Construct a fixed glow from its position, radii, and colours. */
    CGlow(const CVector &Pos, Sint32 InnerRadius, Sint32 FringeRadius,
          Uint8 r0, Uint8 g0, Uint8 b0,
          Uint8 r1, Uint8 g1, Uint8 b1);
    /** Destroy the allocated geometry and unlink the glow. */
    ~CGlow();
    /** Update a plain glow; the base implementation is empty. */
    void Move() {}
    /** Set every radial-section radius. */
    void SetRadius(Sint32 Radius);
    /** Set every segment width in one fringe ring. */
    void SetFringeWidth(Uint32 Fringe, Uint32 Width);
    /** Set the packed centre colour. */
    void SetCentreRGB(Uint8 r, Uint8 g, Uint8 b);
    /** Set every radial-section colour. */
    void SetRGB(Uint8 r, Uint8 g, Uint8 b);
    /** Set every segment colour in one fringe ring. */
    void SetFringeRGB(
        Uint32 Fringe, Uint8 r,
        Uint8 g, Uint8 b);
    /** Set one radial spoke and its corresponding fringe colours. */
    void SetRadialRGB(
        Sint32 Spoke, Uint8 r, Uint8 g, Uint8 b);
};

#endif // CGLOW_INC_H
