// IMAGE.cpp -- Clipping boxes, CLUT transparency, 8-bit BMP loading, and the
// Image, SlicedImage2, Sprite2 and RotateSprite classes

#include "TYPES.h"
#include "GAMETYPES.h"
#include "PAL256.h"
#include "PDOUBLEBUFFER.h"
#include "DB.h"
#include "MEM.h"
#include "PACK.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>
#include "IMAGE.h"
#include "ROTATESPRITE.h"
#include "BMP8.h"
#include "PAL.h"
#include "FILEIO.h"
#include "RCOSSIN.h"

#define IMAGE_SIN(angle) \
    (SinCosTable[(angle) & SinCosAngleMask].Sin)
#define IMAGE_COS(angle) \
    (SinCosTable[(angle) & SinCosAngleMask].Cos)

/**
 * Copy a rectangle of pixel words from the source image into one slice.
 *
 * @param src Source word at the upper left corner of this slice.
 * @param slice Destination slice, including its width and height.
 * @param slicew Number of words per slice row.
 * @param sliceh Number of rows to copy.
 * @param sourceW Number of words per row of the full image.
 * @param needsAllocation Allocate a new buffer on the first upload.
 */
static inline void copyImageSlice(
    Uint16 *src, Slice *slice, Sint32 slicew, Sint32 sliceh,
    Sint32 sourceW, bool needsAllocation) {
    Uint16 *in = src;
    Uint16 *out;
    if (needsAllocation) {
        slice->data = (Uint16 *)Mem_New(
            slicew * sliceh * sizeof(Uint16), 1, 1);
    }
    out = slice->data;
    for (Sint32 j = 0; j < sliceh; j++) {
        for (Sint32 i = 0; i < slicew; i++) {
            *out++ = *in++;
        }
        in += sourceW - slicew;
    }
    slice->w = slicew;
    slice->h = sliceh;
}

// Functions

/**
 * Add a draw-area primitive for (x, y, w, h) to the panel ordering table.
 *
 * @param x  Left edge in screen pixels.
 * @param y  Top edge, relative to the current display buffer's Top.
 * @param w  Width in pixels.
 * @param h  Height in pixels.
 */
void SetClippingBox2(Sint32 x, Sint32 y, Sint32 w, Sint32 h) {
    SDoubleBuffer *buffer = pDoubleBuffer;
    RECT r;
    DR_AREA *pClip = (DR_AREA *)pPoly;

    r.x = x;
    r.y = buffer->Top + y;
    r.w = w;
    r.h = h;
    SetDrawArea(pClip, &r);
    SDoubleBuffer *buffer2 = pDoubleBuffer;
    addPrim(buffer2->PanelOT, pClip);
    pPoly = (Uint32 *)(pClip + 1);
}

/**
 * Reads the 256-entry CLUT at (x, y) back from VRAM, sets the
 * semi-transparency bit on every nonzero entry, and uploads it again.
 *
 * @param x  VRAM X coordinate of the CLUT.
 * @param y  VRAM Y coordinate of the CLUT.
 */
void MakeTransparentClut2(Sint32 x, Sint32 y) {
    Uint16 *buf = (Uint16 *)Mem_New(Bmp8PaletteSize * sizeof(Uint16), 1, 1);
    RECT temp;
    temp.x = x;
    temp.y = y;
    temp.w = Bmp8PaletteSize;
    temp.h = 1;
    StoreImage(&temp, (unsigned long *)buf);
    DrawSync(0);
    Uint16 *buf2 = buf;
    for (Sint32 i = 0; i < Bmp8PaletteSize; i++, buf2++) {
        Uint16 val = *buf2;
        if (val != 0) {
            *buf2 = val | 0x8000;
        }
    }
    LoadImage(&temp, (unsigned long *)buf);
    DrawSync(0);
    Mem_Delete(buf);
}

