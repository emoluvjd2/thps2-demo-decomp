#ifndef IMAGE_INC_H
#define IMAGE_INC_H

#include "TYPES.h"
#include "IMAGEBASE.h"

/**
 * One rectangular pixel slice owned by SlicedImage2, with its VRAM position,
 * size, and copied pixel words.
 */
struct Slice {
    Sint16 x;
    Sint16 y;
    Sint16 w;
    Sint16 h;
    Uint16 *data;
};

/** Add a draw-area primitive clipping to the given box to the panel ordering table. */
void SetClippingBox2(Sint32 x, Sint32 y, Sint32 width, Sint32 height);

/** Image split into independently allocated pixel and VRAM slices. */
struct SlicedImage2 : Image {
    Slice *SliceTab;
    Sint16 W;
    Sint16 H;
    Sint16 SliceW;
    Sint16 SliceH;
    Sint16 SliceCountX;
    Sint16 SliceCountY;
    /** True after owned pixel buffers have been allocated for the slices. */
    bool InMemory;
    /** True after the slice rectangles have been allocated in VRAM. */
    bool Packed;
    Sint32 BppShift;
    Uint16 Clut;

    SlicedImage2();
    SlicedImage2(void *data, Sint32 tileW, Sint32 tileH, Sint32 maxW, Sint32 maxH,
                 Uint8 bpp, Uint16 clut);
    ~SlicedImage2();

    /** Initialize slice dimensions, packing mode, and source data. */
    void newSlicedImage2(void *data, Sint32 width, Sint32 height,
                         Sint32 sliceWidth, Sint32 sliceHeight,
                         Uint8 bpp, Uint16 clut);
    /** Replace the copied pixel data for every image slice. */
    virtual void setData(void *data);
    /** Draw every image slice at the requested screen position. */
    virtual void draw(Sint32 x, Sint32 y, Sint32 drawFirst);
    /** Allocate VRAM rectangles for every slice. */
    void pack();
    /** Upload every slice to its existing VRAM rectangle. */
    void repack();
    /** Release every packed VRAM rectangle. */
    void unpack();
    /** Release every copied slice buffer while retaining the slice table. */
    void removeFromMemory();
    /** Return the scaled on-screen image width. */
    Sint32 screenWidth();
    /** Return the scaled on-screen image height. */
    Sint32 screenHeight();
};

/** Sliced image loaded from an 8-bit BMP file or buffer. */
struct Sprite2 : SlicedImage2 {
    /** Build a sprite from a bitmap file. */
    Sprite2(char *filename, Sint32 pack, Sint32 sliceWidth, Sint32 sliceHeight);
    /** Build a sprite from an in-memory bitmap. */
    Sprite2(Uint8 *buffer, Sint32 pack, Sint32 sliceWidth, Sint32 sliceHeight);
    ~Sprite2();
    /** Replace the sprite bitmap and refresh its palette slot. */
    void setData(void *data);
};

#endif // IMAGE_INC_H
