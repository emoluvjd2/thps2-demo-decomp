#ifndef ROTATESPRITE_INC_H
#define ROTATESPRITE_INC_H

#include "TYPES.h"
#include "IMAGE.h"

/** Sprite drawn rotated; AspectType selects its aspect correction. */
struct RotateSprite : Sprite2 {
    u8 AspectType;

    /** Build a rotatable sprite from a bitmap file. */
    RotateSprite(char *filename, s32 pack, s32 slice_w, s32 slice_h);
    ~RotateSprite() {}
    /** Draw the sprite rotated by `rot` about its justification point. */
    void draw(s32 x, s32 y, s32 rot);
};

#endif // ROTATESPRITE_INC_H
