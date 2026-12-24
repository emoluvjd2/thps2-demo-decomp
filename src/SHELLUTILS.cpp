// SHELLUTILS.cpp -- Shell graphics: BMP loading, sliced VRAM images, sprites, vertical menus

#include "TYPES.h"
#include "globals.h"
#include "DB.h"
#include "OTENTRY.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include "BMR.h"
#include "BMP8.h"

#include "PAL256.h"

// Asynchronous file loading.
#include "FILEIO.h"

// Palette slot allocation.
#include "PAL.h"

// Text drawing and controller input used by the menu classes below.
#include "MESS.h"
#include "PAD.h"

// Active display buffer.
#include "PDOUBLEBUFFER.h"
#include "MEM.h"
#include "PACK.h"
#include <STDIO.H>
#include <STRINGS.H>
#include "HIRESMODE.h"

#include "SPRITE.h"

/** Captured screen rectangle used to erase transient shell graphics. */
struct EraseSprite : CClass {
    RECT mR;
    unsigned long *mData;

    /** Release the screen-image buffer owned by this erase sprite. */
    ~EraseSprite();
};

/** Circular buffer of controller states used by shell input. */
struct PadBuffer : CClass {
    /** Class-wide flag for ignoring the second controller's input. */
    static Sint32 mIgnoreTwo;

    Sint32 entries;
    Sint32 down;
    Sint32 buffer[64];
    Sint32 first;
    Sint32 last;
    Sint32 current;
    Sint32 mWhich_pad;

    /** Start buffering input from one controller, or both when passed -1. */
    PadBuffer(Sint32 which);
};

#include "SHELLUTILS.h"

/** Non-interactive vertical dialog rendered with menu item geometry. */
struct VerticalDialog : public VerticalMenu {
    /** Destroy the inherited vertical-menu state. */
    ~VerticalDialog();
    /** Draw every dialog item and its erase sprite. */
    void draw();
};

// Bitmap loading constants
/** Diagnostic emitted when a bitmap is not in the expected 8-bit format. */
static const char ShellInvalidBitmapDepthMessage[] =
        "\nNot 8 bits per pixel, is %d bits per pixel";

/**
 * Shell ordering-table entry that the next shell primitive is added at; each
 * primitive steps it back one. OT_half is cleared with it by ResetOT.
 */
Sint32 OT_entry = DbViewportEntries;
static Sint32 OT_half = 0;

/** Report an out-of-range shell ordering-table entry before drawing. */
static inline void CheckShellOTEntry()
{
    if (OT_entry < 0 || OT_entry >= 2 * DbViewportEntries)
        printf("\nOT_entry is %d", OT_entry);
}

// Functions

/**
 * Decode an 8-bit BMP held in memory.
 *
 * The palette is converted to 15-bit colour and uploaded to a free 256-colour
 * CLUT slot: magenta entries (both outer channels at least 0xF8, green 0)
 * become colour 0 and mark the transparent index, and entries that reduce to
 * black become 0x8000. Pixel rows are copied into a new buffer in reverse row
 * order, each padded to a multiple of four pixels with the transparent index.
 *
 * @param pData  BMP file contents; freed once decoded.
 * @param data  Receives the allocated pixel buffer.
 * @param ww  Receives the padded width.
 * @param hh  Receives the height.
 * @param clut  Receives the CLUT holding the uploaded palette.
 * @return 1 after decoding and uploading the palette, or 0 for a non-8-bit BMP.
 */
