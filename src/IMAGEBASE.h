#ifndef IMAGEBASE_INC_H
#define IMAGEBASE_INC_H

#include "TYPES.h"
#include "CCLASS.h"

/** Common render state shared by IMAGE's textured image classes. */
struct Image : CClass {
    bool Transparent;
    bool Shaded;
    Sint32 TransType;
    Uint8 R;
    Uint8 G;
    Uint8 B;
    Uint8 JustX;
    Uint8 JustY;
    Sint32 Scale;

    /** Initialize the common image rendering state. */
    Image();

    /** Draw the image at the requested screen position. */
    virtual void draw(Sint32 x, Sint32 y) {}
};

#endif // IMAGEBASE_INC_H