/**
 * Decode an 8-bit BMP palette and bottom-up pixel rows into PSX image data.
 *
 * Magenta palette entries become transparent (0) and black entries are stored
 * with the semi-transparency bit set so that they stay opaque. Each row is
 * padded out to a four-byte width with the last magenta entry, or entry 0 when
 * the palette has none.
 *
 * @param pData  Complete in-memory BMP file.
 * @param data  Receives the allocated, top-down pixel buffer.
 * @param ww  Receives the four-byte-aligned image width.
 * @param hh  Receives the image height.
 * @param clut  Receives the uploaded palette's CLUT identifier.
 * @return 1 after the palette and pixel data have been decoded.
 */
Sint32 Load8BitBMP_2(
    char *pData, char **data, Sint32 *ww, Sint32 *hh, Uint16 *clut) {
    Uint16 colorTab[Bmp8PaletteSize];
    Sint32 clutx;
    Sint32 cluty;
    Sint32 w;
    Sint32 h;
    Sint32 colors;
    Sint32 transparent_color;
    char *pColor;
    RECT r;
    Sint32 pad;
    char *in;
    char *out;

    const Uint16 *header = (const Uint16 *)pData;
    *data = 0;
    w = header[Bmp8WidthWord];
    colors = header[Bmp8ColorCountWord];
    h = header[Bmp8HeightWord];
    if (colors == 0) {
        colors = Bmp8PaletteSize;
    }
    pColor = pData + Bmp8PaletteOffset;
    Sint32 i = 0;
    transparent_color = 0;
    if (colors != 0) {
        Uint16 opaqueBlack = 0x8000;
        Uint16 *pal = colorTab;
        do {
            Uint16 b = pColor[0];
            Uint16 g = pColor[1];
            Uint16 r = pColor[2];
            if (b >= 248 && g == 0 && r >= 248) {
                transparent_color = i;
                *pal = 0;
            } else {
                b >>= 3;
                g >>= 3;
                r >>= 3;
                if (b == 0 && g == 0 && r == 0)
                    *pal = opaqueBlack;
                else
                    *pal = r + ((b << 10) + (g << 5));
            }
            pColor += Bmp8PaletteEntryBytes;
            i++;
            pal++;
        } while (i < colors);
    }
    clutx = Pal256X;
    cluty = Pal256Y + GetFree256Slot();
    r.w = Bmp8PaletteSize;
    r.h = 1;
    r.x = clutx;
    r.y = cluty;
    LoadImage(&r, (unsigned long *)colorTab);
    DrawSync(0);

    pad = w % 4;
    if (pad > 0) {
        pad = 4 - pad;
    }
    w += pad;

    // Allocate pixel buffer and copy rows (BMP is bottom-up)
    *data = (char *)Mem_New(w * h, 1, 1);
    in = pData + (colors * Bmp8PaletteEntryBytes + Bmp8PaletteOffset);
    out = *data + (h - 1) * w;
    for (Sint32 j = 0; j < h; j++, out -= w * 2) {
        for (Sint32 i = 0; i < w - pad; i++) {
            *out++ = *in++;
        }
        for (Sint32 i = 0; i < pad; i++) {
            *out++ = transparent_color;
            in++;
        }
    }
    *ww = w;
    *hh = h;
    *clut = GetClut(clutx, cluty);
    return 1;
}

/**
 * Load an 8-bit BMP file and decode it with Load8BitBMP_2.
 *
 * Prints a message when the file is missing or cannot be buffered.
 *
 * @param file  BMP filename to open.
 * @param data  Receives the allocated decoded pixel buffer.
 * @param ww  Receives the four-byte-aligned image width.
 * @param hh  Receives the image height.
 * @param clut  Receives the uploaded palette's CLUT identifier.
 * @return 1 on success, or 0 if the file cannot be opened or buffered.
 */
