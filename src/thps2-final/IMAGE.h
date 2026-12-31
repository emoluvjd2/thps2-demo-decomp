#ifndef IMAGE_INC_H
#define IMAGE_INC_H

#include "TYPES.h"
#include "IMAGEBASE.h"

/**
 * One rectangular pixel slice owned by SlicedImage2, with its VRAM position,
 * size, and copied pixel words.
 */
struct Slice
{
    Sint16 x;
    Sint16 y;
    Sint16 w;
    Sint16 h;
    Uint16 *data;
};

/** Clip to a box what is drawn after it, in the panel list or from the back on. */
void SetClippingBox2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 drawFirst);

/** Darken a box on the panel by a color. */
void DrawTransparentBox2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Uint8 r, Uint8 g, Uint8 b);
/** Draw a box in one color on the panel. */
void DrawColoredBox2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Uint8 r, Uint8 g, Uint8 b);

/** Return the bits per pixel of a bitmap file in memory. */
Sint32 GetBitmapDepth(char *pData);

/** Image split into independently allocated pixel and VRAM slices. */
struct SlicedImage2 : Image
{
    Slice *SliceTab;
    Sint16 W;
    Sint16 H;
    Sint16 SliceW;
    Sint16 SliceH;
    Sint16 SliceCountX;
    Sint16 SliceCountY;
    /** True after owned pixel buffers have been allocated for the slices. */
    Uint8 InMemory;
    /** True after the slice rectangles have been allocated in VRAM. */
    Uint8 Packed;
    Uint8 BppShift;
    Uint16 Clut;

    /** Make an empty image. */
    SlicedImage2();
    /** Make an image from pixels in memory, cut into slices of a size. */
    SlicedImage2(void *pData, Sint32 width, Sint32 height, Sint32 slice_width, Sint32 slice_height, Uint8 bpp, Uint16 clut);
    /** Release the slices and their place in video memory. */
    ~SlicedImage2();

    /** Set the sizes, the color depth and the palette, and copy the pixels into slices. */
    void newSlicedImage2(void *pData, Sint32 width, Sint32 height, Sint32 slice_width, Sint32 slice_height, Uint8 bpp, Uint16 clut);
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
    /** Return the palette the image is drawn with. */
    Uint16 GetClut();
};

/** Sliced image loaded from a 4-bit or 8-bit BMP file or buffer. */
struct Sprite2 : SlicedImage2
{
    /** Build a sprite from a bitmap file. */
    Sprite2(char *filename, Sint32 pack, Sint32 slice_w, Sint32 slice_h);
    /** Build a sprite from an in-memory bitmap. */
    Sprite2(Uint8 *buffer, Sint32 pack, Sint32 slice_w, Sint32 slice_h);
    /** Release the palette of the sprite. */
    ~Sprite2();
    /** Replace the sprite bitmap and refresh its palette slot. */
    void setData(void *data);
    /** Turn the sprite's palette into shades of gray. */
    void GrayClut();
};

/** Load the data of a bitmap file over a texture that is in memory. */
void ReplaceTextureData(Uint32 Checksum, char *pBuf, char *pName);

#endif // IMAGE_INC_H
