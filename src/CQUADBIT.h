// Shared transient-particle class declaration.
#ifndef THPS2_CQUADBIT_H
#define THPS2_CQUADBIT_H

#include "CBIT.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>
struct Texture;

/** World-space textured quad particle with four independently placed corners. */
struct CQuadBit : CBit {
    struct CVector mPosB;
    struct CVector mPosC;
    struct CVector mPosD;
    struct CVector mTweenPosB;
    struct CVector mTweenPosC;
    struct CVector mTweenPosD;
    unsigned int mCodeBGR;
    struct Texture *mpTexture;
    unsigned char mFlags;

    /** Construct a four-corner world-space particle. */
    CQuadBit();
    ~CQuadBit();
    /** Select the texture frame used by this world-space quad. */
    void SetTexture(char *animName, int frame);
    /** Enable one or more quad-rendering flags. */
    void FlagOn(unsigned char flag);
    /** Enable semi-transparent primitive rendering. */
    void SetSemiTransparent();
    /** Assign a grayscale transparency value to the quad. */
    void SetTransparency(unsigned char transparency);
    void OrientUsing(const struct CVector &position,
                     const SVECTOR &normal,
                     int dx, int dy, int angle);
};

#endif // THPS2_CQUADBIT_H