Sint32 Load8BitBMP_(
    char *file, char **data, Sint32 *ww, Sint32 *hh, Uint16 *clut) {
    Sint32 size = FileIO_Open(file);
    if (size <= 0) {
        printf("\nFile %s not found", file);
        return 0;
    }
    char *pData = (char *)Mem_New(size, 1, 1);
    if (pData != 0) {
        FileIO_Load(pData);
        FileIO_Sync();
        Load8BitBMP_2(pData, data, ww, hh, clut);
        Mem_Delete(pData);
        return 1;
    }
    printf("\nNot enough memory to load %s", file);
    return 0;
}

/**
 * Construct an untinted, unscaled, opaque, unshaded image justified to its
 * top-left corner.
 */
Image::Image() {
    Transparent = false;
    Shaded = false;
    TransType = 0;
    // 0x80 is the neutral (untinted) colour value.
    B = G = R = 128;
    JustX = 0;
    JustY = 0;
    Scale = 0x1000;
}

/**
 * Construct an empty sliced image with no slice table, neither in memory nor
 * packed.
 */
SlicedImage2::SlicedImage2() {
    InMemory = 0;
    Packed = 0;
    SliceTab = 0;
}

/**
 * Construct a sliced image and copy the given pixel data into its slices.
 *
 * @param pData         Source pixel data as 16-bit words.
 * @param width         Image width in pixels.
 * @param height        Image height in pixels.
 * @param slice_width   Maximum slice width in pixels, or 0 for 255.
 * @param slice_height  Maximum slice height in pixels, or 0 for 255.
 * @param bpp           Bits per pixel: 4, 8, or any other value for 16.
 * @param clut          CLUT identifier used when drawing the slices.
 */
SlicedImage2::SlicedImage2(
    void *pData, Sint32 width, Sint32 height,
    Sint32 slice_width, Sint32 slice_height, Uint8 bpp,
    Uint16 clut) {
    InMemory = 0;
    Packed = 0;
    SliceTab = 0;
    newSlicedImage2(
        pData, width, height, slice_width, slice_height, bpp, clut);
}

/**
 * Destroy a sliced image: release its VRAM rectangles, copied pixels and slice
 * table.
 */
SlicedImage2::~SlicedImage2() {
    if (Packed != 0) {
        unpack();
    }
    if (InMemory != 0) {
        removeFromMemory();
    }
    Slice *data = SliceTab;
    if (data != 0) {
        Mem_Delete(data);
    }
}

/**
 * Set the image and slice dimensions, bit depth and CLUT, then copy the pixel
 * data into the slices.
 *
 * BppShift is 2 for 4-bit, 1 for 8-bit and 0 for 16-bit data. W and SliceW
 * are kept in 16-bit data words: the pixel widths shifted right by BppShift.
 *
 * @param pData         Source pixel data as 16-bit words.
 * @param width         Image width in pixels.
 * @param height        Image height in pixels.
 * @param slice_width   Maximum slice width in pixels, or 0 for 255.
 * @param slice_height  Maximum slice height in pixels, or 0 for 255.
 * @param bpp           Bits per pixel: 4, 8, or any other value for 16.
 * @param clut          CLUT identifier used when drawing the slices.
 */
void SlicedImage2::newSlicedImage2(
    void *pData, Sint32 width, Sint32 height,
    Sint32 slice_width, Sint32 slice_height, Uint8 bpp,
    Uint16 clut) {
    W = width;
    H = height;
    SliceW = slice_width;
    SliceH = slice_height;
    Clut = clut;
    BppShift = bpp == 4 ? 2 : (bpp == 8 ? 1 : 0);
    if (SliceW == 0) {
        SliceW = 255;
    }
    if (SliceH == 0) {
        SliceH = 255;
    }
    W >>= BppShift;
    SliceW >>= BppShift;
    SlicedImage2::setData(pData);
}

