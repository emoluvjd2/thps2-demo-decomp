#ifndef IMAGE_INC_H
#define IMAGE_INC_H

#include "TYPES.h"
#include "IMAGEBASE.h"

/**
 * One rectangular pixel slice owned by SlicedImage2, with its VRAM position,
 * size, and copied pixel words.
 */
struct Slice {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    u16 *data;
};

/** Add a draw-area primitive clipping to the given box to the panel ordering table. */
void SetClippingBox2(s32 x, s32 y, s32 width, s32 height);

/** Image split into independently allocated pixel and VRAM slices. */
struct SlicedImage2 : Image {
    Slice *SliceTab;
    s16 W;
    s16 H;
    s16 SliceW;
    s16 SliceH;
    s16 SliceCountX;
    s16 SliceCountY;
    /** True after owned pixel buffers have been allocated for the slices. */
    bool InMemory;
    /** True after the slice rectangles have been allocated in VRAM. */
    bool Packed;
    s32 BppShift;
    u16 Clut;

    SlicedImage2();
    SlicedImage2(void *data, s32 tileW, s32 tileH, s32 maxW, s32 maxH,
                 u8 bpp, u16 clut);
    ~SlicedImage2();

    /** Initialize slice dimensions, packing mode, and source data. */
    void newSlicedImage2(void *data, s32 width, s32 height,
                         s32 sliceWidth, s32 sliceHeight,
                         u8 bpp, u16 clut);
    /** Replace the copied pixel data for every image slice. */
    virtual void setData(void *data);
    /** Draw every image slice at the requested screen position. */
    virtual void draw(s32 x, s32 y, s32 drawFirst);
    /** Allocate VRAM rectangles for every slice. */
    void pack();
    /** Upload every slice to its existing VRAM rectangle. */
    void repack();
    /** Release every packed VRAM rectangle. */
    void unpack();
    /** Release every copied slice buffer while retaining the slice table. */
    void removeFromMemory();
    /** Return the scaled on-screen image width. */
    s32 screenWidth();
    /** Return the scaled on-screen image height. */
    s32 screenHeight();
};

/** Sliced image loaded from an 8-bit BMP file or buffer. */
struct Sprite2 : SlicedImage2 {
    /** Build a sprite from a bitmap file. */
    Sprite2(char *filename, s32 pack, s32 sliceWidth, s32 sliceHeight);
    /** Build a sprite from an in-memory bitmap. */
    Sprite2(u8 *buffer, s32 pack, s32 sliceWidth, s32 sliceHeight);
    ~Sprite2();
    /** Replace the sprite bitmap and refresh its palette slot. */
    void setData(void *data);
};

#endif // IMAGE_INC_H
