// Shared transient-particle class declaration.
#ifndef THPS2_CPIXEL_H
#define THPS2_CPIXEL_H

#include "TYPES.h"
#include "CBIT.h"

/** Single-colour pixel particle linked into PixelList. */
struct CPixel : CBit {
    u32 tag;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 code;
    u32 mWidthHeight;

    CPixel();
    ~CPixel();
};

#endif // THPS2_CPIXEL_H