/**
 * Copy source pixel data into the image's slices.
 *
 * The slice table and each slice's pixel buffer are allocated only when the
 * image is not already in memory. The last column and row of slices take the
 * remaining width and height. A packed image is re-uploaded to VRAM.
 *
 * @param data  Source pixel words, W words per row.
 */
void SlicedImage2::setData(void *data) {
    Sint32 remX;
    Sint32 remY;
    Uint16 *line_start;
    Sint32 j;
    Uint16 *in;
    Sint32 i;

    remX = W % SliceW;
    if (remX == 0) {
        remX = SliceW;
    }
    remY = H % SliceH;
    if (remY == 0) {
        remY = SliceH;
    }

    if (!InMemory) {
        SliceCountX = (W + SliceW - 1) / SliceW;
        SliceCountY = (H + SliceH - 1) / SliceH;
        SliceTab = (Slice *)Mem_New(
            SliceCountX * sizeof(Slice) * SliceCountY, 1, 1);
    }

    line_start = (Uint16 *)data;
    for (j = 0; j < SliceCountY - 1; j++) {
        Uint16 *in = line_start;
        Sint32 i;
        for (i = 0; i < SliceCountX - 1; i++) {
            copyImageSlice(in, &SliceTab[j * SliceCountX + i],
                           SliceW, SliceH, W, !InMemory);
            in += SliceW;
        }
        copyImageSlice(in, &SliceTab[j * SliceCountX + i],
                       remX, SliceH, W, !InMemory);
        line_start += W * SliceH;
    }

    in = line_start;
    for (i = 0; i < SliceCountX - 1; i++) {
        copyImageSlice(in, &SliceTab[j * SliceCountX + i],
                       SliceW, remY, W, !InMemory);
        in += SliceW;
    }
    copyImageSlice(in, &SliceTab[j * SliceCountX + i],
                   remX, remY, W, !InMemory);

    InMemory = 1;
    if (Packed != 0) {
        repack();
    }
}

/**
 * Free every slice's pixel buffer and mark the image as not in memory.
 */
void SlicedImage2::removeFromMemory() {
    for (Sint32 i = 0; i < SliceCountX * SliceCountY; i++) {
        Mem_Delete(SliceTab[i].data);
    }
    InMemory = 0;
}

/**
 * Allocate a VRAM rectangle for each slice, record its position, mark the
 * image packed, and upload the pixels.
 *
 * Pack_NoBottom and Pack_NoRight are set while the rectangles are allocated
 * and restored afterwards.
 */
void SlicedImage2::pack() {
    Sint32 totalTiles = SliceCountX * SliceCountY;
    Sint32 temp1 = Pack_NoBottom;
    Sint32 temp2 = Pack_NoRight;
    Pack_NoBottom = 1;
    Pack_NoRight = 1;
    for (Sint32 i = 0; i < SliceCountX * SliceCountY; i++) {
        Sint32 tileW = SliceTab[i].w;
        Sint32 tileH = SliceTab[i].h;
        Sint32 shift = BppShift;
        Sint32 packW = 16 >> shift;
        Sint32 shiftedW = tileW << shift;
        Sint32 x, y;
        Pack_Pack(
            0, shiftedW, tileH, &x, &y, packW, 0, 0);
        SliceTab[i].x = x;
        SliceTab[i].y = y;
    }
    Pack_NoBottom = temp1;
    Pack_NoRight = temp2;
    Packed = 1;
    repack();
}

/**
 * Upload every slice's pixel data to its VRAM rectangle.
 */
void SlicedImage2::repack() {
    RECT r;
    for (Sint32 j = 0; j < SliceCountY; j++) {
        for (Sint32 i = 0; i < SliceCountX; i++) {
            r.w = SliceTab[j * SliceCountX + i].w;
            r.h = SliceTab[j * SliceCountX + i].h;
            r.x = SliceTab[j * SliceCountX + i].x;
            r.y = SliceTab[j * SliceCountX + i].y;
            LoadImage(&r, (unsigned long *)SliceTab[j * SliceCountX + i].data);
            DrawSync(0);
        }
    }
}

