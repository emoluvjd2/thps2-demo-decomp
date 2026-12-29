// SHELLUTILS.cpp -- Shell graphics: BMP loading, sliced VRAM images, sprites, vertical menus

#include "TYPES.h"
#include "globals.h"
#include "DB.h"
#include "OTENTRY.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include "BMP8.h"

#include "PAL256.h"

#include "FILEIO.h"

#include "PAL.h"

#include "MESS.h"
#include "FONTTOOLS.h"
#include "PAD.h"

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

#include "SHELLUTILS.h"

/**
 * VerticalMenu::tick counts down. A new selection starts above the blinking;
 * what has to be drawn over is drawn over in two frames, one per frame buffer.
 */
enum {
    /** The cursor shows from this tick until CursorBlinkOff, where it is drawn over. */
    CursorBlinkStart = 60,
    CursorBlinkOff = 15,
    /** The sprites that restore the picture behind the cursor are made at its new place. */
    CursorPlaced = 61,
    /** The selection changed again before the cursor was drawn. */
    CursorMovedAgain = 62,
    /** The cursor is removed from the entry selected before. */
    CursorMoved = 64
};

/** Size of one triangle of the cursor, and the distance from its center to the text. */
enum { CursorWidth = 44, CursorHeight = 68, CursorGap = 30 };

/** Non-interactive vertical dialog rendered with menu item geometry. */
struct VerticalDialog : public VerticalMenu {
    /** Destroy the inherited vertical-menu state. */
    ~VerticalDialog();
    /** Draw every dialog item and its erase sprite. */
    void draw();
};

/**
 * Shell ordering-table entry that the next shell primitive is added at; each
 * primitive steps it back one. OT_half is cleared with it by ResetOT.
 */
Sint32 OT_entry = OTSIZE;
static Sint32 OT_half = 0;

/**
 * Decode an 8-bit BMP held in memory.
 *
 * The palette is converted to 15-bit color and uploaded to a free 256-color
 * CLUT slot: magenta entries (both outer channels at least Bmp8MagentaLevel, green 0)
 * become color 0 and mark the transparent index, and entries that reduce to
 * black become PaletteOpaqueBlack. Pixel rows are copied into a new buffer in reverse row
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

    const BmpHeader *header = (const BmpHeader *)pData;
    *data = 0;
    w = header->Width[0];
    bpp = header->BitsPerPixel;
    h = header->Height[0];
    if (bpp != 8)
    {
        printf("\nNot 8 bits per pixel, is %d bits per pixel", bpp);
        return 0;
    }

    colors = header->ColorsUsed[0];
    pColor = pData + sizeof(BmpHeader);
    if (colors == 0)
    {
        colors = Bmp8PaletteSize;
    }

    transparent_color = 0;
    for (Sint32 i = 0; i < colors; i++)
    {
        Uint16 r, g, b;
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
            b >>= 3;
            g >>= 3;
            r >>= 3;
            if (b == 0 && g == 0 && r == 0)
                colorTab[i] = PaletteOpaqueBlack;
            else
                colorTab[i] = (b << 10) + (g << 5) + r;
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

    *data = (char *)Mem_New(w * h, BIGHEAP, 1);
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

    char *pData = (char *)Mem_New(size, BIGHEAP, 1);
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
 * Upload a background picture to the top left of the screen's memory. The rows
 * of the file run from the bottom up. A best guess: nothing calls it, and only
 * its message about the color depth is left.
 *
 * @param file  BMP file contents; freed once decoded.
 */
