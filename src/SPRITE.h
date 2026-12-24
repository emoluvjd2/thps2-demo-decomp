// Shared declaration for captured screen sprites.
#ifndef SPRITE_INC_H
#define SPRITE_INC_H

#include "CCLASS.h"
#include "TYPES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

/** Pixel buffer split into independently packable VRAM rectangles. */
struct SlicedImage : CClass {
    s32 width;
    s32 height;
    s32 slice_width;
    s32 slice_height;
    char *slicedBuffer;
    RECT *sliceTab;
    s32 num_slices_x;
    s32 num_slices_y;
    s32 bpp;
    u16 clut;
    s32 is_packed;
    s32 m_removed_from_memory;

    /** Build a sliced image by copying the source pixels, which it then frees. */
    SlicedImage(char *pImg, s32 w, s32 h, s32 slicew, s32 sliceh,
                s32 bpp, u16 clut);
    /** Release the image's VRAM slices, palette slot, and backing pixels. */
    ~SlicedImage();

    /** Pack every image slice into VRAM and remember its packed rectangle. */
    s32 pack();

    /** Release the packed VRAM slices. */
    void unpack();

    /** Turn fully black pixels of a 16-bit image into opaque black (0x8000). */
    void removeBlack();

    /** Upload and draw this image one VRAM slice at a time. */
    void rotateDraw(s32 x, s32 y);

    /** Draw every packed slice as a textured quad. */
    void draw(s32 x, s32 y, s32 usePanelOT, s32 r, s32 g, s32 b,
              s32 transparent, s32 drawStraight);
};

/** Screen rectangle stored as a sliced image. */
struct Sprite : CClass {
    s32 m_w;
    s32 m_h;
    s32 m_packed;
    s32 m_bpp;
    struct SlicedImage *m_image;

    /** Load an image-backed sprite. */
    Sprite(char *file, s32 pack, s32 slicew, s32 sliceh);

    /** Capture a rectangular screen area into a sprite. */
    Sprite(s32 x, s32 y, s32 w, s32 h, s32 pack = 0,
           s32 slicew = 0, s32 sliceh = 0);

    /** Destroy the image owned by this sprite. */
    ~Sprite();

    /** Draw this sprite with optional RGB modulation. */
    void draw(s32 x, s32 y, s32 UsePanelOT, s32 r = 0, s32 g = 0, s32 b = 0);
};

#endif // SPRITE_INC_H