Sint32 Load8BitBMP2(char *pData, char **data, Sint32 *ww, Sint32 *hh, Uint16 *clut)
{
    Sint32 clutx;
    Sint32 cluty;
    Sint32 w;
    Sint32 h;
    Sint32 bpp;
    Sint32 colors;
    Sint32 transparent_color;
    Uint16 colorTab[Bmp8PaletteSize];
    char *pColor;
    RECT r;
    Sint32 pad;
    char *in;
    char *out;

    const Uint16 *header = (const Uint16 *)pData;
    *data = 0;
    w = header[Bmp8WidthWord];
    bpp = header[Bmp8DepthWord];
    h = header[Bmp8HeightWord];
    if (bpp != 8)
    {
        printf(ShellInvalidBitmapDepthMessage, bpp);
        return 0;
    }

    colors = header[Bmp8ColorCountWord];
    pColor = pData + Bmp8PaletteOffset;
    if (colors == 0)
    {
        colors = Bmp8PaletteSize;
    }

    Sint32 i = 0;
    transparent_color = 0;
    if (colors != 0)
    {
        Uint16 opaqueBlack = 0x8000;
        Uint16 *pal = colorTab;
        do
        {
            Uint16 b = pColor[0];
            Uint16 g = pColor[1];
            Uint16 r = pColor[2];
            if (b >= 248 && g == 0 && r >= 248)
            {
                transparent_color = i;
                *pal = 0;
            }
            else
            {
                b >>= 3;
                g >>= 3;
                r >>= 3;
                if (b == 0 && g == 0 && r == 0)
                {
                    *pal = opaqueBlack;
                }
                else
                {
                    *pal = r + ((b << 10) + (g << 5));
                }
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
    if (pad > 0)
    {
        pad = 4 - pad;
    }
    w += pad;

    *data = (char *)Mem_New(w * h, 1, 1);
    in = pData + (colors * Bmp8PaletteEntryBytes + Bmp8PaletteOffset);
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

    Mem_Delete(pData);
    *ww = w;
    *hh = h;
    *clut = GetClut(clutx, cluty);
    return 1;
}

/**
 * Load an 8-bit BMP file and decode it with Load8BitBMP2.
 *
 * @param file  BMP filename to open and load.
 * @param data  Receives the allocated pixel buffer.
 * @param ww  Receives the padded width.
 * @param hh  Receives the height.
 * @param clut  Receives the CLUT holding the uploaded palette.
 * @return 0 when the file is missing or memory is unavailable; otherwise 1.
 */
Sint32 Load8BitBMP(char *file, char **data, Sint32 *ww, Sint32 *hh, Uint16 *clut)
{
    Sint32 size = FileIO_Open(file);
    if (size <= 0)
    {
        printf("\nFile %s not found", file);
        return 0;
    }

    char *pData = (char *)Mem_New(size, 1, 1);
    if (pData != 0)
    {
        FileIO_Load(pData);
        FileIO_Sync();
        Load8BitBMP2(pData, data, ww, hh, clut);
        return 1;
    }

    printf("\nNot enough memory to load %s", file);
    return 0;
}

/**
 * The demo retains the short colour-depth warning between the indexed BMP
 * readers and the shell drawing code. These two background readers are
 * reconstructed from THPS1 final. Their original names are unknown.
 *
 * Release any background left by the BMR reader.
 */
static inline void ReleaseShellBackground()
{
    if (pBMR)
    {
        Mem_Delete(pBMR);
        pBMR = 0;
    }
}

/** Return zero for unsupported colour depth, leaving the file with the caller. */
static inline Sint32 BackgroundPaletteSize(const Uint16 *header)
{
    if (header[Bmp8DepthWord] != 8)
    {
        printf("\nNot 8 bits per pixel");
        return 0;
    }
    Sint32 colors = header[Bmp8ColorCountWord];
    return colors ? colors : Bmp8PaletteSize;
}

/** Translate the BMP palette to PS1 colours and return the padding index. */
static inline Sint32 BackgroundPalette(const char *file, Sint32 colors,
                                    Uint16 *palette)
{
    Sint32 transparent = 0;
    const Uint8 *entry =
        (const Uint8 *)(file + Bmp8PaletteOffset);
    for (Sint32 i = 0; i < colors; i++)
    {
        Uint16 blue = entry[0];
        Uint16 green = entry[1];
        Uint16 red = entry[2];
        if (blue >= 248 && green == 0 && red >= 248)
        {
            transparent = i;
            *palette = 0;
        }
        else
        {
            blue >>= 3;
            green >>= 3;
            red >>= 3;
            if (blue == 0 && green == 0 && red == 0)
                *palette = 0x8000;
            else
                *palette = red + ((blue << 10) + (green << 5));
        }
        entry += Bmp8PaletteEntryBytes;
        palette++;
    }
    return transparent;
}

/** Compute the number of padding bytes following each row of indices. */
static inline Sint32 BackgroundPadding(Sint32 width)
{
    Sint32 remainder = width % 4;
    return remainder ? 4 - remainder : 0;
}

/** Copy a row and replace its file padding with the transparent index. */
static inline void CopyBackgroundRow(const char *in, char *out, Sint32 width,
                                     Sint32 pad, Sint32 transparent)
{
    for (Sint32 i = 0; i < width - pad; i++)
        *out++ = *in++;
    for (Sint32 i = 0; i < pad; i++)
        *out++ = transparent;
}

/** Expand from the end so the colours can reuse the index buffer. */
static inline void ExpandBackground(char *data, Sint32 count,
                                    const Uint16 *palette)
{
    Uint16 *pixels = (Uint16 *)data;
    const Uint8 *indices = (Uint8 *)data;
    for (Sint32 i = count - 1; i >= 0; --i)
        pixels[i] = palette[indices[i]];
}

/**
 * Upload a half-height background by displaying each source row twice.
 * The input buffer is freed after decoding.
 */
void LoadDoubleHeightBackgroundBMP(char *file)
{
    ReleaseShellBackground();
    const Uint16 *header = (const Uint16 *)file;
    Sint32 width = header[Bmp8WidthWord];
    Sint32 height = header[Bmp8HeightWord];
    Sint32 colors = BackgroundPaletteSize(header);
    if (!colors)
        return;

    Uint16 palette[Bmp8PaletteSize];
    Sint32 transparent = BackgroundPalette(file, colors, palette);
    Sint32 pad = BackgroundPadding(width);
    width += pad;
    Sint32 rows = 2 * height;
    const Sint32 count = width * rows;
    char *data = (char *)Mem_New(count * sizeof(Uint16), 1, 1);
    char *in = file + Bmp8PaletteOffset + colors * Bmp8PaletteEntryBytes;
    char *out = data + count;
    for (Sint32 j = 0; j < height; j++, in += width)
    {
        out -= width;
        CopyBackgroundRow(in, out, width, pad, transparent);
        out -= width;
        CopyBackgroundRow(in, out, width, pad, transparent);
    }
    Mem_Delete(file);
    ExpandBackground(data, count, palette);

    RECT rect;
    rect.x = 0;
    rect.y = 0;
    rect.w = width;
    rect.h = rows;
    DrawSync(0);
    LoadImage(&rect, (unsigned long *)data);
    DrawSync(0);
    VSync(0);
    Mem_Delete(data);
}

/**
 * Upload a full-height background without repeating rows.
 * The input buffer is freed after decoding.
 */
void LoadBackgroundBMP(char *file)
{
    ReleaseShellBackground();
    const Uint16 *header = (const Uint16 *)file;
    Sint32 width = header[Bmp8WidthWord];
    Sint32 height = header[Bmp8HeightWord];
    Sint32 colors = BackgroundPaletteSize(header);
    if (!colors)
        return;

    Uint16 palette[Bmp8PaletteSize];
    Sint32 transparent = BackgroundPalette(file, colors, palette);
    Sint32 pad = BackgroundPadding(width);
    width += pad;
    char *data = (char *)Mem_New(width * height * sizeof(Uint16), 1, 1);
    char *in = file + Bmp8PaletteOffset + colors * Bmp8PaletteEntryBytes;
    for (Sint32 row = height - 1; row >= 0; row--, in += width)
        CopyBackgroundRow(in, data + row * width, width, pad, transparent);
    Mem_Delete(file);
    ExpandBackground(data, width * height, palette);

    RECT rect;
    rect.x = 0;
    rect.y = 0;
    rect.w = width;
    rect.h = height;
    LoadImage(&rect, (unsigned long *)data);
    DrawSync(0);
    Mem_Delete(data);
}

/**
 * Add a flat-coloured box at the current shell ordering-table entry, then
 * decrement OT_entry.
 *
 * @param x  Screen X of the box's left edge.
 * @param y  Screen Y of the box's top edge.
 * @param w  Box width in pixels.
 * @param h  Box height in pixels.
 * @param r  Red level of the box colour.
 * @param g  Green level of the box colour.
 * @param b  Blue level of the box colour.
 */
void DrawColoredBox(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Uint8 r, Uint8 g, Uint8 b)
{
    POLY_F4 *Poly = (POLY_F4 *)pPoly;
    pPoly += sizeof(*Poly) / sizeof(*pPoly);
    setPolyF4(Poly);
    setRGB0(Poly, r, g, b);
    setXYWH(Poly, x, y, w, h);
    addPrim(&pDoubleBuffer->OrderingTable[OT_entry], Poly);
    OT_entry--;
}

/**
 * Add a draw-area primitive for the rectangle at the current shell
 * ordering-table entry, then decrement OT_entry.
 *
 * @param x  Screen X of the drawing area's left edge.
 * @param y  Screen Y of the drawing area's top edge.
 * @param w  Drawing-area width in pixels.
 * @param h  Drawing-area height in pixels.
 */
void SetClippingBox(Sint32 x, Sint32 y, Sint32 w, Sint32 h)
{
    RECT r;
    DR_AREA *pClip = (DR_AREA *)pPoly;
    r.x = x;
    r.y = y;
    r.w = w;
    r.h = h;
    SetDrawArea(pClip, &r);
    addPrim(&pDoubleBuffer->OrderingTable[OT_entry], pClip);
    OT_entry--;
    pPoly = (Uint32 *)(pClip + 1);
}

/**
 * Reset the shell cursor to the last entry of the first viewport.
 */
void ResetOT(void)
{
    OT_half = 0;
    OT_entry = DbViewportEntries - 1;
}

/**
 * Build a SlicedImage by copying source pixels into column slices, tracking full
 * and partial slice counts for later packing and drawing.
 *
 * @param pImg  Source pixels; freed after copying.
 * @param w  Image width in pixels; halved when arg_bpp is 8.
 * @param h  Image height in rows.
 * @param slicew  Width of each stored image slice, or 0 for the full width.
 * @param sliceh  Height of each stored image slice, or 0 for the full height.
 * @param arg_bpp  Source image bit depth (8 or 16).
 * @param arg_clut  CLUT holding an 8-bit image's palette.
 */
SlicedImage::SlicedImage(
    char *pImg, Sint32 w, Sint32 h, Sint32 slicew, Sint32 sliceh,
    Sint32 arg_bpp, Uint16 arg_clut)
{
    is_packed = 0;
    bpp = arg_bpp;
    clut = arg_clut;

    if (arg_bpp == 8)
    {
        w >>= 1;
    }
    if (slicew == 0)
    {
        slicew = w;
    }
    if (sliceh == 0)
    {
        sliceh = h;
    }

    width = w;
    height = h;
    slice_width = slicew;
    slice_height = sliceh;
    sliceTab = 0;
    num_slices_x = w / slicew;
    num_slices_y = (h + sliceh - 1) / sliceh;

    slicedBuffer = (char *)Mem_New(w * h * 2, 1, 1);
    Uint16 *out = (Uint16 *)slicedBuffer;
    Uint16 *in = (Uint16 *)pImg;
    Sint32 slicesX = num_slices_x;
    Sint32 copyW = slice_width;
    Sint32 k = 0;
    while (k < slicesX)
    {
        Sint32 rows = height;
        Sint32 j = 0;
        while (j < rows)
        {
            Sint32 i = 0;
            while (i < copyW)
            {
                *out = *in;
                in++;
                i++;
                copyW = slice_width;
                out++;
            }
            j++;
            rows = height;
            in += width - copyW;
        }
        slicesX = num_slices_x;
        k++;
        in += copyW - width * rows;
    }

    Sint32 remainder = width - slicesX * copyW;
    if (remainder > 0)
    {
        Sint32 j = 0;
        while (j < height)
        {
            Sint32 i = 0;
            while (i < remainder)
            {
                *out = *in;
                in++;
                i++;
                out++;
            }
            j++;
            in += width - remainder;
        }
        num_slices_x = num_slices_x + 1;
    }

    Mem_Delete(pImg);
    m_removed_from_memory = 0;
}

/**
 * Release the image's VRAM slices, its palette slot when 8-bit, and its
 * pixel buffer unless m_removed_from_memory is set.
 */
SlicedImage::~SlicedImage()
{
    if (is_packed != 0)
    {
        unpack();
    }
    else if (sliceTab != 0)
    {
        Pack_Unpack(sliceTab->x, sliceTab->y);
        Mem_Delete(sliceTab);
    }
    if (bpp == 8)
    {
        Free256Slot(clut);
    }
    if (m_removed_from_memory == 0)
    {
        Mem_Delete(slicedBuffer);
    }
}

/**
 * Pack each full and remainder slice into VRAM, recording the rectangle used
 * for each upload so the image can later be drawn or unpacked.
 *
 * @return Zero if already packed; otherwise the final GPU synchronization
 *         result.
 */
Sint32 SlicedImage::pack()
{
    Sint32 j, k;
    Uint16 *data_col, *data;
    RECT r;
    Sint32 remx;
    Sint32 numy;
    Sint32 remy;
    Sint32 dum1, dum2;

    if (is_packed)
    {
        return 0;
    }

    is_packed = 1;
    sliceTab = (RECT *)Mem_New(
        num_slices_y * num_slices_x * sizeof(RECT), 1, 1);
    data_col = (Uint16 *)slicedBuffer;

    Sint32 numx = width / slice_width;
    remx = width - numx * slice_width;
    numy = height / slice_height;
    remy = height - numy * slice_height;

    Pack_NoBottom = 1;

    for (j = 0; j < numx; j++)
    {
        data = data_col;

        for (k = 0; k < numy; k++)
        {
            if (bpp == 8)
            {
                Pack_Pack(0, slice_width * 2, slice_height,
                                        &dum1, &dum2, bpp, 0, 0);
            }
            else if (bpp == 16)
            {
                Pack_Pack(0, slice_width, slice_height,
                                        &dum1, &dum2, bpp, 0, 0);
            }

            r.w = slice_width;
            r.h = slice_height;
            Uint16 packedX = dum1;
            Uint16 packedY = dum2;
            r.x = packedX;
            r.y = packedY;
            sliceTab[k * num_slices_x + j].x = packedX;
            sliceTab[k * num_slices_x + j].y = packedY;
            sliceTab[k * num_slices_x + j].w = slice_width;
            sliceTab[k * num_slices_x + j].h = slice_height;
            LoadImage(&r, (unsigned long *)data);
            data += slice_width * slice_height;
        }

        if (remy > 0)
        {
            if (bpp == 8)
            {
                Pack_Pack(0, slice_width * 2, remy,
                                        &dum1, &dum2, bpp, 0, 0);
            }
            else if (bpp == 16)
            {
                Pack_Pack(0, slice_width, remy,
                                        &dum1, &dum2, bpp, 0, 0);
            }

            r.w = slice_width;
            r.h = remy;
            Uint16 packedX = dum1;
            Uint16 packedY = dum2;
            r.x = packedX;
            r.y = packedY;
            sliceTab[numy * num_slices_x + j].x = packedX;
            sliceTab[numy * num_slices_x + j].y = packedY;
            sliceTab[numy * num_slices_x + j].w = slice_width;
            sliceTab[numy * num_slices_x + j].h = remy;
            LoadImage(&r, (unsigned long *)data);
        }

        data_col += slice_width * height;
    }

    if (remx > 0)
    {
        data = data_col;

        for (k = 0; k < numy; k++)
        {
            if (bpp == 8)
            {
                Pack_Pack(0, remx * 2, slice_height,
                                        &dum1, &dum2, bpp, 0, 0);
            }
            else if (bpp == 16)
            {
                Pack_Pack(0, remx, slice_height,
                                        &dum1, &dum2, bpp, 0, 0);
            }

            r.w = remx;
            r.h = slice_height;
            Uint16 packedX = dum1;
            Uint16 packedY = dum2;
            r.x = packedX;
            r.y = packedY;
            sliceTab[k * num_slices_x + numx].x = packedX;
            sliceTab[k * num_slices_x + numx].y = packedY;
            sliceTab[k * num_slices_x + numx].w = remx;
            sliceTab[k * num_slices_x + numx].h = slice_height;
            LoadImage(&r, (unsigned long *)data);
            data += remx * slice_height;
        }

        if (remy > 0)
        {
            if (bpp == 8)
            {
                Pack_Pack(0, remx * 2, remy,
                                        &dum1, &dum2, bpp, 0, 0);
            }
            else if (bpp == 16)
            {
                Pack_Pack(0, remx, remy,
                                        &dum1, &dum2, bpp, 0, 0);
            }

            r.w = remx;
            r.h = remy;
            Uint16 packedX = dum1;
            Uint16 packedY = dum2;
            r.x = packedX;
            r.y = packedY;
            sliceTab[numy * num_slices_x + numx].x = packedX;
            sliceTab[numy * num_slices_x + numx].y = packedY;
            sliceTab[numy * num_slices_x + numx].w = remx;
            sliceTab[numy * num_slices_x + numx].h = remy;
            LoadImage(&r, (unsigned long *)data);
        }
    }

    Pack_NoBottom = 0;
    return DrawSync(0);
}

/**
 * Return the VRAM rectangles recorded in the slice table to the packer and
 * free the table.
 *
 * An image that was never packed releases only the single rectangle that
 * rotateDraw reserves.
 */
void SlicedImage::unpack()
{
    if (is_packed == 0)
    {
        if (sliceTab == 0)
        {
            return;
        }
        Pack_Unpack(sliceTab->x, sliceTab->y);
    }
    else
    {
        is_packed = 0;
        for (Sint32 j = 0; j < num_slices_y; j++)
        {
            for (Sint32 i = 0; i < num_slices_x; i++)
            {
                Pack_Unpack(sliceTab[j * num_slices_x + i].x,
                            sliceTab[j * num_slices_x + i].y);
            }
        }
    }
    Mem_Delete(sliceTab);
    sliceTab = 0;
}

/**
 * Draw all packed VRAM slices at the requested position.
 *
 * Each slice becomes a textured quad linked into either the panel ordering
 * table or the current shell ordering-table entry.
 *
 * @param x  Screen X of the image's left edge.
 * @param y  Screen Y of the image's top edge.
 * @param UsePanelOT  Nonzero to draw through the panel ordering table.
 * @param r  Red tint level, or -1 to draw the texture unshaded.
 * @param g  Green tint level, used when r is not -1.
 * @param b  Blue tint level, used when r is not -1.
 * @param Trans  Nonzero to enable semi-transparency.
 * @param DrawStraight  Nonzero to submit each primitive immediately.
 */
void SlicedImage::draw(Sint32 x, Sint32 y, Sint32 UsePanelOT, Sint32 r, Sint32 g, Sint32 b,
                       Sint32 Trans, Sint32 DrawStraight)
{
    Sint32 xt;
    Sint32 yt = y;
    Sint32 index = 0;
    Uint32 *pOT;
    POLY_FT4 *apoly;
    Sint32 bpp8;
    Sint32 j = 0;
    Sint32 i;

    CheckShellOTEntry();

    if (UsePanelOT != 0)
    {
        pOT = pDoubleBuffer->PanelOT;
    }
    else
    {
        pOT = pDoubleBuffer->OrderingTable + OT_entry;
    }

    bpp8 = bpp == 8;
    for (j = 0; j < num_slices_y; j++)
    {
        xt = x;
        for (i = 0; i < num_slices_x; i++)
        {
            apoly = (POLY_FT4 *)pPoly;
            pPoly += sizeof(*apoly) / sizeof(*pPoly);

            setPolyFT4(apoly);
            if (r == -1)
            {
                setRGB0(apoly, 0, 0, 0);
            }
            else
            {
                setRGB0(apoly, r, g, b);
            }

            setXY4(apoly,
                   xt, yt,
                   xt + (sliceTab[index].w << bpp8), yt,
                   xt, yt + sliceTab[index].h,
                   xt + (sliceTab[index].w << bpp8),
                   yt + sliceTab[index].h);
            setUV0(apoly,
                   (sliceTab[index].x & 0x3f) << bpp8,
                   sliceTab[index].y);
            apoly->u1 =
                ((sliceTab[index].x & 0x3f) << bpp8) +
                (sliceTab[index].w << bpp8);
            apoly->v1 = sliceTab[index].y;
            apoly->u2 = (sliceTab[index].x & 0x3f)
                << bpp8;
            {
                Uint8 sliceY = sliceTab[index].y;
                Uint8 sliceH = sliceTab[index].h;
                apoly->v2 = sliceH + sliceY;
            }
            apoly->u3 =
                ((sliceTab[index].x & 0x3f) << bpp8) +
                (sliceTab[index].w << bpp8);
            {
                Uint8 sliceY = sliceTab[index].y;
                Uint8 sliceH = sliceTab[index].h;
                apoly->v3 = sliceH + sliceY;
            }

            setSemiTrans(apoly, Trans != 0);
            setShadeTex(apoly, r == -1);
            apoly->tpage = getTPage(bpp == 8 ? 1 : 2, 0,
                                    sliceTab[index].x,
                                    sliceTab[index].y);
            apoly->clut = clut;

            if (DrawStraight == 0)
            {
                addPrim(pOT, apoly);
            }
            else
            {
                DrawPrim(apoly);
            }

            if (pOT != pDoubleBuffer->PanelOT)
            {
                OT_entry--;
            }

            xt += sliceTab[index].w << bpp8;
            index++;
        }
        yt += sliceTab[j * num_slices_x].h;
    }
}

/** Nonzero while the shell is rendering through its high-resolution path. */
Sint32 HiresMode;

/**
 * Draw a VRAM rectangle as a textured quad at the requested screen
 * position, accounting for 16-bit and 8-bit texture widths.
 *
 * @param r  Source rectangle in VRAM.
 * @param x  Screen X of the quad's left edge.
 * @param y  Screen Y of the quad's top edge.
 * @param bpp  Source texture bit depth.
 * @param clut  Encoded CLUT address used by indexed textures.
 */
void DrawIt(RECT *r, Sint32 x, Sint32 y, Sint32 bpp, Sint32 clut)
{
    POLY_FT4 poly;
    POLY_FT4 *apoly = &poly;

    setPolyFT4(apoly);
    setRGB0(apoly, 0, 0, 0);
    setShadeTex(apoly, 1);

    if (bpp == 16)
    {
        setXYWH(apoly, x, y, r->w,
                r->h);
        setUV4(apoly,
               (Uint8)(r->x & 0x3f), r->y,
               (Uint8)(r->x & 0x3f) + r->w,
               r->y,
               (Uint8)(r->x & 0x3f),
               r->h + r->y,
               (Uint8)(r->x & 0x3f) + r->w,
               r->h + r->y);
        apoly->tpage = getTPage(2, 0, r->x, r->y);
    }
    else
    {
        setXYWH(apoly, x, y, (r->w) << 1,
                r->h);
        setUV4(apoly,
               ((Uint8)(r->x & 0x3f)) << 1,
               r->y,
               (((Uint8)(r->x & 0x3f)) << 1) +
                   ((r->w) << 1),
               r->y,
               ((Uint8)(r->x & 0x3f)) << 1,
               r->h + r->y,
               (((Uint8)(r->x & 0x3f)) << 1) +
                   ((r->w) << 1),
               r->h + r->y);
        apoly->tpage = getTPage(1, 0, r->x, r->y);
        apoly->clut = clut;
    }

    DrawPrim(apoly);
    DrawSync(0);
}

/**
 * Upload each full and remainder slice in turn into one shared VRAM rectangle
 * and draw it immediately.
 *
 * @param x  Screen X of the image's left edge.
 * @param y  Screen Y of the image's top edge.
 */
void SlicedImage::rotateDraw(Sint32 x, Sint32 y)
{
    Sint32 xt;
    Sint32 yt;
    RECT r;
    Uint16 *data_col;
    Uint16 *data;
    Sint32 remx;
    Sint32 j;
    Sint32 k;

    if (sliceTab == 0)
    {
        Sint32 dum1;
        Sint32 dum2;
        sliceTab = (RECT *)Mem_New(sizeof(RECT), 1, 1);
        Pack_Pack(0, slice_width, slice_height,
                                &dum1, &dum2, 16, 0, 0);
        sliceTab->w = slice_width;
        sliceTab->h = slice_height;
        sliceTab->x = dum1;
        sliceTab->y = dum2;
    }

    xt = x;
    r.h = sliceTab->h;
    r.w = sliceTab->w;
    r.x = sliceTab->x;
    r.y = sliceTab->y;
    data_col = (Uint16 *)slicedBuffer;
    Sint32 num_slices_x = width / slice_width;
    remx = width - num_slices_x * slice_width;
    Sint32 num_slices_y = height / slice_height;
    Sint32 remy = height - num_slices_y * slice_height;
    Pack_NoBottom = 1;

    for (j = 0; j < num_slices_x; j++)
    {
        data = data_col;
        yt = y;
        for (k = 0; k < num_slices_y; k++)
        {
            r.w = slice_width;
            r.h = slice_height;
            LoadImage(&r, (unsigned long *)data);
            DrawSync(0);
            DrawIt(&r, xt, yt, bpp, clut);
            yt += slice_height;
            data += slice_width * slice_height;
        }

        if (remy > 0)
        {
            r.w = slice_width;
            r.h = remy;
            LoadImage(&r, (unsigned long *)data);
            DrawSync(0);
            DrawIt(&r, xt, yt, bpp, clut);
        }

        data_col += slice_width * height;
        if (bpp == 16)
        {
            xt += slice_width;
        }
        else
        {
            xt += slice_width * 2;
        }
    }

    if (remx > 0)
    {
        data = data_col;
        yt = y;
        for (k = 0; k < num_slices_y; k++)
        {
            r.w = remx;
            r.h = slice_height;
            LoadImage(&r, (unsigned long *)data);
            DrawSync(0);
            DrawIt(&r, xt, yt, bpp, clut);
            yt += slice_height;
            data += remx * slice_height;
        }

        if (remy > 0)
        {
            r.w = remx;
            r.h = remy;
            LoadImage(&r, (unsigned long *)data);
            DrawSync(0);
            DrawIt(&r, xt, yt, bpp, clut);
        }
    }

    Pack_NoBottom = 0;
}

/**
 * Replace every 0x0000 pixel of a 16-bit image with 0x8000, so that black
 * areas draw as opaque black instead of transparent.
 */
void SlicedImage::removeBlack()
{
    if (bpp != 16)
        return;
    Sint32 temp = width * height;
    Uint16 *buf = (Uint16 *)slicedBuffer;
    if (temp <= 0)
        return;
    Sint32 i = 0;
    do
    {
        if (*buf == 0)
        {
            *buf = 0x8000;
        }
        i++;
        buf++;
    } while (i < temp);
}

/**
 * Load an 8bpp BMP into a SlicedImage-backed Sprite.
 *
 * @param file  BMP filename to load.
 * @param pack  Whether to pack the image into VRAM immediately.
 * @param slicew  Slice width, or 0 to keep it unsliced.
 * @param sliceh  Slice height, or 0 to keep it unsliced.
 */
Sprite::Sprite(char *file, Sint32 pack, Sint32 slicew, Sint32 sliceh)
{
    char *buf;
    Sint32 w;
    Sint32 h;
    Uint16 clut;

    Load8BitBMP(file, &buf, &w, &h, &clut);
    m_bpp = 8;
    m_w = w;
    m_h = h;
    if (slicew * 2 >= w)
    {
        slicew = 0;
    }
    if (sliceh >= h)
    {
        sliceh = 0;
    }

    SlicedImage *image = new SlicedImage(
        buf, w, h, slicew, sliceh, m_bpp, clut);
    m_image = image;
    buf = 0;
    m_packed = pack;
    if (pack != 0)
    {
        image->pack();
    }
}

/**
 * Capture a rectangular screen area into a 16bpp SlicedImage-backed Sprite.
 *
 * Black pixels in the capture are made opaque (see SlicedImage::removeBlack).
 *
 * @param x  Left edge of the area to capture.
 * @param y  Top edge of the area to capture.
 * @param w  Width of the captured area in pixels.
 * @param h  Height of the captured area in pixels.
 * @param pack  Whether to pack the captured image into VRAM immediately.
 * @param slicew  Slice width, or 0 to keep it unsliced.
 * @param sliceh  Slice height, or 0 to keep it unsliced.
 */
Sprite::Sprite(Sint32 x, Sint32 y, Sint32 w, Sint32 h,
               Sint32 pack, Sint32 slicew, Sint32 sliceh)
{
    RECT r;
    Sint32 bpp = 16;

    m_bpp = bpp;
    m_w = w;
    m_h = h;
    r.x = x;
    r.y = y;
    r.w = w;
    r.h = h;
    if (slicew >= w)
    {
        slicew = 0;
    }
    if (sliceh >= h)
    {
        sliceh = 0;
    }

    unsigned long *buf = (unsigned long *)Mem_New(w * h * 2, 1, 1);
    StoreImage(&r, buf);
    DrawSync(0);

    SlicedImage *image = new SlicedImage(
        (char *)buf, w, h, slicew, sliceh, bpp, 0);
    m_image = image;
    image->removeBlack();
    m_packed = pack;
    if (pack != 0)
    {
        m_image->pack();
    }
}

/**
 * Destroy the sprite's image.
 */
Sprite::~Sprite()
{
    delete m_image;
}

/**
 * Draw a packed sprite through its VRAM slices, or upload and draw an unpacked
 * sprite directly.
 *
 * @param x  Screen X of the sprite's left edge.
 * @param y  Screen Y of the sprite's top edge.
 * @param UsePanelOT  Nonzero to submit through the panel ordering table.
 * @param r  Red tint level, or -1 to draw unshaded; packed sprites only.
 * @param g  Green tint level; packed sprites only.
 * @param b  Blue tint level; packed sprites only.
 */
void Sprite::draw(Sint32 x, Sint32 y, Sint32 UsePanelOT, Sint32 r, Sint32 g, Sint32 b)
{
    if (m_packed)
    {
        m_image->draw(x, y, UsePanelOT, r, g, b, 0, 0);
    }
    else
    {
        m_image->rotateDraw(x, y);
    }
}

/**
 * Release the captured screen-image buffer.
 */
EraseSprite::~EraseSprite()
{
    Mem_Delete(mData);
}

/** Clear held directions before a shell menu starts reading input. */
static inline void ClearMenuDirections(SControl &pad)
{
    pad.Left.Pressed = 0;
    pad.Right.Pressed = 0;
    pad.Up.Pressed = 0;
    pad.Down.Pressed = 0;
}

/**
 * Reset the ring indices and discard directional input carried over from
 * the previous screen. Reconstructed from the earlier shell constructor.
 */
PadBuffer::PadBuffer(Sint32 which)
{
    entries = 0;
    down = 0;
    first = last = 0;
    mWhich_pad = which;
    if (mIgnoreTwo)
        mWhich_pad = 0;

    if (mWhich_pad == 0 || mWhich_pad == 1)
        ClearMenuDirections(Pad[mWhich_pad]);
    else
    {
        ClearMenuDirections(Pad[0]);
        ClearMenuDirections(Pad[1]);
    }
}

/**
 * Build the item metrics and erase sprites used by a vertical shell menu.
 *
 * The entries are centred as a block between top and bottom unless ylist
 * gives their positions. Each entry gets a 550-pixel-wide erase sprite
 * captured from the screen behind it, and its text is drawn once in the
 * unselected colour before the initial selection is made.
 *
 * @param top  Top of the vertical layout range.
 * @param bottom  Bottom of the vertical layout range.
 * @param spacing  Extra space inserted between entries.
 * @param items  Null-terminated text for each entry.
 * @param num  Number of entries.
 * @param xlist  Screen X of each entry's text; entries at 0 or 320 place their
 *               erase sprite at X 45.
 * @param ylist  Screen Y of each entry, or null to centre the entries between
 *               top and bottom.
 * @param selection  Index of the entry selected initially.
 */
VerticalMenu::VerticalMenu(Sint32 top, Sint32 bottom, Sint32 spacing, char **items,
                           Sint32 num, Sint32 *xlist, Sint32 *ylist, Sint32 selection)
{
    Sint32 tot_h = 0;

    item_spacing = spacing;
    num_items = num;
    font_scale = Mess_GetFontScale();
    font_scale_big = (font_scale * 320) / 256;

    for (Sint32 i = 0; i < num_items; i++)
    {
        strcpy(list[i].string, items[i]);
        list[i].w = Mess_TextWidth(items[i]);
        list[i].h = Mess_TextHeight(items[i]);
        list[i].x = (xlist != 0) ? xlist[i] : 320;
        list[i].baseline = Mess_TextHeightAboveBaseline(list[i].string);
        list[i].grayed = 0;
        tot_h += item_spacing + list[i].h;
    }

    Sint32 y = (top + bottom - tot_h) / 2;
    for (Sint32 i = 0; i < num_items; i++)
    {
        Sint32 item_y = y + (list[i].h >> 1);
        list[i].y = item_y;
        y += item_spacing + list[i].h;
        if (ylist != 0)
        {
            list[i].y = ylist[i];
        }
        else
        {
            list[i].y = item_y;
        }

        if (xlist[i] != 0 && xlist[i] != 320)
        {
            list[i].erase_sprite_x = list[i].x - 230;
        }
        else
        {
            list[i].erase_sprite_x = 45;
        }

        list[i].erase_sprite =
            new Sprite(
                list[i].erase_sprite_x,
                list[i].y -
                    (((list[i].h >> 1) * font_scale_big) /
                     font_scale) - 1,
                550,
                ((list[i].h * font_scale_big) /
                 font_scale) + 4,
                1, 32, 128);

        DrawSync(0);
        if (list[i].grayed != 0)
        {
            Mess_SetRGB(64, 64, 64, 0);
        }
        else
        {
            Mess_SetRGB(122, 122, 122, 0);
        }
        Mess_DrawText(
            list[i].x,
            list[i].y - (list[i].h >> 1) + list[i].baseline,
            list[i].string, 0, 0, 256, 0);
    }

    mTri1 = 0;
    mTri2 = 0;
    mEraseTri1 = 0;
    mEraseTri2 = 0;
    selected = selection;
    select(selection);
}

/**
 * Copy menu text and refresh selection state while the cursor is idle.
 *
 * @param i  Menu-entry index to update.
 * @param string  Replacement label text.
 */
void VerticalMenu::setString(Sint32 i, char *string)
{
    strcpy(list[i].string, string);
    if (tick < 61 && i == selected)
    {
        select(i);
    }
}

/**
 * Destroy the cursor triangle sprites (unless mDontDeleteSprites is set),
 * the erase-triangle sprites, and every item's erase sprite.
 */
VerticalMenu::~VerticalMenu()
{
    if (mDontDeleteSprites == 0)
    {
        delete mTri1;
        delete mTri2;
    }

    delete mEraseTri1;
    delete mEraseTri2;

    for (Sint32 i = 0; i < num_items; i++)
    {
        delete list[i].erase_sprite;
    }

}

/**
 * Draw all menu entries, rebuild the transition erase sprites when needed,
 * and advance the selection animation timer.
 */
void VerticalMenu::draw()
{
    Sint32 tri_off;
    Sint32 y;
    Sint32 i;
    Mess_SetTextJustify(0);
    Mess_SetFontScale(font_scale);

    if (tick == 63 || tick == 64)
    {
        tri_off = (((list[old_selected].w >> 1) * font_scale_big) /
                   font_scale) + 30;
        if (mEraseTri1 != 0)
        {
            mEraseTri1->draw(list[old_selected].x - tri_off - 22,
                             list[old_selected].y - 34,
                             0, -1, -1, -1);
        }
        if (mEraseTri2 != 0)
        {
            mEraseTri2->draw(list[old_selected].x + tri_off - 22,
                             list[old_selected].y - 34,
                             0, -1, -1, -1);
        }
        if (tick == 63)
        {
            list[selected].w = Mess_TextWidth(list[selected].string);
        }
    }

    for (i = 0; i < num_items; i++)
    {
        list[i].erase_sprite->draw(
            list[i].erase_sprite_x,
            list[i].y - (((list[i].h >> 1) * font_scale_big) /
                         font_scale) - 1,
            0, -1, -1, -1);

        if (i == selected)
        {
            Mess_SetRGB(182, 132, 36, 0);
            Mess_SetFontScale(font_scale_big);
            y = list[i].y -
                ((((list[i].h >> 1) - list[i].baseline) * font_scale_big) /
                 font_scale);
        }
        else
        {
            if (list[i].grayed != 0)
            {
                Mess_SetRGB(64, 64, 64, 0);
            }
            else
            {
                Mess_SetRGB(122, 122, 122, 0);
            }
            y = list[i].y - (list[i].h >> 1) + list[i].baseline;
        }

        Mess_DrawText(list[i].x, y, list[i].string,
                                   0, 0, 256, 0);
        Mess_SetFontScale(font_scale);
    }

    tri_off = (((list[selected].w >> 1) * font_scale_big) /
               font_scale) + 30;

    if (tick == 61)
    {
        delete mEraseTri1;

        mEraseTri1 = new Sprite(
            list[selected].x -
                (((list[selected].w >> 1) * font_scale_big) / font_scale) -
                52,
            list[selected].y - 34, 44, 68, 1, 0, 0);

        delete mEraseTri2;

        mEraseTri2 = new Sprite(
            list[selected].x +
                (((list[selected].w >> 1) * font_scale_big) / font_scale) +
                8,
            list[selected].y - 34, 44, 68, 1, 0, 0);
    }

    if (tick >= 16 && tick <= 60)
    {
        if (mTri1 != 0)
        {
            mTri1->draw(list[selected].x - tri_off - 22,
                        list[selected].y - 34,
                        0, -1, -1, -1);
        }
        if (mTri2 != 0)
        {
            mTri2->draw(list[selected].x + tri_off - 22,
                        list[selected].y - 34,
                        0, -1, -1, -1);
        }
    }
    else if (tick == 14 || tick == 15)
    {
        mEraseTri1->draw(list[selected].x - tri_off - 22,
                         list[selected].y - 34,
                         0, -1, -1, -1);
        mEraseTri2->draw(list[selected].x + tri_off - 22,
                         list[selected].y - 34,
                         0, -1, -1, -1);
    }

    tick--;
    if (tick <= 0)
    {
        tick = 60;
    }
}

/**
 * Draw the erase sprites over the selection cursor and every menu entry.
 */
void VerticalMenu::erase()
{
    Sint32 tri_off = (((list[selected].w >> 1) * font_scale_big) /
                   font_scale) + 30;

    if (tick < 61)
    {
        if (mEraseTri1 != 0)
        {
            mEraseTri1->draw(list[selected].x - tri_off - 22,
                             list[selected].y - 34,
                             0, -1, -1, -1);
        }
        if (mEraseTri2 != 0)
        {
            mEraseTri2->draw(list[selected].x + tri_off - 22,
                             list[selected].y - 34,
                             0, -1, -1, -1);
        }
    }

    for (Sint32 i = 0; i < num_items; i++)
    {
        list[i].erase_sprite->draw(
            list[i].erase_sprite_x,
            list[i].y - (((list[i].h >> 1) * font_scale_big) /
                         font_scale) - 1,
            0, -1, -1, -1);
    }
}

/**
 * Select an entry unless it is greyed out, remembering the previous selection
 * and restarting the cursor animation.
 *
 * @param num  Menu-entry index to select.
 */
void VerticalMenu::select(Sint32 num)
{
    if (list[num].grayed != 0)
        return;
    old_selected = selected;
    selected = num;
    if (tick >= 61)
    {
        tick = 62;
        return;
    }
    tick = 64;
}

/**
 * Return the index of the selected menu entry.
 *
 * @return Current selected menu-entry index.
 */
Sint32 VerticalMenu::getSelected()
{
    return selected;
}

/**
 * Move the selection to the previous entry that is not greyed out, wrapping
 * from the first entry to the last.
 *
 * While a selection change is still being drawn (tick 61 or more) it only
 * clears both controllers' triggers.
 */
void VerticalMenu::up()
{
    if (tick >= 61)
    {
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return;
    }

    Sint32 choice = selected - 1;
    if (choice < 0)
        choice = num_items - 1;
    while (choice != selected)
    {
        if (list[choice].grayed == 0)
            break;
        choice--;
        if (choice < 0)
            choice = num_items - 1;
    }
    select(choice);
}

/**
 * Move the selection to the next entry that is not greyed out, wrapping from
 * the last entry to the first.
 *
 * While a selection change is still being drawn (tick 61 or more) it only
 * clears both controllers' triggers.
 */
void VerticalMenu::down()
{
    if (tick >= 61)
    {
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return;
    }

    Sint32 choice = selected + 1;
    if (choice >= num_items)
        choice = 0;
    while (choice != selected)
    {
        if (list[choice].grayed == 0)
            break;
        choice++;
        if (choice >= num_items)
            choice = 0;
    }
    select(choice);
}

/**
 * Destroy the dialog; the VerticalMenu destructor releases its sprites.
 */
VerticalDialog::~VerticalDialog()
{
}

/**
 * Draw every dialog item's erase sprite and text at the menu font scale.
 */
void VerticalDialog::draw()
{
    Mess_SetTextJustify(0);
    Mess_SetFontScale(font_scale);

    for (Sint32 i = 0; i < num_items; i++)
    {
        list[i].erase_sprite->draw(
            list[i].erase_sprite_x,
            list[i].y - (((list[i].h >> 1) * font_scale_big) /
                         font_scale) - 1,
            0, -1, -1, -1);

        if (list[i].grayed != 0)
        {
            Mess_SetRGB(64, 64, 64, 0);
        }
        else
        {
            Mess_SetRGB(122, 122, 122, 0);
        }

        Mess_DrawText(
            list[i].x,
            list[i].y - (list[i].h >> 1) + list[i].baseline,
            list[i].string, 0, 0, 256, 0);
        Mess_SetFontScale(font_scale);
    }
}

/** Class-wide PadBuffer flag for ignoring the second controller's input. */
Sint32 PadBuffer::mIgnoreTwo = 0;
