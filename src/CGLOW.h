// Shared declaration of one radial glow effect.
#ifndef CGLOW_INC_H
#define CGLOW_INC_H

#include "TYPES.h"
#include "CBIT.h"

/** One spoke of a glow: where its middle part ends and the color there. */
struct SSection {
    Uint32 Radius;
    Uint32 PadBGR;
};

/** The piece of one fringe ring at one spoke: how far it reaches out and its outer color. */
struct SFringeQuad {
    Uint32 Width;
    Uint32 CodeBGR;
};

/** Radial glow geometry and color state. */
struct CGlow : CBit {
    SSection *mpSections;
    SFringeQuad *mpFringes;
    Uint32 mNumSections;
    Uint32 mNumFringes;
    Uint32 mCentreCodeBGR;
    Sint16 mStepAngle;
    /** The middle part is not drawn, only the fringes. */
    Uint8 mSkipTriangles;
    Sint16 mAngle;
    /** One bit for each piece between two spokes that is drawn. */
    Uint32 mMask;

    /** Make a glow with two spokes for each point and a number of fringe rings. */
    CGlow(Uint32 NumPoints, Uint32 NumFringes);
    /** Make a glow of eight spokes with one fringe ring. */
    CGlow(const CVector &Pos, Sint32 InnerRadius, Sint32 FringeRadius,
          Uint8 r0, Uint8 g0, Uint8 b0,
          Uint8 r1, Uint8 g1, Uint8 b1);
    /** Destroy the allocated geometry and unlink the glow. */
    ~CGlow();
    /** Update a plain glow; the base implementation is empty. */
    void Move() {}
    /** Set the radius of the middle part. */
    void SetRadius(Sint32 Radius);
    /** Set how far one fringe ring reaches out. */
    void SetFringeWidth(Uint32 Fringe, Uint32 Width);
    /** Set the packed center color. */
    void SetCentreRGB(Uint8 r, Uint8 g, Uint8 b);
    /** Set the color at the edge of the middle part. */
    void SetRGB(Uint8 r, Uint8 g, Uint8 b);
    /** Set the color of one fringe ring. */
    void SetFringeRGB(
        Uint32 Fringe, Uint8 r,
        Uint8 g, Uint8 b);
    /** Set the color of one spoke and of its pieces of the fringe rings. */
    void SetRadialRGB(
        Sint32 Spoke, Uint8 r, Uint8 g, Uint8 b);
};

#endif // CGLOW_INC_H