/**
 * Release every slice's VRAM rectangle and mark the image as not packed.
 */
void SlicedImage2::unpack() {
    for (Sint32 i = 0; i < SliceCountX * SliceCountY; i++) {
        Pack_Unpack(
            SliceTab[i].x, SliceTab[i].y);
    }
    Packed = 0;
}

/**
 * Draw every slice as a textured quad using the image's scale, colour,
 * transparency and CLUT.
 *
 * Does nothing unless the image is packed. JustX and JustY place the
 * position at the left/top (0), centre (1) or right/bottom (other values) of
 * the image. Implausible slice counts, bit-depth shifts, slice sizes and VRAM
 * positions print a warning.
 *
 * @param x  Screen X of the image's justification point.
 * @param y  Screen Y of the image's justification point.
 * @param drawFirst Draw at the last entry of the first viewport when set.
 *                  Otherwise use the panel ordering table.
 */
void SlicedImage2::draw(Sint32 x, Sint32 y, Sint32 drawFirst) {
    POLY_FT4 *apoly;
    Uint32 *pOT;
    Sint32 just_x;
    Sint32 just_y;
    Sint32 dx;
    Sint32 dy;
    Sint32 index;
    Sint32 yt;

    if (Packed == 0) {
        return;
    }

    if (drawFirst != 0) {
        pOT = &pDoubleBuffer->OrderingTable[DbViewportEntries - 1];
    } else {
        pOT = pDoubleBuffer->PanelOT;
    }

    just_x = JustX ? W << BppShift : 0;
    if (JustX == 1) {
        just_x >>= 1;
    }

    just_y = JustY ? H : 0;
    if (JustY == 1) {
        just_y >>= 1;
    }

    just_x = (just_x * Scale) >> 12;
    just_y = (just_y * Scale) >> 12;
    dx = ((SliceW << BppShift) * Scale) >> 12;
    dy = (SliceH * Scale) >> 12;
    index = 0;
    yt = y - just_y;

    if (SliceCountY < 1 || SliceCountY > 15) {
        printf("weird SliceCountY\n");
        if (SliceCountY < 1 || SliceCountY > 15) {
            printf("weird SliceCountY\n");
        }
    }
    if (BppShift < 0 || BppShift > 2) {
        printf("weird BppShift %d\n", BppShift);
    }

    for (Sint32 j = 0; j < SliceCountY; j++) {
        Sint32 xt = x - just_x;
        for (Sint32 i = 0; i < SliceCountX; i++) {
            if (SliceW < SliceTab[index].w) {
                printf("weird slice width\n");
            }
            if (SliceTab[index].h > SliceH) {
                printf("weird slice height\n");
            }
            if (SliceTab[index].x < 512 || SliceTab[index].x > 1023) {
                printf("weird slice x loc\n");
            }
            if ((Uint16)SliceTab[index].y >= 512) {
                printf("weird slice y loc\n");
            }

            apoly = (POLY_FT4 *)pPoly;
            pPoly += sizeof(*apoly) / sizeof(*pPoly);
            setPolyFT4(apoly);
            setXY4(
                apoly,
                xt,
                yt,
                xt + (((SliceTab[index].w << BppShift) * Scale) >> 12),
                yt,
                xt,
                yt + ((SliceTab[index].h * Scale) >> 12),
                xt + (((SliceTab[index].w << BppShift) * Scale) >> 12),
                yt + ((SliceTab[index].h * Scale) >> 12));
            // Page origins are spaced 64 words apart in X and 256 rows in Y.
            setUV4(
                apoly,
                (SliceTab[index].x & 0x3f) << BppShift,
                SliceTab[index].y & 0xff,
                (SliceTab[index].w + (SliceTab[index].x & 0x3f)) << BppShift,
                SliceTab[index].y & 0xff,
                (SliceTab[index].x & 0x3f) << BppShift,
                (SliceTab[index].y & 0xff) + SliceTab[index].h,
                (SliceTab[index].w + (SliceTab[index].x & 0x3f)) << BppShift,
                (SliceTab[index].y & 0xff) + SliceTab[index].h);
            setRGB0(apoly, R, G, B);
            setSemiTrans(apoly, Transparent != 0);
            setShadeTex(apoly, Shaded == 0);

            xt += dx;
            apoly->tpage = getTPage(
                2 - BppShift,
                TransType,
                SliceTab[index].x,
                SliceTab[index].y);
            apoly->clut = Clut;
            addPrim(pOT, apoly);

            index++;
        }
        yt += dy;
    }
}

