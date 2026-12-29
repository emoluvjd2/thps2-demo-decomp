#ifndef IMAGEBASE_INC_H
#define IMAGEBASE_INC_H

#include "TYPES.h"
#include "CCLASS.h"

/**
 * Which part of a picture or a text lies at its position, across and down. JUST_CENTER is for
 * both; the baseline is only for text.
 */
enum { JUST_LEFT = 0, JUST_CENTER = 1, JUST_RIGHT = 2 };
enum { JUST_TOP = 0, JUST_BOTTOM = 2, JUST_BASELINE = 3 };

/** Image::TransType: how a semi-transparent picture mixes with what is behind it. */
enum { TransAverage = 0, TransAdd = 1, TransSubtract = 2 };

/** Bits of each pixel of a texture, as GetTPage takes them. */
enum { Texture4Bit = 0, Texture8Bit = 1, Texture16Bit = 2 };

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
    /** Destroy the image; a plain one has nothing to release. */
    virtual ~Image() {}

    /** Draw the image at the requested screen position. */
    virtual void draw(Sint32 x, Sint32 y) {}
};

#endif // IMAGEBASE_INC_H
