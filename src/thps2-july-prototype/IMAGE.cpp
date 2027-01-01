// IMAGE.cpp -- Boxes and clipping, CLUT transparency, BMP loading, and the
// Image, SlicedImage2, Sprite2 and RotateSprite classes

#include "TYPES.h"
#include "GAMETYPES.h"
#include "PAL256.h"
#include "PDOUBLEBUFFER.h"
#include "MAIN.h"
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
#include "SPOOL.h"
#include "TEXTURE.h"
#include "FILEIO.h"
#include "RCOSSIN.h"

enum {
    /** Size of a slice when none is given. A polygon cannot name a texture column past 255. */
    LargestSliceSize = 255
};

/**
 * Copy a rectangle of pixel words from the source image into one slice.
 *
 * @param src  Source word at the upper left corner of this slice.
 * @param slice  Destination slice, including its width and height.
 * @param slicew  Number of words per slice row.
 * @param sliceh  Number of rows to copy.
 * @param sourceW  Number of words per row of the full image.
 * @param needsAllocation  Allocate the slice's buffer first.
 */
static inline void copyImageSlice(Uint16 *src, Slice *slice, Sint32 slicew, Sint32 sliceh, Sint32 sourceW, bool needsAllocation)
{
    Uint16 *in = src;
    Uint16 *out;
    if (needsAllocation)
    {
        slice->data = (Uint16 *)Mem_New(slicew * sliceh * sizeof(Uint16), SMALLHEAP, 1);
    }
    out = slice->data;
    for (Sint32 j = 0; j < sliceh; j++)
    {
        for (Sint32 i = 0; i < slicew; i++)
        {
            *out++ = *in++;
        }
        in += sourceW - slicew;
    }
    slice->w = slicew;
    slice->h = sliceh;
}

/** Writes the name for a texture that has none. Nothing calls it. */
void Image_ReportTexture()
{
    char Name[32];
    sprintf(Name, "unknown texture");
}

/**
 * Draw a semi-transparent rectangle that subtracts its color from the screen.
 *
 * @param x  Left edge in screen pixels.
 * @param y  Top edge in screen pixels.
 * @param w  Width in pixels.
 * @param h  Height in pixels.
 * @param r  Red to subtract.
 * @param g  Green to subtract.
 * @param b  Blue to subtract.
 */
void DrawTransparentBox2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Uint8 r, Uint8 g, Uint8 b)
{
    if ((Uint8 *)pPoly > PolyBufferEnd) return;
    POLY_F4 *poly = (POLY_F4 *)pPoly;
    pPoly = (Uint32 *)(poly + 1);
    setPolyF4(poly);
    setRGB0(poly, r, g, b);
    setXY4(poly, x, y, x + w, y, x, y + h, x + w, y + h);
    setSemiTrans(poly, 1);
    addPrim(pDoubleBuffer->PanelOT, poly);

    if ((Uint8 *)pPoly > PolyBufferEnd) return;
    // The page has 16 bits per pixel.
    Uint16 tpage = GetTPage(Texture16Bit, TransSubtract, 0, 0);
    DR_MODE *mode = (DR_MODE *)pPoly;
    pPoly = (Uint32 *)(mode + 1);
    SetDrawMode(mode, 0, 1, tpage, 0);
    addPrim(pDoubleBuffer->PanelOT, mode);
}

/**
 * Draw a rectangle in one color on the panel.
 *
 * @param x  Left edge in screen pixels.
 * @param y  Top edge in screen pixels.
 * @param w  Width in pixels.
 * @param h  Height in pixels.
 * @param r  Red.
 * @param g  Green.
 * @param b  Blue.
 */
void DrawColoredBox2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Uint8 r, Uint8 g, Uint8 b)
{
    if ((Uint8 *)pPoly > PolyBufferEnd) return;
    POLY_F4 *poly = (POLY_F4 *)pPoly;
    pPoly = (Uint32 *)(poly + 1);
    setPolyF4(poly);
    setRGB0(poly, r, g, b);
    setXY4(poly, x, y, x + w, y, x, y + h, x + w, y + h);
    addPrim(pDoubleBuffer->PanelOT, poly);
}

/**
 * Clip to a box what is drawn after it: a list is drawn from its last entry to its
 * first, so that is what was added to the same entry before it, and lower entries.
 *
 * @param x  Left edge in screen pixels.
 * @param y  Top edge, relative to the current display buffer's Top.
 * @param w  Width in pixels.
 * @param h  Height in pixels.
 * @param drawFirst  Clip the last entry of the first viewport when set, else
 *                   the panel ordering table.
 */