/**
 * Loads an 8-bit BMP file, slices it, optionally packs it, and sets
 * the semi-transparency bit on the nonzero entries of its CLUT.
 *
 * @param filename  8-bit BMP file to load.
 * @param pack Nonzero to upload the constructed slices to VRAM immediately.
 * @param slice_w Maximum width of one VRAM slice.
 * @param slice_h Maximum height of one VRAM slice.
 */
Sprite2::Sprite2(
    char *filename, Sint32 pack, Sint32 slice_w, Sint32 slice_h) {
    Uint16 clut;
    char *pixel_data_buf;
    Sint32 w;
    Sint32 h;
    Load8BitBMP_(filename, &pixel_data_buf, &w, &h, &clut);
    newSlicedImage2(
        pixel_data_buf, w, h, slice_w, slice_h, 8, clut);
    Mem_Delete(pixel_data_buf);
    if (pack != 0) {
        this->pack();
    }
    Sint32 slot = Get256SlotNumber(clut);
    Sint32 palY = Pal256Y;
    Sint32 palX = Pal256X;
    MakeTransparentClut2(palX, palY + slot);
}

/**
 * Decodes an 8-bit BMP held in memory, slices it, optionally packs it, and
 * sets the semi-transparency bit on the nonzero entries of its CLUT.
 *
 * @param buffer  In-memory BMP file.
 * @param pack Nonzero to upload the constructed slices to VRAM immediately.
 * @param slice_w Maximum width of one VRAM slice.
 * @param slice_h Maximum height of one VRAM slice.
 */
Sprite2::Sprite2(
    Uint8 *buffer, Sint32 pack, Sint32 slice_w, Sint32 slice_h) {
    Uint16 clut;
    char *pixel_data_buf;
    Sint32 w;
    Sint32 h;
    Load8BitBMP_2((char *)buffer, &pixel_data_buf, &w, &h, &clut);
    newSlicedImage2(
        pixel_data_buf, w, h, slice_w, slice_h, 8, clut);
    Mem_Delete(pixel_data_buf);
    if (pack != 0) {
        this->pack();
    }
    Sint32 slot = Get256SlotNumber(clut);
    Sint32 palY = Pal256Y;
    Sint32 palX = Pal256X;
    MakeTransparentClut2(palX, palY + slot);
}

/**
 * Destroy a sprite, freeing its 256-colour palette slot when BppShift is 1,
 * then destroying the SlicedImage2 base.
 */
Sprite2::~Sprite2() {
    if (BppShift == 1) {
        Free256Slot(Clut);
    }
}

/**
 * Replace the sprite's image with a new 8-bit BMP held in memory.
 *
 * The new bitmap's palette gets its own slot; the previous 256-colour slot is
 * freed when BppShift is 1.
 *
 * @param data  In-memory BMP file.
 */
void Sprite2::setData(void *data) {
    char *pixel_data_buf;
    Uint16 clut;
    Sint32 w;
    Sint32 h;
    Load8BitBMP_2((char *)data, &pixel_data_buf, &w, &h, &clut);
    if (BppShift == 1) {
        Free256Slot(Clut);
    }
    Clut = clut;
    SlicedImage2::setData(pixel_data_buf);
    Mem_Delete(pixel_data_buf);
}

