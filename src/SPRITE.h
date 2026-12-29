// Pictures from a file or from the screen, stored as sliced images.
#ifndef SPRITE_INC_H
#define SPRITE_INC_H

#include "CCLASS.h"
#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

/** Red, green and blue of an image that is drawn in its own colors. */
enum { NoTint = -1 };

/** Pixel buffer split into independently packable VRAM rectangles. */
struct SlicedImage : CClass {
    Sint32 width;
    Sint32 height;
    Sint32 slice_width;
    Sint32 slice_height;
    char *slicedBuffer;
    RECT *sliceTab;
    Sint32 num_slices_x;
    Sint32 num_slices_y;
    Sint32 bpp;
    Uint16 clut;
    Sint32 is_packed;
    Sint32 m_removed_from_memory;

    /** Build a sliced image by copying the source pixels, which it then frees. */
    SlicedImage(char *pImg, Sint32 w, Sint32 h, Sint32 slicew, Sint32 sliceh,
                Sint32 arg_bpp, Uint16 arg_clut);
    /** Release the image's VRAM slices, palette slot, and backing pixels. */
    ~SlicedImage();

    /** Pack every image slice into VRAM and remember its packed rectangle. */
    Sint32 pack();

    /** Release the packed VRAM slices. */
    void unpack();

    /** Turn fully black pixels of a 16-bit image into opaque black (0x8000). */
    void removeBlack();

    /** Upload and draw this image one VRAM slice at a time. */
    void rotateDraw(Sint32 x, Sint32 y);

    /** Draw every packed slice as a textured quad. */
    void draw(Sint32 x, Sint32 y, Sint32 UsePanelOT, Sint32 r, Sint32 g, Sint32 b,
              Sint32 Trans, Sint32 DrawStraight);
};

/** A picture from a file or from the screen, stored as a sliced image. */
struct Sprite : CClass {
    Sint32 m_w;
    Sint32 m_h;
    Sint32 m_packed;
    Sint32 m_bpp;
    SlicedImage *m_image;

    /** Load an image-backed sprite. */
    Sprite(char *file, Sint32 pack, Sint32 slicew, Sint32 sliceh);

    /** Capture a rectangular screen area into a sprite. */
    Sprite(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 pack = 0,
           Sint32 slicew = 0, Sint32 sliceh = 0);

    /** Destroy the image owned by this sprite. */
    ~Sprite();

    /** Draw this sprite with optional RGB modulation. */
    void draw(Sint32 x, Sint32 y, Sint32 UsePanelOT, Sint32 r = 0, Sint32 g = 0, Sint32 b = 0);
};

#endif // SPRITE_INC_H