void SetClippingBox2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 drawFirst)
{
    RECT r;
    DR_AREA *pClip = (DR_AREA *)pPoly;
    Uint32 *pOT;

    r.x = x;
    r.y = pDoubleBuffer->Top + y;
    r.w = w;
    r.h = h;
    if ((Uint8 *)pPoly > PolyBufferEnd) return;
    SetDrawArea(pClip, &r);
    if (drawFirst != 0)
    {
        pOT = &pDoubleBuffer->OrderingTable[OTSIZE - 1];
    }
    else
    {
        pOT = pDoubleBuffer->PanelOT;
    }
    addPrim(pOT, pClip);
    pPoly = (Uint32 *)(pClip + 1);
}

/**
 * Reads the CLUT at (x, y) back from VRAM, sets the semi-transparency bit on
 * every nonzero entry, and uploads it again.
 *
 * @param x  VRAM X coordinate of the CLUT.
 * @param y  VRAM Y coordinate of the CLUT.
 * @param bpp  Bits per pixel: 4 for a palette of 16 colors, else 256.
 */
void MakeTransparentClut2(Sint32 x, Sint32 y, Sint32 bpp)
{
    RECT temp;
    Sint32 colors = Bmp8PaletteSize;
    if (bpp == 4) colors = Palette16ColorCount;
    Uint16 *buf = (Uint16 *)Mem_New(Bmp8PaletteSize * sizeof(Uint16), BIGHEAP, 1);
    temp.x = x;
    temp.y = y;
    temp.w = colors;
    temp.h = 1;
    StoreImage(&temp, (unsigned long *)buf);
    DrawSync(0);
    Uint16 *buf2 = buf;
    for (Sint32 i = 0; i < colors; i++, buf2++)
    {
        if (*buf2 != 0) *buf2 |= PaletteSemiTransparent;
    }
    LoadImage(&temp, (unsigned long *)buf);
    DrawSync(0);
    Mem_Delete(buf);
}

/**
 * Return the bits per pixel of a bitmap file in memory.
 *
 * @param pData  Complete in-memory BMP file.
 * @return 4 or 8 for the files the game has.
 */
Sint32 GetBitmapDepth(char *pData)
{
    const BmpHeader *header = (const BmpHeader *)pData;
    return header->BitsPerPixel;
}

/**
 * Decode a 4-bit BMP palette and bottom-up pixel rows into PSX image data.
 *
 * Magenta palette entries become transparent (0) and black entries are stored
 * with the semi-transparency bit set so that they stay opaque. The two pixels
 * of each byte change places. Each row is padded out to a four-byte width with
 * the last magenta entry, or entry 0 when the palette has none.
 *
 * @param pData  Complete in-memory BMP file.
 * @param data  Receives the allocated, top-down pixel buffer.
 * @param ww  Receives the image width of the padded rows.
 * @param hh  Receives the image height.
 * @param clut  Receives the uploaded palette's CLUT identifier.
 * @return 1 after the palette and pixel data have been decoded.
 */
