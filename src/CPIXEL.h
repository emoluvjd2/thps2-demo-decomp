// Shared transient-particle class declaration.
#ifndef THPS2_CPIXEL_H
#define THPS2_CPIXEL_H

#include "TYPES.h"
#include "CBIT.h"

/** Single-colour pixel particle linked into PixelList. */
struct CPixel : CBit {
    Uint32 tag;
    Uint8 r0;
    Uint8 g0;
    Uint8 b0;
    Uint8 code;
    Uint32 mWidthHeight;

    CPixel();
    ~CPixel();
};

#endif // THPS2_CPIXEL_H
