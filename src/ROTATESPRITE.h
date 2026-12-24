#ifndef ROTATESPRITE_INC_H
#define ROTATESPRITE_INC_H

#include "TYPES.h"
#include "IMAGE.h"

/** Sprite drawn rotated; AspectType selects its aspect correction. */
struct RotateSprite : Sprite2 {
    Uint8 AspectType;

    /** Build a rotatable sprite from a bitmap file. */
    RotateSprite(char *filename, Sint32 pack, Sint32 slice_w, Sint32 slice_h);
    ~RotateSprite() {}
    /** Draw the sprite rotated by `rot` about its justification point. */
    void draw(Sint32 x, Sint32 y, Sint32 rot);
};

#endif // ROTATESPRITE_INC_H
