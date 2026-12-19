#ifndef IMAGE_INC_H
#define IMAGE_INC_H

#include "globals.h"
#include "IMAGEBASE.h"

struct Slice;

/** Add a draw-area primitive clipping to the given box to the panel ordering table. */
void SetClippingBox2(int x, int y, int width, int height);

/** Image split into independently allocated pixel and VRAM slices. */
struct SlicedImage2 : Image {
    Slice *SliceTab;
    short W;
    short H;
    short SliceW;
    short SliceH;
    short SliceCountX;
    short SliceCountY;
    /** True after owned pixel buffers have been allocated for the slices. */
    bool InMemory;
    /** True after the slice rectangles have been allocated in VRAM. */
    bool Packed;
    int BppShift;
    unsigned short Clut;

    SlicedImage2();
    SlicedImage2(void *data, int tileW, int tileH, int maxW, int maxH,
                 unsigned char bpp, unsigned short clut);
    ~SlicedImage2();

    /** Initialize slice dimensions, packing mode, and source data. */
    void newSlicedImage2(void *data, int width, int height,
                         int sliceWidth, int sliceHeight,
                         unsigned char bpp, unsigned short clut);
    /** Replace the copied pixel data for every image slice. */
    virtual void setData(void *data);
    /** Draw every image slice at the requested screen position. */
    virtual void draw(int x, int y, int drawFirst);
    /** Allocate VRAM rectangles for every slice. */
    void pack();
    /** Upload every slice to its existing VRAM rectangle. */
    void repack();
    /** Release every packed VRAM rectangle. */
    void unpack();
    /** Release every copied slice buffer while retaining the slice table. */
    void removeFromMemory();
    /** Return the scaled on-screen image width. */
    int screenWidth();
    /** Return the scaled on-screen image height. */
    int screenHeight();
};

/** Sliced image loaded from an 8-bit BMP file or buffer. */
struct Sprite2 : SlicedImage2 {
    /** Build a sprite from a bitmap file. */
    Sprite2(char *filename, int pack, int sliceWidth, int sliceHeight);
    /** Build a sprite from an in-memory bitmap. */
    Sprite2(unsigned char *buffer, int pack, int sliceWidth, int sliceHeight);
    ~Sprite2();
    /** Replace the sprite bitmap and refresh its palette slot. */
    void setData(void *data);
};

/** Sprite drawn rotated; AspectType selects its aspect correction. */
struct RotateSprite : Sprite2 {
    unsigned char AspectType;

    /** Build a rotatable sprite from a bitmap file. */
    RotateSprite(char *filename, int pack, int slice_w, int slice_h);
    ~RotateSprite() {}
    /** Draw the sprite rotated by `rot` about its justification point. */
    void draw(int x, int y, int rot);
};

#endif // IMAGE_INC_H
