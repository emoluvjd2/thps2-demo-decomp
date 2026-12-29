// A textured quad in the world, for effects.
#ifndef THPS2_CQUADBIT_H
#define THPS2_CQUADBIT_H

#include "TYPES.h"
#include "CBIT.h"
#include "TEXTURE.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

/** World-space textured quad particle with four independently placed corners. */
struct CQuadBit : CBit {
    CVector mPosB;
    CVector mPosC;
    CVector mPosD;
    CVector mTweenPosB;
    CVector mTweenPosC;
    CVector mTweenPosD;
    Uint32 mCodeBGR;
    Texture *mpTexture;
    Uint8 mFlags;

    /** Construct a four-corner world-space particle. */
    CQuadBit();
    /** Take the quad off the list of quads. */
    ~CQuadBit();
    /** Select the texture frame used by this world-space quad. */
    void SetTexture(char *pAnimName, Sint32 Frame);
    /** Enable one or more quad-rendering flags. */
    void FlagOn(Uint8 b);
    /** Enable semi-transparent primitive rendering. */
    void SetSemiTransparent();
    /** Assign a grayscale transparency value to the quad. */
    void SetTransparency(Uint8 t);
    /** Place the corners around a position, at right angles to a normal; the angle is not used. */
    void OrientUsing(const CVector &Position,
                     const SVECTOR &Normal,
                     Sint32 dx, Sint32 dy, Sint32 Angle);
};

#endif // THPS2_CQUADBIT_H
