#ifndef IMAGEBASE_INC_H
#define IMAGEBASE_INC_H

#include "TYPES.h"
#include "CCLASS.h"

/** Common render state shared by IMAGE's textured image classes. */
struct Image : CClass {
    bool Transparent;
    bool Shaded;
    s32 TransType;
    u8 R;
    u8 G;
    u8 B;
    u8 JustX;
    u8 JustY;
    s32 Scale;

    /** Initialize the common image rendering state. */
    Image();

    /** Draw the image at the requested screen position. */
    virtual void draw(s32 x, s32 y) {}
};

#endif // IMAGEBASE_INC_H