void LoadBackgroundBMP(char *file)
{
    const BmpHeader *header = (const BmpHeader *)file;
    Sint32 w = header->Width[0];
    Sint32 h = header->Height[0];
    if (header->BitsPerPixel != 8)
    {
        printf("\nNot 8 bits per pixel");
        return;
    }

    Sint32 colors = header->ColorsUsed[0];
    if (colors == 0)
        colors = Bmp8PaletteSize;

    Uint16 palette[Bmp8PaletteSize];
    const Uint8 *entry = (const Uint8 *)(file + sizeof(BmpHeader));
    for (Sint32 i = 0; i < colors; i++, entry += Bmp8PaletteEntryBytes)
        palette[i] = ((entry[0] >> 3) << 10) + ((entry[1] >> 3) << 5) + (entry[2] >> 3);

    // Each row of the file is padded to a multiple of four bytes.
    Sint32 rowBytes = (w + 3) / 4 * 4;
    Uint16 *data = (Uint16 *)Mem_New(w * h * sizeof(Uint16), BIGHEAP, 1);
    const Uint8 *in = entry;
    for (Sint32 row = h - 1; row >= 0; row--, in += rowBytes)
    {
        for (Sint32 i = 0; i < w; i++)
            data[row * w + i] = palette[in[i]];
    }
    Mem_Delete(file);

    RECT rect;
    rect.x = 0;
    rect.y = 0;
    rect.w = w;
    rect.h = h;
    LoadImage(&rect, (unsigned long *)data);
    DrawSync(0);
    Mem_Delete(data);
}