/**
 * Return the image's width on screen at its current scale.
 *
 * @return Scaled screen width in pixels.
 */
Sint32 SlicedImage2::screenWidth() {
    return ((W << BppShift) * Scale) >> 12;
}

/**
 * Return the image's height on screen at its current scale.
 *
 * @return Scaled screen height in pixels.
 */
Sint32 SlicedImage2::screenHeight() {
    return (H * Scale) >> 12;
}

/**
 * Build a rotatable sprite from an 8-bit BMP file, with aspect correction
 * selected (AspectType 1).
 *
 * @param filename  8-bit BMP file to load.
 * @param pack Nonzero to upload the constructed slices to VRAM immediately.
 * @param slice_w Maximum width of one VRAM slice.
 * @param slice_h Maximum height of one VRAM slice.
 */
RotateSprite::RotateSprite(
    char *filename, Sint32 pack, Sint32 slice_w, Sint32 slice_h)
    : Sprite2(filename, pack, slice_w, slice_h) {
    AspectType = 1;
}

/**
 * Draw the sprite's slices as quads rotated about its justification point.
 *
 * Does nothing unless the image is packed. The quads go to the panel ordering
 * table; with AspectType 1 their screen Y offsets are scaled by 5/8.
 *
 * @param x  Screen X of the sprite's justification point.
 * @param y  Screen Y of the sprite's justification point.
 * @param rot  Twelve-bit rotation-table angle; values wrap every 4096 units.
 */