Sint32 Load4BitBMP_2(char *pData, char **data, Sint32 *ww, Sint32 *hh, Uint16 *clut)
{
    Sint32 clutx;
    Sint32 cluty;
    Sint32 w;
    Sint32 h;
    Sint32 colors;
    Sint32 transparent_color;
    Uint16 colorTab[Palette16ColorCount];
    char *pColor;
    RECT r;
    Sint32 pad;
    char *in;
    char *out;

    const BmpHeader *header = (const BmpHeader *)pData;
    *data = 0;
    colors = header->ColorsUsed[0];
    w = header->Width[0];
    h = header->Height[0];
    if (colors == 0)
    {
        colors = Palette16ColorCount;
    }
    pColor = pData + sizeof(BmpHeader);
    transparent_color = 0;
    for (Sint32 i = 0; i < colors; i++)
    {
        Uint32 b = pColor[0];
        Uint32 g = pColor[1];
        Uint32 r = pColor[2];
        if (b >= Bmp8MagentaLevel && g == 0 && r >= Bmp8MagentaLevel)
        {
            transparent_color = i;
            colorTab[i] = 0;
        }
        else
        {
            b >>= PaletteComponentShift;
            g >>= PaletteComponentShift;
            r >>= PaletteComponentShift;
            if (b == 0 && g == 0 && r == 0)
                colorTab[i] = PaletteOpaqueBlack;
            else
                colorTab[i] = r + ((b << 10) + (g << 5));
        }
        pColor += Bmp8PaletteEntryBytes;
    }
    clutx = Pal16X;
    cluty = Pal16Y + GetFree16Slot();
    r.x = clutx;
    r.y = cluty;
    r.w = Palette16ColorCount;
    r.h = 1;
    LoadImage(&r, (unsigned long *)colorTab);
    DrawSync(0);

    Sint32 rowBytes = w >> 1;
    pad = 4 - rowBytes % 4;
    if (pad == 4)
    {
        pad = 0;
    }
    rowBytes += pad;

    // The rows are padded already: this is three bytes more than each of them needs.
    *data = (char *)Mem_New((rowBytes + 3) * h, BIGHEAP, 1);
    in = pData + (colors * Bmp8PaletteEntryBytes + sizeof(BmpHeader));
    out = *data + (h - 1) * rowBytes;
    for (Sint32 j = 0; j < h; j++, out -= rowBytes * 2)
    {
        for (Sint32 i = 0; i < rowBytes - pad; i++)
        {
            Uint8 pixels = *in++;
            *out++ = (pixels >> 4) + (pixels << 4);
        }
        for (Sint32 i = 0; i < pad; i++)
        {
            // Both halves of the byte are the transparent color.
            *out++ = transparent_color * 0x11;
            in++;
        }
    }
    *ww = rowBytes * 2;
    *hh = h;
    *clut = GetClut(clutx, cluty);
    return 1;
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
Sint32 Load8BitBMP_2(char *pData, char **data, Sint32 *ww, Sint32 *hh, Uint16 *clut)
{
    Sint32 clutx;
    Sint32 cluty;
    Sint32 w;
    Sint32 h;
    Sint32 colors;
    Sint32 transparent_color;
    Uint16 colorTab[Bmp8PaletteSize];
    char *pColor;
    RECT r;
    Sint32 pad;
    char *in;
    char *out;

    const BmpHeader *header = (const BmpHeader *)pData;
    *data = 0;
    w = header->Width[0];
    colors = header->ColorsUsed[0];
    h = header->Height[0];
    if (colors == 0)
    {
        colors = Bmp8PaletteSize;
    }
    pColor = pData + sizeof(BmpHeader);
    transparent_color = 0;
    for (Sint32 i = 0; i < colors; i++)
    {
        Uint16 r;
        Uint16 g;
        Uint16 b;
        b = pColor[0];
        g = pColor[1];
        r = pColor[2];
        if (b >= Bmp8MagentaLevel && g == 0 && r >= Bmp8MagentaLevel)
        {
            transparent_color = i;
            colorTab[i] = 0;
        }
        else
        {
            b >>= PaletteComponentShift;
            g >>= PaletteComponentShift;
            r >>= PaletteComponentShift;
            if (b == 0 && g == 0 && r == 0)
                colorTab[i] = PaletteOpaqueBlack;
            else
                colorTab[i] = r + ((b << 10) + (g << 5));
        }
        pColor += Bmp8PaletteEntryBytes;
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
    if (pad > 0)
    {
        pad = 4 - pad;
    }
    w += pad;

    // Allocate pixel buffer and copy rows (BMP is bottom-up)
    *data = (char *)Mem_New(w * h, SMALLHEAP, 1);
    in = pData + (colors * Bmp8PaletteEntryBytes + sizeof(BmpHeader));
    out = *data + (h - 1) * w;
    for (Sint32 j = 0; j < h; j++, out -= w * 2)
    {
        for (Sint32 i = 0; i < w - pad; i++)
        {
            *out++ = *in++;
        }
        for (Sint32 i = 0; i < pad; i++)
        {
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
 * Load a 4-bit or 8-bit BMP file and decode it.
 *
 * @param file  BMP filename to open.
 * @param data  Receives the allocated decoded pixel buffer.
 * @param ww  Receives the four-byte-aligned image width.
 * @param hh  Receives the image height.
 * @param clut  Receives the uploaded palette's CLUT identifier.
 * @param bpp  Receives the bits per pixel.
 * @return 1 on success, or 0 if the file cannot be opened or buffered.
 */
Sint32 LoadNBitBMP_(char *file, char **data, Sint32 *ww, Sint32 *hh, Uint16 *clut, Sint32 *bpp)
{
    Sint32 size = FileIO_Open(file);
    if (size <= 0)
    {
        printf("\nFile %s not found", file);
        return 0;
    }
    char *pData = (char *)Mem_New(size, BIGHEAP, 1);
    if (pData == 0)
    {
        printf("\nNot enough memory to load %s", file);
        return 0;
    }
    FileIO_Load(pData);
    FileIO_Sync();
    *bpp = GetBitmapDepth(pData);
    if (*bpp == 4)
    {
        Load4BitBMP_2(pData, data, ww, hh, clut);
    }
    else
    {
        Load8BitBMP_2(pData, data, ww, hh, clut);
    }
    Mem_Delete(pData);
    return 1;
}

/**
 * Construct an untinted, unscaled, opaque, unshaded image justified to its
 * top-left corner.
 */
Image::Image()
{
    Transparent = false;
    Shaded = false;
    TransType = TransAverage;
    // 0x80 is the neutral (untinted) color value.
    B = G = R = 128;
    JustX = JUST_LEFT;
    JustY = JUST_TOP;
    Scale = ONE;
}

/**
 * Construct an empty sliced image with no slice table, neither in memory nor
 * packed.
 */
SlicedImage2::SlicedImage2()
{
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
 * @param slice_width   Maximum slice width in pixels, or 0 for LargestSliceSize.
 * @param slice_height  Maximum slice height in pixels, or 0 for LargestSliceSize.
 * @param bpp           Bits per pixel: 4, 8, or any other value for 16.
 * @param clut          CLUT identifier used when drawing the slices.
 */
SlicedImage2::SlicedImage2(void *pData, Sint32 width, Sint32 height, Sint32 slice_width, Sint32 slice_height, Uint8 bpp, Uint16 clut)
{
    InMemory = 0;
    Packed = 0;
    SliceTab = 0;
    newSlicedImage2(pData, width, height, slice_width, slice_height, bpp, clut);
}

/**
 * Destroy a sliced image: release its VRAM rectangles, copied pixels and slice
 * table.
 */
SlicedImage2::~SlicedImage2()
{
    if (Packed != 0)
    {
        unpack();
    }
    if (InMemory != 0)
    {
        removeFromMemory();
    }
    if (SliceTab != 0)
    {
        Mem_Delete(SliceTab);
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
 * @param slice_width   Maximum slice width in pixels, or 0 for LargestSliceSize.
 * @param slice_height  Maximum slice height in pixels, or 0 for LargestSliceSize.
 * @param bpp           Bits per pixel: 4, 8, or any other value for 16.
 * @param clut          CLUT identifier used when drawing the slices.
 */
void SlicedImage2::newSlicedImage2(void *pData, Sint32 width, Sint32 height, Sint32 slice_width, Sint32 slice_height, Uint8 bpp, Uint16 clut)
{
    W = width;
    H = height;
    SliceW = slice_width;
    SliceH = slice_height;
    Clut = clut;
    BppShift = bpp == 4 ? 2 : (bpp == 8 ? 1 : 0);
    if (SliceW == 0)
    {
        SliceW = LargestSliceSize;
    }
    if (SliceH == 0)
    {
        SliceH = LargestSliceSize;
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
void SlicedImage2::setData(void *data)
{
    Sint32 remX = W % SliceW;
    if (remX == 0)
    {
        remX = SliceW;
    }
    Sint32 remY = H % SliceH;
    if (remY == 0)
    {
        remY = SliceH;
    }

    if (!InMemory)
    {
        SliceCountX = (W + SliceW - 1) / SliceW;
        SliceCountY = (H + SliceH - 1) / SliceH;
        SliceTab = (Slice *)Mem_New(SliceCountX * sizeof(Slice) * SliceCountY, SMALLHEAP, 1);
    }

    Uint16 *line_start = (Uint16 *)data;
    Sint32 j;
    for (j = 0; j < SliceCountY - 1; j++)
    {
        Uint16 *in = line_start;
        Sint32 i;
        for (i = 0; i < SliceCountX - 1; i++)
        {
            copyImageSlice(in, &SliceTab[j * SliceCountX + i], SliceW, SliceH, W, !InMemory);
            in += SliceW;
        }
        copyImageSlice(in, &SliceTab[j * SliceCountX + i], remX, SliceH, W, !InMemory);
        line_start += W * SliceH;
    }

    Uint16 *in = line_start;
    Sint32 i;
    for (i = 0; i < SliceCountX - 1; i++)
    {
        copyImageSlice(in, &SliceTab[j * SliceCountX + i], SliceW, remY, W, !InMemory);
        in += SliceW;
    }
    copyImageSlice(in, &SliceTab[j * SliceCountX + i], remX, remY, W, !InMemory);

    InMemory = 1;
    if (Packed != 0)
    {
        repack();
    }
}

/**
 * Free every slice's pixel buffer and mark the image as not in memory.
 */
void SlicedImage2::removeFromMemory()
{
    for (Sint32 i = 0; i < SliceCountX * SliceCountY; i++)
    {
        Mem_Delete(SliceTab[i].data);
        SliceTab[i].data = 0;
    }
    InMemory = 0;
}

/**
 * Allocate a VRAM rectangle for each slice, record its position, mark the
 * image packed, and upload the pixels.
 *
 * Pack_NoBottom and Pack_NoRight are set while the rectangles are allocated
 * and restored afterward.
 */
void SlicedImage2::pack()
{
    Sint32 temp1 = Pack_NoBottom;
    Sint32 temp2 = Pack_NoRight;
    Pack_NoBottom = 1;
    Pack_NoRight = 1;
    for (Sint32 i = 0; i < SliceCountX * SliceCountY; i++)
    {
        Sint32 x, y;
        Pack_Pack(PackInPage, SliceTab[i].w << BppShift, SliceTab[i].h, &x, &y, 16 >> BppShift, PackAnywhere, 0);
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
void SlicedImage2::repack()
{
    RECT r;
    for (Sint32 j = 0; j < SliceCountY; j++)
    {
        for (Sint32 i = 0; i < SliceCountX; i++)
        {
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
void SlicedImage2::unpack()
{
    for (Sint32 i = 0; i < SliceCountX * SliceCountY; i++)
    {
        Pack_Unpack(SliceTab[i].x, SliceTab[i].y);
    }
    Packed = 0;
}

/**
 * Draw every slice as a textured quad using the image's scale, color,
 * transparency and CLUT.
 *
 * Does nothing unless the image is packed. JustX and JustY place the
 * position at the left/top (0), center (1) or right/bottom (other values) of
 * the image. Implausible slice counts, bit-depth shifts, slice sizes and VRAM
 * positions print a warning. Stops when the primitive buffer is full.
 *
 * @param x  Screen X of the image's justification point.
 * @param y  Screen Y of the image's justification point.
 * @param drawFirst Draw at the last entry of the first viewport when set.
 *                  Otherwise use the panel ordering table.
 */
void SlicedImage2::draw(Sint32 x, Sint32 y, Sint32 drawFirst)
{
    POLY_FT4 *apoly;
    Uint32 *pOT;
    Sint32 just_x;
    Sint32 just_y;
    Sint32 dx;
    Sint32 dy;
    Sint32 index;
    Sint32 yt;

    if (Packed == 0)
    {
        return;
    }

    if (drawFirst != 0)
    {
        pOT = &pDoubleBuffer->OrderingTable[OTSIZE - 1];
    }
    else
    {
        pOT = pDoubleBuffer->PanelOT;
    }

    just_x = JustX ? W << BppShift : 0;
    if (JustX == JUST_CENTER)
    {
        just_x >>= 1;
    }

    just_y = JustY ? H : 0;
    if (JustY == JUST_CENTER)
    {
        just_y >>= 1;
    }

    just_x = (just_x * Scale) >> FRACBITS;
    just_y = (just_y * Scale) >> FRACBITS;
    dx = ((SliceW << BppShift) * Scale) >> FRACBITS;
    dy = (SliceH * Scale) >> FRACBITS;
    index = 0;
    yt = y - just_y;

    // A mistake of the original: the rows are tested twice, and the columns not at all.
    if (SliceCountY < 1 || SliceCountY > 15)
    {
        printf("weird SliceCountY\n");
    }
    if (SliceCountY < 1 || SliceCountY > 15)
    {
        printf("weird SliceCountY\n");
    }
    if (BppShift < 0 || BppShift > 2)
    {
        printf("weird BppShift %d\n", BppShift);
    }

    for (Sint32 j = 0; j < SliceCountY; j++)
    {
        Sint32 xt = x - just_x;
        for (Sint32 i = 0; i < SliceCountX; i++)
        {
            if (SliceW < SliceTab[index].w)
            {
                printf("weird slice width\n");
            }
            if (SliceTab[index].h > SliceH)
            {
                printf("weird slice height\n");
            }
            if (SliceTab[index].x < 512 || SliceTab[index].x > 1023)
            {
                printf("weird slice x loc\n");
            }
            if ((Uint16)SliceTab[index].y >= 512)
            {
                printf("weird slice y loc\n");
            }

            apoly = (POLY_FT4 *)pPoly;
            if ((Uint8 *)pPoly > PolyBufferEnd) return;
            pPoly = (Uint32 *)(apoly + 1);
            setPolyFT4(apoly);
            setXY4(apoly,
                   xt,
                   yt,
                   xt + (((SliceTab[index].w << BppShift) * Scale) >> FRACBITS),
                   yt,
                   xt,
                   yt + ((SliceTab[index].h * Scale) >> FRACBITS),
                   xt + (((SliceTab[index].w << BppShift) * Scale) >> FRACBITS),
                   yt + ((SliceTab[index].h * Scale) >> FRACBITS));
            // Page origins are spaced 64 words apart in X and 256 rows in Y.
            setUV4(apoly,
                   (SliceTab[index].x & (PageWidth - 1)) << BppShift,
                   SliceTab[index].y & (PageSize - 1),
                   (SliceTab[index].w + (SliceTab[index].x & (PageWidth - 1))) << BppShift,
                   SliceTab[index].y & (PageSize - 1),
                   (SliceTab[index].x & (PageWidth - 1)) << BppShift,
                   (SliceTab[index].y & (PageSize - 1)) + SliceTab[index].h,
                   (SliceTab[index].w + (SliceTab[index].x & (PageWidth - 1))) << BppShift,
                   (SliceTab[index].y & (PageSize - 1)) + SliceTab[index].h);
            setRGB0(apoly, R, G, B);
            setSemiTrans(apoly, Transparent != 0);
            setShadeTex(apoly, Shaded == 0);

            xt += dx;
            apoly->tpage = getTPage(2 - BppShift, TransType, SliceTab[index].x, SliceTab[index].y);
            apoly->clut = Clut;
            addPrim(pOT, apoly);

            index++;
        }
        yt += dy;
    }
}

/**
 * Loads a BMP file, slices it, optionally packs it, and sets the
 * semi-transparency bit on the nonzero entries of its CLUT.
 *
 * @param filename  4-bit or 8-bit BMP file to load.
 * @param pack Nonzero to upload the constructed slices to VRAM immediately.
 * @param slice_w Maximum width of one VRAM slice.
 * @param slice_h Maximum height of one VRAM slice.
 */
Sprite2::Sprite2(char *filename, Sint32 pack, Sint32 slice_w, Sint32 slice_h)
{
    char *pixel_data_buf;
    Sint32 w;
    Sint32 h;
    Uint16 clut;
    Sint32 bpp;
    LoadNBitBMP_(filename, &pixel_data_buf, &w, &h, &clut, &bpp);
    newSlicedImage2(pixel_data_buf, w, h, slice_w, slice_h, bpp, clut);
    Mem_Delete(pixel_data_buf);
    if (pack != 0)
    {
        this->pack();
    }
    if (bpp == 8)
    {
        MakeTransparentClut2(Pal256X, Pal256Y + Get256SlotNumber(clut), bpp);
    }
    else
    {
        MakeTransparentClut2(Pal16X, Pal16Y + Get16SlotNumber(clut), bpp);
    }
}

/**
 * Decodes a BMP held in memory, slices it, optionally packs it, and sets the
 * semi-transparency bit on the nonzero entries of its CLUT.
 *
 * @param buffer  In-memory 4-bit or 8-bit BMP file.
 * @param pack Nonzero to upload the constructed slices to VRAM immediately.
 * @param slice_w Maximum width of one VRAM slice.
 * @param slice_h Maximum height of one VRAM slice.
 */
Sprite2::Sprite2(Uint8 *buffer, Sint32 pack, Sint32 slice_w, Sint32 slice_h)
{
    char *pixel_data_buf;
    Sint32 w;
    Sint32 h;
    Uint16 clut;
    char *pBitmap = (char *)buffer;
    Sint32 bpp = GetBitmapDepth(pBitmap);
    if (bpp == 4)
    {
        Load4BitBMP_2(pBitmap, &pixel_data_buf, &w, &h, &clut);
    }
    else
    {
        Load8BitBMP_2(pBitmap, &pixel_data_buf, &w, &h, &clut);
    }
    newSlicedImage2(pixel_data_buf, w, h, slice_w, slice_h, bpp, clut);
    Mem_Delete(pixel_data_buf);
    if (pack != 0)
    {
        this->pack();
    }
    if (bpp == 8)
    {
        MakeTransparentClut2(Pal256X, Pal256Y + Get256SlotNumber(clut), bpp);
    }
    else
    {
        MakeTransparentClut2(Pal16X, Pal16Y + Get16SlotNumber(clut), bpp);
    }
}

/**
 * Destroy a sprite, freeing its palette slot, then destroying the
 * SlicedImage2 base.
 */
Sprite2::~Sprite2()
{
    if (BppShift == 1)
    {
        Free256Slot(Clut);
    }
    else if (BppShift == 2)
    {
        Free16Slot(Clut);
    }
}

/**
 * Replace the sprite's image with a new BMP of the same size and depth held in
 * memory.
 *
 * The new bitmap's palette gets its own slot; the previous slot is freed.
 *
 * @param data  In-memory BMP file.
 */
void Sprite2::setData(void *data)
{
    char *pixel_data_buf;
    Sint32 w;
    Sint32 h;
    Uint16 clut;
    if (BppShift == 1)
    {
        Load8BitBMP_2((char *)data, &pixel_data_buf, &w, &h, &clut);
    }
    else if (BppShift == 2)
    {
        Load4BitBMP_2((char *)data, &pixel_data_buf, &w, &h, &clut);
    }
    if (BppShift == 1)
    {
        Free256Slot(Clut);
    }
    else if (BppShift == 2)
    {
        Free16Slot(Clut);
    }
    Clut = clut;
    SlicedImage2::setData(pixel_data_buf);
    Mem_Delete(pixel_data_buf);
}

/**
 * Turn the sprite's 256-color palette into shades of gray.
 *
 * Every color, even the transparent one, becomes a gray of 55 percent of its
 * average brightness, with the semi-transparency bit set.
 */
void Sprite2::GrayClut()
{
    RECT r;
    Sint32 x = Pal256X;
    Sint32 y = Pal256Y + Get256SlotNumber(Clut);
    Uint16 *colors = (Uint16 *)Mem_New(Bmp8PaletteSize * sizeof(Uint16), BIGHEAP, 1);
    r.x = x;
    r.y = y;
    r.w = Bmp8PaletteSize;
    r.h = 1;
    StoreImage(&r, (unsigned long *)colors);
    Uint16 *entry = colors;
    for (Sint32 i = 0; i < Bmp8PaletteSize; i++, entry++)
    {
        Uint32 b = (*entry >> 10) & PaletteComponentMask;
        Uint32 g = (*entry >> 5) & PaletteComponentMask;
        Uint32 r = *entry & PaletteComponentMask;
        Uint32 gray = (b + g + r) * 550 / 3000;
        *entry = PaletteSemiTransparent | ((gray << 10) + (gray << 5) + gray);
    }
    LoadImage(&r, (unsigned long *)colors);
    DrawSync(0);
    Mem_Delete(colors);
}

/**
 * Return the image's width on screen at its current scale.
 *
 * @return Scaled screen width in pixels.
 */
Sint32 SlicedImage2::screenWidth()
{
    return ((W << BppShift) * Scale) >> FRACBITS;
}

/**
 * Return the image's height on screen at its current scale.
 *
 * @return Scaled screen height in pixels.
 */
Sint32 SlicedImage2::screenHeight()
{
    return (H * Scale) >> FRACBITS;
}

/**
 * Build a rotatable sprite from a 4-bit or 8-bit BMP file, with aspect
 * correction selected (TallPixels).
 *
 * @param filename  4-bit or 8-bit BMP file to load.
 * @param pack Nonzero to upload the constructed slices to VRAM immediately.
 * @param slice_w Maximum width of one VRAM slice.
 * @param slice_h Maximum height of one VRAM slice.
 */
RotateSprite::RotateSprite(char *filename, Sint32 pack, Sint32 slice_w, Sint32 slice_h) : Sprite2(filename, pack, slice_w, slice_h)
{
    AspectType = TallPixels;
}

/**
 * Draw the sprite's slices as quads rotated about its justification point.
 *
 * Does nothing unless the image is packed. The quads go to the panel ordering
 * table; with TallPixels their screen Y offsets are scaled by 5/8. Stops when
 * the primitive buffer is full.
 *
 * @param x  Screen X of the sprite's justification point.
 * @param y  Screen Y of the sprite's justification point.
 * @param rot  Twelve-bit rotation-table angle; values wrap every 4096 units.
 */
void RotateSprite::draw(Sint32 x, Sint32 y, Sint32 rot)
{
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

    if (Packed == 0)
    {
        return;
    }

    pOT = pDoubleBuffer->PanelOT;

    switch (AspectType)
    {
    case SquarePixels: aspect = ONE; break;
    case TallPixels: aspect = ONE * 5 / 8; break;
    }

    for (Sint32 i = 0; i < 2; i++)
    {
        dux[i] = Cosine(rot);
        duy[i] = (-Sine(rot) * aspect) >> FRACBITS;
        dvx[i] = Sine(rot);
        dvy[i] = (Cosine(rot) * aspect) >> FRACBITS;
        dux[i] = (dux[i] * Scale) >> FRACBITS;
        duy[i] = (duy[i] * Scale) >> FRACBITS;
        dvx[i] = (dvx[i] * Scale) >> FRACBITS;
        dvy[i] = (dvy[i] * Scale) >> FRACBITS;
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
    if (JustX == JUST_CENTER)
    {
        just_u >>= 1;
    }

    just_v = JustY ? H : 0;
    if (JustY == JUST_CENTER)
    {
        just_v >>= 1;
    }

    just_ux *= just_u;
    just_uy *= just_u;
    just_vx *= just_v;
    just_vy *= just_v;
    slice_type_y = 0;
    xbig1 = (x << FRACBITS) - just_ux - just_vx;
    ybig1 = (y << FRACBITS) - just_uy - just_vy;

    Sint32 entry = 0;
    for (Sint32 j = 0; j < SliceCountY; j++)
    {
        if (j == SliceCountY - 1)
        {
            slice_type_y = 1;
        }

        Sint32 xbig2 = xbig1;
        Sint32 ybig2 = ybig1;
        Sint32 slice_type_x = 0;
        for (Sint32 i = 0; i < SliceCountX; i++)
        {
            if (i == SliceCountX - 1)
            {
                slice_type_x = 1;
            }

            if ((Uint8 *)pPoly > PolyBufferEnd) return;
            apoly = (POLY_FT4 *)pPoly;
            pPoly = (Uint32 *)(apoly + 1);
            setPolyFT4(apoly);
            setXY4(apoly,
                   xbig2 >> FRACBITS,
                   ybig2 >> FRACBITS,
                   (xbig2 + dux[slice_type_x]) >> FRACBITS,
                   (ybig2 + duy[slice_type_x]) >> FRACBITS,
                   (xbig2 + dvx[slice_type_y]) >> FRACBITS,
                   (ybig2 + dvy[slice_type_y]) >> FRACBITS,
                   (xbig2 + dux[slice_type_x] + dvx[slice_type_y]) >> FRACBITS,
                   (ybig2 + duy[slice_type_x] + dvy[slice_type_y]) >> FRACBITS);
            setUV4(apoly,
                   (SliceTab[entry].x & (PageWidth - 1)) << BppShift,
                   SliceTab[entry].y,
                   ((SliceTab[entry].x & (PageWidth - 1)) << BppShift) + ((SliceTab[entry].w << BppShift) - 1),
                   SliceTab[entry].y,
                   (SliceTab[entry].x & (PageWidth - 1)) << BppShift,
                   SliceTab[entry].h - 1 + SliceTab[entry].y,
                   ((SliceTab[entry].x & (PageWidth - 1)) << BppShift) + ((SliceTab[entry].w << BppShift) - 1),
                   SliceTab[entry].h - 1 + SliceTab[entry].y);
            setRGB0(apoly, R, G, B);
            setSemiTrans(apoly, Transparent != 0);
            setShadeTex(apoly, Shaded == 0);

            apoly->tpage = getTPage(2 - BppShift, TransType, SliceTab[entry].x, SliceTab[entry].y);
            apoly->clut = Clut;
            addPrim(pOT, apoly);

            xbig2 += dux[0];
            ybig2 += duy[0];
            entry++;
        }

        xbig1 += dvx[0];
        ybig1 += dvy[0];
    }
}

/**
 * Load an 8-bit bitmap file over a texture that is in video memory, with its
 * palette.
 *
 * @param Checksum  Checksum of the texture to replace; only a message is printed
 *                  when no such texture is loaded.
 * @param pBuf  Complete in-memory BMP file.
 * The last argument is the texture's name. Nothing here uses it.
 */
void ReplaceTextureData(Uint32 Checksum, char *pBuf, char *)
{
    Texture *pTexture = Spool_FindTextureEntry(Checksum);

    if (!pTexture)
    {
        printf("Could not find texture %x\n", Checksum);
    }
    else
    {
        DownloadBMP(pBuf, pTexture->x, pTexture->y, Pal256X, Pal256Y + pTexture->pPalette->slot);
    }
}
