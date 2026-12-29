#ifndef ROTATESPRITE_INC_H
#define ROTATESPRITE_INC_H

#include "TYPES.h"
#include "IMAGE.h"

/**
 * Shape of the pixels a sprite is turned on. Those of the game's screen are taller
 * than they are wide: 512 of them share the width of 320 square ones.
 */
enum { SquarePixels = 0, TallPixels = 1 };

/** Sprite drawn rotated; AspectType selects its aspect correction. */
struct RotateSprite : Sprite2 {
    Uint8 AspectType;

    /** Build a rotatable sprite from a bitmap file. */
    RotateSprite(char *filename, Sint32 pack, Sint32 slice_w, Sint32 slice_h);
    /** Sprite2 releases the picture. */
    ~RotateSprite() {}
    /** Draw the sprite rotated by `rot` about its justification point. */
    void draw(Sint32 x, Sint32 y, Sint32 rot);
};

#endif // ROTATESPRITE_INC_H