void RotateSprite::draw(Sint32 x, Sint32 y, Sint32 rot) {
    POLY_FT4 *apoly;
    Uint32 *pOT;
    Sint32 dux[2];
    Sint32 duy[2];
    Sint32 dvx[2];
    Sint32 dvy[2];
    Sint32 aspect;
    Sint32 just_ux;
    Sint32 just_uy;
    Sint32 just_vx;
    Sint32 just_vy;
    Sint32 just_u;
    Sint32 just_v;
    Sint32 xbig1;
    Sint32 ybig1;
    Sint32 slice_type_y;

    if (Packed == 0) {
        return;
    }

    pOT = pDoubleBuffer->PanelOT;

    switch (AspectType) {
    case 0:
        aspect = ONE;
        break;
    case 1:
        aspect = ONE * 5 / 8;
        break;
    }

    {
        Sint32 i;
        for (i = 0; i < 2; i++) {
            dux[i] = IMAGE_COS(rot);
            duy[i] = (-IMAGE_SIN(rot) * aspect) >> 12;
            dvx[i] = IMAGE_SIN(rot);
            dvy[i] = (IMAGE_COS(rot) * aspect) >> 12;
            dux[i] = (dux[i] * Scale) >> 12;
            duy[i] = (duy[i] * Scale) >> 12;
            dvx[i] = (dvx[i] * Scale) >> 12;
            dvy[i] = (dvy[i] * Scale) >> 12;
        }
    }

    just_ux = dux[0];
    dux[0] *= SliceW << BppShift;
    just_uy = duy[0];
    duy[0] *= SliceW << BppShift;
    dux[1] *= SliceTab[SliceCountX - 1].w << BppShift;
    duy[1] *= SliceTab[SliceCountX - 1].w << BppShift;
    just_vx = dvx[0];
    dvx[0] *= SliceH;
    just_vy = dvy[0];
    dvy[0] *= SliceH;
    dvx[1] *= SliceTab[SliceCountX * (SliceCountY - 1)].h;
    dvy[1] *= SliceTab[SliceCountX * (SliceCountY - 1)].h;

    just_u = JustX ? W << BppShift : 0;
    if (JustX == 1) {
        just_u >>= 1;
    }

    just_v = JustY ? H : 0;
    if (JustY == 1) {
        just_v >>= 1;
    }

    {
        Sint32 j;
        Sint32 entry;
        Sint32 rowLimit;
        Sint32 colLimit;
        Uint16 sliceCount;
        // Signed and unsigned views of the same 16-bit slice count.
        union {
            Sint16 signedCount;
            Uint16 unsignedCount;
        } nextCountBits;

        just_ux *= just_u;
        just_uy *= just_u;
        just_vx *= just_v;
        just_vy *= just_v;
        slice_type_y = 0;
        j = 0;
        sliceCount = SliceCountY;
        xbig1 = (x << 12) - just_ux - just_vx;
        ybig1 = (y << 12) - just_uy - just_vy;

        if (SliceCountY > 0) {
            entry = 0;
            do {
                Sint32 xbig2;
                Sint32 ybig2;
                Sint32 slice_type_x;
                if (j == (Sint16)sliceCount - 1) {
                    slice_type_y = 1;
                }

                {
                    Sint32 i;
                    xbig2 = xbig1;
                    ybig2 = ybig1;
                    slice_type_x = 0;
                    i = 0;
                    // sliceCount holds the column count here and the row
                    // count after each row.
                    sliceCount = SliceCountX;
                    if ((Sint16)sliceCount > 0) {
                        do {
                            if (i == (Sint16)sliceCount - 1) {
                                slice_type_x = 1;
                            }

                            apoly = (POLY_FT4 *)pPoly;
                            pPoly += sizeof(*apoly) / sizeof(*pPoly);
                            setPolyFT4(apoly);
                            setXY4(
                                apoly,
                                xbig2 >> 12,
                                ybig2 >> 12,
                                (xbig2 + dux[slice_type_x]) >> 12,
                                (ybig2 + duy[slice_type_x]) >> 12,
                                (xbig2 + dvx[slice_type_y]) >> 12,
                                (ybig2 + dvy[slice_type_y]) >> 12,
                                (xbig2 + dux[slice_type_x] +
                                 dvx[slice_type_y]) >> 12,
                                (ybig2 + duy[slice_type_x] +
                                 dvy[slice_type_y]) >> 12);

                            setUV4(
                                apoly,
                                (SliceTab[entry].x & 0x3f)
                                    << BppShift,
                                SliceTab[entry].y,
                                ((SliceTab[entry].x & 0x3f)
                                     << BppShift) +
                                    ((SliceTab[entry].w
                                      << BppShift) - 1),
                                SliceTab[entry].y,
                                (SliceTab[entry].x & 0x3f)
                                    << BppShift,
                                SliceTab[entry].h - 1 +
                                    SliceTab[entry].y,
                                ((SliceTab[entry].x & 0x3f)
                                     << BppShift) +
                                    ((SliceTab[entry].w
                                      << BppShift) - 1),
                                SliceTab[entry].h - 1 +
                                    SliceTab[entry].y);

                            setRGB0(
                                apoly,
                                R,
                                G,
                                B);
                            setSemiTrans(
                                apoly,
                                Transparent != 0);
                            setShadeTex(
                                apoly,
                                Shaded == 0);

                            apoly->tpage = getTPage(
                                2 - BppShift,
                                TransType,
                                SliceTab[entry].x,
                                SliceTab[entry].y);
                            apoly->clut = Clut;
                            addPrim(pOT, apoly);

                            xbig2 += dux[0];
                            ybig2 += duy[0];
                            entry++;
                            i++;
                            colLimit = SliceCountX;
                            nextCountBits.signedCount = SliceCountX;
                            sliceCount = nextCountBits.unsignedCount;
                        } while (i < colLimit);
                    }
                }

                j++;
                xbig1 += dvx[0];
                rowLimit = SliceCountY;
                sliceCount = SliceCountY;
                ybig1 += dvy[0];
            } while (j < rowLimit);
        }
    }
}
