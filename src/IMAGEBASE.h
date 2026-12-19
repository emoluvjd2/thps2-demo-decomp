#ifndef IMAGEBASE_INC_H
#define IMAGEBASE_INC_H

#include "globals.h"

/** Common render state shared by IMAGE's textured image classes. */
struct Image : CClass {
    bool Transparent;
    bool Shaded;
    int TransType;
    unsigned char R;
    unsigned char G;
    unsigned char B;
    unsigned char JustX;
    unsigned char JustY;
    int Scale;

    /** Initialize the common image rendering state. */
    Image();

    /** Draw the image at the requested screen position. */
    virtual void draw(int x, int y) {}
};

#endif // IMAGEBASE_INC_H
