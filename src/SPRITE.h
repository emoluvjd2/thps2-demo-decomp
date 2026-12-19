// Shared declaration for captured screen sprites.
#ifndef SPRITE_INC_H
#define SPRITE_INC_H

#include "CCLASS.h"

struct SlicedImage;

/** Screen rectangle stored as a sliced image. */
struct Sprite : CClass {
    int m_w;
    int m_h;
    int m_packed;
    int m_bpp;
    struct SlicedImage *m_image;

    /** Load an image-backed sprite. */
    Sprite(char *file, int pack, int slicew, int sliceh);

    /** Capture a rectangular screen area into a sprite. */
    Sprite(int x, int y, int w, int h, int pack = 0,
           int slicew = 0, int sliceh = 0);

    /** Destroy the image owned by this sprite. */
    ~Sprite();

    /** Draw this sprite with optional RGB modulation. */
    void draw(int x, int y, int UsePanelOT, int r = 0, int g = 0, int b = 0);
};

#endif // SPRITE_INC_H
