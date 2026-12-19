// Shared transient-particle class declaration.
#ifndef THPS2_CPIXEL_H
#define THPS2_CPIXEL_H

#include "CBIT.h"

/** Single-colour pixel particle linked into PixelList. */
struct CPixel : CBit {
    unsigned int tag;
    unsigned char r0;
    unsigned char g0;
    unsigned char b0;
    unsigned char code;
    unsigned int mWidthHeight;

    CPixel();
    ~CPixel();
};

#endif // THPS2_CPIXEL_H