/**
 * Add a flat-colored box at the current shell ordering-table entry, then
 * decrement OT_entry.
 *
 * @param x  Screen X of the box's left edge.
 * @param y  Screen Y of the box's top edge.
 * @param w  Box width in pixels.
 * @param h  Box height in pixels.
 * @param r  Red level of the box color.
 * @param g  Green level of the box color.
 * @param b  Blue level of the box color.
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
    OT_entry = OTSIZE - 1;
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

    slicedBuffer = (char *)Mem_New(w * h * sizeof(Uint16), BIGHEAP, 1);
    Uint16 *out = (Uint16 *)slicedBuffer;
    Uint16 *in = (Uint16 *)pImg;
    for (Sint32 k = 0; k < num_slices_x; k++)
    {
        for (Sint32 j = 0; j < height; j++)
        {
            for (Sint32 i = 0; i < slice_width; i++)
                *out++ = *in++;
            in += width - slice_width;
        }
        in += slice_width - width * height;
    }

    Sint32 remainder = width - num_slices_x * slice_width;
    if (remainder > 0)
    {
        for (Sint32 j = 0; j < height; j++)
        {
            for (Sint32 i = 0; i < remainder; i++)
                *out++ = *in++;
            in += width - remainder;
        }
        num_slices_x++;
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
        num_slices_y * num_slices_x * sizeof(RECT), BIGHEAP, 1);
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
                Pack_Pack(PackInPage, slice_width * 2, slice_height,
                                        &dum1, &dum2, bpp, PackAnywhere, 0);
            }
            else if (bpp == 16)
            {
                Pack_Pack(PackInPage, slice_width, slice_height,
                                        &dum1, &dum2, bpp, PackAnywhere, 0);
            }

            r.w = slice_width;
            r.h = slice_height;
            r.x = dum1;
            r.y = dum2;
            sliceTab[k * num_slices_x + j].x = dum1;
            sliceTab[k * num_slices_x + j].y = dum2;
            sliceTab[k * num_slices_x + j].w = slice_width;
            sliceTab[k * num_slices_x + j].h = slice_height;
            LoadImage(&r, (unsigned long *)data);
            data += slice_width * slice_height;
        }

        if (remy > 0)
        {
            if (bpp == 8)
            {
                Pack_Pack(PackInPage, slice_width * 2, remy,
                                        &dum1, &dum2, bpp, PackAnywhere, 0);
            }
            else if (bpp == 16)
            {
                Pack_Pack(PackInPage, slice_width, remy,
                                        &dum1, &dum2, bpp, PackAnywhere, 0);
            }

            r.w = slice_width;
            r.h = remy;
            r.x = dum1;
            r.y = dum2;
            sliceTab[numy * num_slices_x + j].x = dum1;
            sliceTab[numy * num_slices_x + j].y = dum2;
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
                Pack_Pack(PackInPage, remx * 2, slice_height,
                                        &dum1, &dum2, bpp, PackAnywhere, 0);
            }
            else if (bpp == 16)
            {
                Pack_Pack(PackInPage, remx, slice_height,
                                        &dum1, &dum2, bpp, PackAnywhere, 0);
            }

            r.w = remx;
            r.h = slice_height;
            r.x = dum1;
            r.y = dum2;
            sliceTab[k * num_slices_x + numx].x = dum1;
            sliceTab[k * num_slices_x + numx].y = dum2;
            sliceTab[k * num_slices_x + numx].w = remx;
            sliceTab[k * num_slices_x + numx].h = slice_height;
            LoadImage(&r, (unsigned long *)data);
            data += remx * slice_height;
        }

        if (remy > 0)
        {
            if (bpp == 8)
            {
                Pack_Pack(PackInPage, remx * 2, remy,
                                        &dum1, &dum2, bpp, PackAnywhere, 0);
            }
            else if (bpp == 16)
            {
                Pack_Pack(PackInPage, remx, remy,
                                        &dum1, &dum2, bpp, PackAnywhere, 0);
            }

            r.w = remx;
            r.h = remy;
            r.x = dum1;
            r.y = dum2;
            sliceTab[numy * num_slices_x + numx].x = dum1;
            sliceTab[numy * num_slices_x + numx].y = dum2;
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
        Mem_Delete(sliceTab);
        sliceTab = 0;
        return;
    }

    is_packed = 0;
    for (Sint32 j = 0; j < num_slices_y; j++)
    {
        for (Sint32 i = 0; i < num_slices_x; i++)
        {
            Pack_Unpack(sliceTab[j * num_slices_x + i].x,
                        sliceTab[j * num_slices_x + i].y);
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
 * @param r  Red tint level, or NoTint to draw the texture unshaded.
 * @param g  Green tint level, used when r is not NoTint.
 * @param b  Blue tint level, used when r is not NoTint.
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

    if (OT_entry < 0 || OT_entry >= 2 * OTSIZE)
        printf("\nOT_entry is %d", OT_entry);

    if (UsePanelOT != 0)
    {
        pOT = pDoubleBuffer->PanelOT;
    }
    else
    {
        pOT = pDoubleBuffer->OrderingTable + OT_entry;
    }

    bpp8 = bpp == 8;
    for (Sint32 j = 0; j < num_slices_y; j++)
    {
        xt = x;
        for (Sint32 i = 0; i < num_slices_x; i++)
        {
            apoly = (POLY_FT4 *)pPoly;
            pPoly += sizeof(*apoly) / sizeof(*pPoly);

            setPolyFT4(apoly);
            if (r == NoTint)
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
            // Slices are halfwords wide in video memory; an 8-bit texture has two
            // pixels in each.
            setUV4(apoly,
                   (sliceTab[index].x & (PageWidth - 1)) << bpp8,
                   sliceTab[index].y & (PageSize - 1),
                   ((sliceTab[index].x & (PageWidth - 1)) << bpp8) + (sliceTab[index].w << bpp8),
                   sliceTab[index].y & (PageSize - 1),
                   (sliceTab[index].x & (PageWidth - 1)) << bpp8,
                   (sliceTab[index].y & (PageSize - 1)) + sliceTab[index].h,
                   ((sliceTab[index].x & (PageWidth - 1)) << bpp8) + (sliceTab[index].w << bpp8),
                   (sliceTab[index].y & (PageSize - 1)) + sliceTab[index].h);

            setSemiTrans(apoly, Trans != 0);
            setShadeTex(apoly, r == NoTint);
            apoly->tpage = getTPage(bpp == 8 ? Texture8Bit : Texture16Bit, TransAverage,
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

/**
 * Meant for a high-resolution mode of the shell. It is only ever cleared, and
 * nothing reads it.
 */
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
        setXYWH(apoly, x, y, r->w, r->h);
        setUV4(apoly,
               r->x & (PageWidth - 1), r->y & (PageSize - 1),
               (r->x & (PageWidth - 1)) + r->w, r->y & (PageSize - 1),
               r->x & (PageWidth - 1), (r->y & (PageSize - 1)) + r->h,
               (r->x & (PageWidth - 1)) + r->w, (r->y & (PageSize - 1)) + r->h);
        apoly->tpage = getTPage(Texture16Bit, TransAverage, r->x, r->y);
    }
    else
    {
        // The rectangle is in halfwords, with two pixels in each.
        setXYWH(apoly, x, y, r->w << 1, r->h);
        setUV4(apoly,
               (r->x & (PageWidth - 1)) << 1, r->y & (PageSize - 1),
               ((r->x & (PageWidth - 1)) << 1) + (r->w << 1), r->y & (PageSize - 1),
               (r->x & (PageWidth - 1)) << 1, (r->y & (PageSize - 1)) + r->h,
               ((r->x & (PageWidth - 1)) << 1) + (r->w << 1), (r->y & (PageSize - 1)) + r->h);
        apoly->tpage = getTPage(Texture8Bit, TransAverage, r->x, r->y);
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

    if (sliceTab == 0)
    {
        Sint32 dum1;
        Sint32 dum2;
        sliceTab = (RECT *)Mem_New(sizeof(RECT), BIGHEAP, 1);
        Pack_Pack(PackInPage, slice_width, slice_height,
                                &dum1, &dum2, 16, PackAnywhere, 0);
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
    Sint32 numx = width / slice_width;
    Sint32 remx = width - numx * slice_width;
    Sint32 numy = height / slice_height;
    Sint32 remy = height - numy * slice_height;
    Sint32 j;
    Sint32 k;
    Pack_NoBottom = 1;

    for (j = 0; j < numx; j++)
    {
        data = data_col;
        yt = y;
        for (k = 0; k < numy; k++)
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
        for (k = 0; k < numy; k++)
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
 * Replace every 0x0000 pixel of a 16-bit image with PaletteOpaqueBlack, so that black
 * areas draw as opaque black instead of transparent.
 */
void SlicedImage::removeBlack()
{
    if (bpp != 16)
        return;
    Uint16 *buf = (Uint16 *)slicedBuffer;
    Sint32 temp = width * height;
    for (Sint32 i = 0; i < temp; i++, buf++)
    {
        if (*buf == 0)
            *buf = PaletteOpaqueBlack;
    }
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

    m_image = new SlicedImage(buf, w, h, slicew, sliceh, m_bpp, clut);
    buf = 0;
    m_packed = pack;
    if (pack != 0)
    {
        m_image->pack();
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
    m_bpp = 16;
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

    unsigned long *buf = (unsigned long *)Mem_New(w * h * sizeof(Uint16), BIGHEAP, 1);
    StoreImage(&r, buf);
    DrawSync(0);

    m_image = new SlicedImage((char *)buf, w, h, slicew, sliceh, 16, 0);
    m_image->removeBlack();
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
 * @param r  Red tint level, or NoTint to draw unshaded; packed sprites only.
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

/**
 * Start with an empty buffer. Nothing makes a PadBuffer, so what this does is a
 * best guess.
 *
 * @param which  Controller to read, or any other number for both.
 */
PadBuffer::PadBuffer(Sint32 which)
{
    entries = 0;
    down = 0;
    first = 0;
    last = 0;
    mWhich_pad = which;
    if (mIgnoreTwo)
        mWhich_pad = 0;
}

/** Middle of the shell's screen, which is 640 pixels wide. */
enum { MiddleX = 320 };

/** Size of the selected entry, in 256ths of that of the others. */
enum { SelectedScale = 320 };

/**
 * Build the item metrics and erase sprites used by a vertical shell menu.
 *
 * The entries are centered as a block between top and bottom unless ylist
 * gives their positions. Each entry gets an erase sprite captured from the
 * screen behind it, and its text is drawn once in the unselected color before
 * the initial selection is made.
 *
 * @param top  Top of the vertical layout range.
 * @param bottom  Bottom of the vertical layout range.
 * @param spacing  Extra space inserted between entries.
 * @param items  Null-terminated text for each entry.
 * @param num  Number of entries.
 * @param xlist  Screen X of each entry's text, or null for the middle of the
 *               screen. The erase sprite of an entry at 0 or at MiddleX starts
 *               near the left edge.
 * @param ylist  Screen Y of each entry, or null to center the entries between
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
    font_scale_big = (font_scale * SelectedScale) / 256;

    for (Sint32 i = 0; i < num_items; i++)
    {
        strcpy(list[i].string, items[i]);
        list[i].w = Mess_TextWidth(items[i]);
        list[i].h = Mess_TextHeight(items[i]);
        list[i].x = (xlist != 0) ? xlist[i] : MiddleX;
        list[i].baseline = Mess_TextHeightAboveBaseline(list[i].string);
        list[i].grayed = 0;
        tot_h += item_spacing + list[i].h;
    }

    Sint32 y = (top + bottom - tot_h) / 2;
    for (Sint32 i = 0; i < num_items; i++)
    {
        // Boxes that rub out the items: where one starts for an item in the middle of the
        // screen, how far left of any other item, and the width.
        enum { EraseLeftX = 45, EraseLeftMargin = 230, EraseWidth = 550 };

        list[i].y = y + (list[i].h >> 1);
        y += item_spacing + list[i].h;
        // Without a list the centered position stays.
        list[i].y = (ylist != 0) ? ylist[i] : list[i].y;

        // xlist is null in the only menu that is made, so this reads the start of memory:
        // a mistake of the original.
        if (xlist[i] != 0 && xlist[i] != MiddleX)
        {
            list[i].erase_sprite_x = list[i].x - EraseLeftMargin;
        }
        else
        {
            list[i].erase_sprite_x = EraseLeftX;
        }

        list[i].erase_sprite =
            new Sprite(
                list[i].erase_sprite_x,
                list[i].y -
                    (((list[i].h >> 1) * font_scale_big) /
                     font_scale) - 1,
                EraseWidth,
                ((list[i].h * font_scale_big) /
                 font_scale) + 4,
                1, 32, 128);

        DrawSync(0);
        if (list[i].grayed != 0)
        {
            Mess_SetRGB(DimGrayLevel, DimGrayLevel, DimGrayLevel, 0);
        }
        else
        {
            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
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
    if (tick < CursorPlaced && i == selected)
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
    Mess_SetTextJustify(CENTREJUSTIFY);
    Mess_SetFontScale(font_scale);

    if (tick == CursorMoved - 1 || tick == CursorMoved)
    {
        tri_off = (((list[old_selected].w >> 1) * font_scale_big) /
                   font_scale) + CursorGap;
        if (mEraseTri1 != 0)
        {
            mEraseTri1->draw(list[old_selected].x - tri_off - CursorWidth / 2,
                             list[old_selected].y - CursorHeight / 2,
                             0, NoTint, NoTint, NoTint);
        }
        if (mEraseTri2 != 0)
        {
            mEraseTri2->draw(list[old_selected].x + tri_off - CursorWidth / 2,
                             list[old_selected].y - CursorHeight / 2,
                             0, NoTint, NoTint, NoTint);
        }
        if (tick == CursorMoved - 1)
        {
            list[selected].w = Mess_TextWidth(list[selected].string);
        }
    }

    for (Sint32 i = 0; i < num_items; i++)
    {
        list[i].erase_sprite->draw(
            list[i].erase_sprite_x,
            list[i].y - (((list[i].h >> 1) * font_scale_big) /
                         font_scale) - 1,
            0, NoTint, NoTint, NoTint);

        if (i == selected)
        {
            Mess_SetRGB(GoldRed, GoldGreen, GoldBlue, 0);
            Mess_SetFontScale(font_scale_big);
            y = list[i].y -
                ((((list[i].h >> 1) - list[i].baseline) * font_scale_big) /
                 font_scale);
        }
        else
        {
            if (list[i].grayed != 0)
            {
                Mess_SetRGB(DimGrayLevel, DimGrayLevel, DimGrayLevel, 0);
            }
            else
            {
                Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
            }
            y = list[i].y - (list[i].h >> 1) + list[i].baseline;
        }

        Mess_DrawText(list[i].x, y, list[i].string,
                                   0, 0, 256, 0);
        Mess_SetFontScale(font_scale);
    }

    tri_off = (((list[selected].w >> 1) * font_scale_big) /
               font_scale) + CursorGap;

    if (tick == CursorPlaced)
    {
        delete mEraseTri1;

        mEraseTri1 = new Sprite(
            list[selected].x -
                (((list[selected].w >> 1) * font_scale_big) / font_scale) -
                (CursorGap + CursorWidth / 2),
            list[selected].y - CursorHeight / 2, CursorWidth, CursorHeight, 1, 0, 0);

        delete mEraseTri2;

        mEraseTri2 = new Sprite(
            list[selected].x +
                (((list[selected].w >> 1) * font_scale_big) / font_scale) +
                (CursorGap - CursorWidth / 2),
            list[selected].y - CursorHeight / 2, CursorWidth, CursorHeight, 1, 0, 0);
    }

    if (tick > CursorBlinkOff && tick <= CursorBlinkStart)
    {
        if (mTri1 != 0)
        {
            mTri1->draw(list[selected].x - tri_off - CursorWidth / 2,
                        list[selected].y - CursorHeight / 2,
                        0, NoTint, NoTint, NoTint);
        }
        if (mTri2 != 0)
        {
            mTri2->draw(list[selected].x + tri_off - CursorWidth / 2,
                        list[selected].y - CursorHeight / 2,
                        0, NoTint, NoTint, NoTint);
        }
    }
    else if (tick == CursorBlinkOff - 1 || tick == CursorBlinkOff)
    {
        mEraseTri1->draw(list[selected].x - tri_off - CursorWidth / 2,
                         list[selected].y - CursorHeight / 2,
                         0, NoTint, NoTint, NoTint);
        mEraseTri2->draw(list[selected].x + tri_off - CursorWidth / 2,
                         list[selected].y - CursorHeight / 2,
                         0, NoTint, NoTint, NoTint);
    }

    tick--;
    if (tick <= 0)
    {
        tick = CursorBlinkStart;
    }
}

/**
 * Draw the erase sprites over the selection cursor and every menu entry.
 */
void VerticalMenu::erase()
{
    Sint32 tri_off = (((list[selected].w >> 1) * font_scale_big) /
                   font_scale) + CursorGap;

    if (tick < CursorPlaced)
    {
        if (mEraseTri1 != 0)
        {
            mEraseTri1->draw(list[selected].x - tri_off - CursorWidth / 2,
                             list[selected].y - CursorHeight / 2,
                             0, NoTint, NoTint, NoTint);
        }
        if (mEraseTri2 != 0)
        {
            mEraseTri2->draw(list[selected].x + tri_off - CursorWidth / 2,
                             list[selected].y - CursorHeight / 2,
                             0, NoTint, NoTint, NoTint);
        }
    }

    for (Sint32 i = 0; i < num_items; i++)
    {
        list[i].erase_sprite->draw(
            list[i].erase_sprite_x,
            list[i].y - (((list[i].h >> 1) * font_scale_big) /
                         font_scale) - 1,
            0, NoTint, NoTint, NoTint);
    }
}

/**
 * Select an entry unless it is grayed out, remembering the previous selection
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
    if (tick >= CursorPlaced)
        tick = CursorMovedAgain;
    else
        tick = CursorMoved;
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
 * Move the selection to the previous entry that is not grayed out, wrapping
 * from the first entry to the last.
 *
 * While a selection change is still being drawn it only
 * clears both controllers' triggers.
 */
void VerticalMenu::up()
{
    if (tick >= CursorPlaced)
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
 * Move the selection to the next entry that is not grayed out, wrapping from
 * the last entry to the first.
 *
 * While a selection change is still being drawn it only
 * clears both controllers' triggers.
 */
void VerticalMenu::down()
{
    if (tick >= CursorPlaced)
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
    Mess_SetTextJustify(CENTREJUSTIFY);
    Mess_SetFontScale(font_scale);

    for (Sint32 i = 0; i < num_items; i++)
    {
        list[i].erase_sprite->draw(
            list[i].erase_sprite_x,
            list[i].y - (((list[i].h >> 1) * font_scale_big) /
                         font_scale) - 1,
            0, NoTint, NoTint, NoTint);

        if (list[i].grayed != 0)
        {
            Mess_SetRGB(DimGrayLevel, DimGrayLevel, DimGrayLevel, 0);
        }
        else
        {
            Mess_SetRGB(GrayLevel, GrayLevel, GrayLevel, 0);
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
