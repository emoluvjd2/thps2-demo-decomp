// Shared transient-particle class declaration.
#ifndef THPS2_CPIXEL_H
#define THPS2_CPIXEL_H

#include "TYPES.h"
#include "CBIT.h"

/** Single-color pixel particle linked into PixelList. */
struct CPixel : CBit {
    Uint32 tag;
    Uint8 r0;
    Uint8 g0;
    Uint8 b0;
    Uint8 code;
    Uint32 mWidthHeight;

    /** Make a pixel and link it into PixelList. */
    CPixel();
    /** Unlink the pixel. */
    ~CPixel();
};

#endif // THPS2_CPIXEL_H
