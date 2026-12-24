// Shared transient-particle class declaration.
#ifndef THPS2_CQUADBIT_H
#define THPS2_CQUADBIT_H

#include "TYPES.h"
#include "CBIT.h"
#include "TEXTURE.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

/** World-space textured quad particle with four independently placed corners. */
struct CQuadBit : CBit {
    struct CVector mPosB;
    struct CVector mPosC;
    struct CVector mPosD;
    struct CVector mTweenPosB;
    struct CVector mTweenPosC;
    struct CVector mTweenPosD;
    u32 mCodeBGR;
    Texture *mpTexture;
    u8 mFlags;

    /** Construct a four-corner world-space particle. */
    CQuadBit();
    ~CQuadBit();
    /** Select the texture frame used by this world-space quad. */
    void SetTexture(char *animName, s32 frame);
    /** Enable one or more quad-rendering flags. */
    void FlagOn(u8 flag);
    /** Enable semi-transparent primitive rendering. */
    void SetSemiTransparent();
    /** Assign a grayscale transparency value to the quad. */
    void SetTransparency(u8 transparency);
    void OrientUsing(const struct CVector &position,
                     const SVECTOR &normal,
                     s32 dx, s32 dy, s32 angle);
};

#endif // THPS2_CQUADBIT_H
