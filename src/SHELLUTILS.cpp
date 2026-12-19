// SHELLUTILS.cpp -- Shell graphics: BMP loading, sliced VRAM images, sprites, vertical menus
// Object: SHELLUTILS.CPP, text 0x8005E214-0x80060EF4

#include "globals.h"
#include "SHELLUTILS.h"
#include "CCLASS.h"
#include "DB.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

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

/** Pixel buffer split into independently packable VRAM rectangles. */
struct SlicedImage : CClass {
    int width;
    int height;
    int slice_width;
    int slice_height;
    char *slicedBuffer;
    RECT *sliceTab;
    int num_slices_x;
    int num_slices_y;
    int bpp;
    Uint16 clut;
    int is_packed;
    int m_removed_from_memory;

    /** Build a sliced image by copying the source pixels, which it then frees. */
    SlicedImage(char *pImg, int w, int h, int slicew, int sliceh,
                int bpp, Uint16 clut);
    /** Release the image's VRAM slices, palette slot, and backing pixels. */
    ~SlicedImage();

    /** Pack every image slice into VRAM and remember its packed rectangle. */
    int pack();

    /** Release the packed VRAM slices. */
    void unpack();

    /** Turn fully black pixels of a 16-bit image into opaque black (0x8000). */
    void removeBlack();

    /** Upload and draw this image one VRAM slice at a time. */
    void rotateDraw(int x, int y);

    /** Draw every packed slice as a textured quad. */
    void draw(int x, int y, int usePanelOT, int r, int g, int b,
              int transparent, int drawStraight);
};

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
    static int mIgnoreTwo;

    int entries;
    int down;
    int buffer[64];
    int first;
    int last;
    int current;
    int mWhich_pad;

    /** Release the input buffer through the CClass allocator. */
    ~PadBuffer();
};

#include "VERTICALMENU.h"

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
/** Byte offsets in the little-endian BMP header consumed by Load8BitBMP2. */
enum ShellBitmapOffset {
    ShellBitmapWidthOffset = 18,
    ShellBitmapHeightOffset = 22,
    ShellBitmapDepthOffset = 28,
    ShellBitmapColorCountOffset = 46,
    ShellBitmapPaletteOffset = 54,
    ShellBitmapPaletteGreenOffset = 56
};

/**
 * Shell ordering-table entry that the next shell primitive is added at; each
 * primitive steps it back one. OT_half is cleared with it by ResetOT.
 */
int OT_entry = 0x1000;
static int OT_half = 0;

/** Report an out-of-range shell ordering-table entry before drawing. */
static inline void CheckShellOTEntry()
{
    if ((unsigned int)OT_entry >= 0x2000)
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
 * Address:   0x8005E214
 * Load8BitBMP2(char *, char **, int *, int *, unsigned short *)
 *
 * @param pData  BMP file contents; freed once decoded.
 * @param data  Receives the allocated pixel buffer.
 * @param ww  Receives the padded width.
 * @param hh  Receives the height.
 * @param clut  Receives the CLUT holding the uploaded palette.
 * @return 1 after decoding and uploading the palette, or 0 for a non-8-bit BMP.
 */
int Load8BitBMP2(char *pData, char **data, int *ww, int *hh, unsigned short *clut)
{
    int clutx;
    int cluty;
    int w;
    int h;
    int bpp;
    int colors;
    int transparent_color;
    unsigned short colorTab[256];
    char *pColor;
    RECT r;
    int pad;
    char *in;
    char *out;

    *data = 0;
    w = *(unsigned short *)(pData + ShellBitmapWidthOffset);
    bpp = *(unsigned short *)(pData + ShellBitmapDepthOffset);
    h = *(unsigned short *)(pData + ShellBitmapHeightOffset);
    if (bpp != 8)
    {
        printf(ShellInvalidBitmapDepthMessage, bpp);
        return 0;
    }

    colors = *(unsigned short *)(pData + ShellBitmapColorCountOffset);
    pColor = pData + ShellBitmapPaletteOffset;
    if (colors == 0)
    {
        colors = 256;
    }

    int i = 0;
    transparent_color = 0;
    if (colors != 0)
    {
        unsigned short opaqueBlack = 0x8000;
        unsigned short *pal = colorTab;
        char *src = pData + ShellBitmapPaletteGreenOffset;
        do
        {
            unsigned short r = *pColor;
            unsigned short g = *(src - 1);
            unsigned short b = *src;
            if (r >= 248 && g == 0 && b >= 248)
            {
                transparent_color = i;
                *pal = 0;
            }
            else
            {
                r >>= 3;
                g >>= 3;
                b >>= 3;
                if (r == 0 && g == 0 && b == 0)
                {
                    *pal = opaqueBlack;
                }
                else
                {
                    *pal = b + ((r << 10) + (g << 5));
                }
            }
            src += 4;
            pColor += 4;
            i++;
            pal++;
        } while (i < colors);
    }

    clutx = Pal256X;
    cluty = Pal256Y + GetFree256Slot();
    r.w = 256;
    r.h = 1;
    r.x = clutx;
    r.y = cluty;
    LoadImage(&r, (unsigned long *)colorTab);
    DrawSync(0);

    int widthForDivision = w;
    if (w < 0)
    {
        widthForDivision = w + 3;
    }
    pad = widthForDivision >> 2;
    pad = w - (pad << 2);
    if (pad > 0)
    {
        pad = 4 - pad;
    }
    w += pad;

    *data = (char *)Mem_New(w * h, 1, 1);
    in = pData + (colors * 4 + ShellBitmapPaletteOffset);
    out = *data + (h - 1) * w;
    int j = 0;
    if (h != 0)
    {
        do
        {
            int rowWidth = w - pad;
            for (int i = 0; i < rowWidth; i++)
            {
                *out++ = *in++;
            }

            for (int i = 0; i < pad; i++)
            {
                *out++ = transparent_color;
                in++;
            }
            j++;
            out -= w * 2;
        } while (j < h);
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
 * Address:   0x8005E49C
 * Load8BitBMP(char *, char **, int *, int *, unsigned short *)
 *
 * @param file  BMP filename to open and load.
 * @param data  Receives the allocated pixel buffer.
 * @param ww  Receives the padded width.
 * @param hh  Receives the height.
 * @param clut  Receives the CLUT holding the uploaded palette.
 * @return 0 when the file is missing or memory is unavailable; otherwise 1.
 */
int Load8BitBMP(char *file, char **data, int *ww, int *hh, unsigned short *clut)
{
    int size = FileIO_Open(file);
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
 * Add a flat-coloured box at the current shell ordering-table entry, then
 * decrement OT_entry.
 *
 * Address:   0x8005E55C
 * DrawColoredBox(int, int, int, int, unsigned char, unsigned char, unsigned char)
 *
 * @param x  Screen X of the box's left edge.
 * @param y  Screen Y of the box's top edge.
 * @param w  Box width in pixels.
 * @param h  Box height in pixels.
 * @param r  Red level of the box colour.
 * @param g  Green level of the box colour.
 * @param b  Blue level of the box colour.
 */
void DrawColoredBox(int x, int y, int w, int h, unsigned char r, unsigned char g, unsigned char b)
{
    POLY_F4 *Poly = (POLY_F4 *)pPoly;
    pPoly += sizeof(POLY_F4) / 4;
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
 * Address:   0x8005E624
 * SetClippingBox(int, int, int, int)
 *
 * @param x  Screen X of the drawing area's left edge.
 * @param y  Screen Y of the drawing area's top edge.
 * @param w  Drawing-area width in pixels.
 * @param h  Drawing-area height in pixels.
 */
void SetClippingBox(int x, int y, int w, int h)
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
    pPoly = (unsigned int *)(pClip + 1);
}

/**
 * Set the shell ordering-table cursor OT_entry to 0xFFF and clear OT_half.
 *
 * Address:   0x8005E6D0
 * ResetOT(void)
 */
void ResetOT(void)
{
    OT_half = 0;
    OT_entry = 0xFFF;
}

/**
 * Build a SlicedImage by copying source pixels into column slices, tracking full
 * and partial slice counts for later packing and drawing.
 *
 * Address:   0x8005E6E4
 * SlicedImage::SlicedImage(char *, int, int, int, int, int, unsigned short)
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
    char *pImg, int w, int h, int slicew, int sliceh,
    int arg_bpp, Uint16 arg_clut)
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
    int slicesX = num_slices_x;
    int copyW = slice_width;
    int k = 0;
    while (k < slicesX)
    {
        int rows = height;
        int j = 0;
        while (j < rows)
        {
            int i = 0;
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

    int remainder = width - slicesX * copyW;
    if (remainder > 0)
    {
        int j = 0;
        if (height > 0)
        {
            do
            {
                int i = 0;
                while (i < remainder)
                {
                    *out = *in;
                    in++;
                    i++;
                    out++;
                }
                j++;
                in += width - remainder;
            } while (j < height);
        }
        num_slices_x = num_slices_x + 1;
    }

    Mem_Delete(pImg);
    m_removed_from_memory = 0;
}

/**
 * Release the image's VRAM slices, its palette slot when 8-bit, and its
 * pixel buffer unless m_removed_from_memory is set.
 *
 * Address:   0x8005E8E0
 * SlicedImage::~SlicedImage()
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
 * Address:   0x8005E9A8
 * SlicedImage::pack(void)
 *
 * @return Zero if already packed; otherwise the final GPU synchronization
 *         result.
 */
int SlicedImage::pack()
{
    int j, k;
    unsigned short *data_col, *data;
    RECT r;
    int remx;
    int numy;
    int remy;
    int dum1, dum2;

    if (is_packed)
    {
        return 0;
    }

    is_packed = 1;
    sliceTab = (RECT *)Mem_New(
        num_slices_y * num_slices_x * sizeof(RECT), 1, 1);
    data_col = (unsigned short *)slicedBuffer;

    int numx = width / slice_width;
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
            unsigned short packedX = dum1;
            unsigned short packedY = dum2;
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
            unsigned short packedX = dum1;
            unsigned short packedY = dum2;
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
            unsigned short packedX = dum1;
            unsigned short packedY = dum2;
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
            unsigned short packedX = dum1;
            unsigned short packedY = dum2;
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
 *
 * Address:   0x8005EFD4
 * SlicedImage::unpack(void)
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
        for (int j = 0; j < num_slices_y; j++)
        {
            for (int i = 0; i < num_slices_x; i++)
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
 * Address:   0x8005F0BC
 * SlicedImage::draw(int, int, int, int, int, int, int, int)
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
void SlicedImage::draw(int x, int y, int UsePanelOT, int r, int g, int b,
                       int Trans, int DrawStraight)
{
    int xt;
    int yt = y;
    int index = 0;
    unsigned int *pOT;
    POLY_FT4 *apoly;
    int bpp8;
    int j = 0;
    int i;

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
            pPoly = (unsigned int *)(apoly + 1);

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
                unsigned char sliceY = sliceTab[index].y;
                unsigned char sliceH = sliceTab[index].h;
                apoly->v2 = sliceH + sliceY;
            }
            apoly->u3 =
                ((sliceTab[index].x & 0x3f) << bpp8) +
                (sliceTab[index].w << bpp8);
            {
                unsigned char sliceY = sliceTab[index].y;
                unsigned char sliceH = sliceTab[index].h;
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
int HiresMode;

/**
 * Draw a VRAM rectangle as a textured quad at the requested screen
 * position, accounting for 16-bit and 8-bit texture widths.
 *
 * Address:   0x8005F534
 * DrawIt(RECT *, int, int, int, int)
 *
 * @param r  Source rectangle in VRAM.
 * @param x  Screen X of the quad's left edge.
 * @param y  Screen Y of the quad's top edge.
 * @param bpp  Source texture bit depth.
 * @param clut  Encoded CLUT address used by indexed textures.
 */
void DrawIt(RECT *r, int x, int y, int bpp, int clut)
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
               (unsigned char)(r->x & 0x3f), r->y,
               (unsigned char)(r->x & 0x3f) + r->w,
               r->y,
               (unsigned char)(r->x & 0x3f),
               r->h + r->y,
               (unsigned char)(r->x & 0x3f) + r->w,
               r->h + r->y);
        apoly->tpage = getTPage(2, 0, r->x, r->y);
    }
    else
    {
        setXYWH(apoly, x, y, (r->w) << 1,
                r->h);
        setUV4(apoly,
               ((unsigned char)(r->x & 0x3f)) << 1,
               r->y,
               (((unsigned char)(r->x & 0x3f)) << 1) +
                   ((r->w) << 1),
               r->y,
               ((unsigned char)(r->x & 0x3f)) << 1,
               r->h + r->y,
               (((unsigned char)(r->x & 0x3f)) << 1) +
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
 * Address:   0x8005F6DC
 * SlicedImage::rotateDraw(int, int)
 *
 * @param x  Screen X of the image's left edge.
 * @param y  Screen Y of the image's top edge.
 */
void SlicedImage::rotateDraw(int x, int y)
{
    int xt;
    int yt;
    RECT r;
    unsigned short *data_col;
    unsigned short *data;
    int remx;
    int j;
    int k;

    if (sliceTab == 0)
    {
        int dum1;
        int dum2;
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
    data_col = (unsigned short *)slicedBuffer;
    int num_slices_x = width / slice_width;
    remx = width - num_slices_x * slice_width;
    int num_slices_y = height / slice_height;
    int remy = height - num_slices_y * slice_height;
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
 *
 * Address:   0x8005FA38
 * SlicedImage::removeBlack(void)
 */
void SlicedImage::removeBlack()
{
    if (bpp != 16)
        return;
    int temp = width * height;
    Uint16 *buf = (Uint16 *)slicedBuffer;
    if (temp <= 0)
        return;
    int i = 0;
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
 * Address:   0x8005FA98
 * Sprite::Sprite(char *, int, int, int)
 *
 * @param file  BMP filename to load.
 * @param pack  Whether to pack the image into VRAM immediately.
 * @param slicew  Slice width, or 0 to keep it unsliced.
 * @param sliceh  Slice height, or 0 to keep it unsliced.
 */
Sprite::Sprite(char *file, int pack, int slicew, int sliceh)
{
    char *buf;
    int w;
    int h;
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
 * Address:   0x8005FB8C
 * Sprite::Sprite(int, int, int, int, int, int, int)
 *
 * @param x  Left edge of the area to capture.
 * @param y  Top edge of the area to capture.
 * @param w  Width of the captured area in pixels.
 * @param h  Height of the captured area in pixels.
 * @param pack  Whether to pack the captured image into VRAM immediately.
 * @param slicew  Slice width, or 0 to keep it unsliced.
 * @param sliceh  Slice height, or 0 to keep it unsliced.
 */
Sprite::Sprite(int x, int y, int w, int h,
               int pack, int slicew, int sliceh)
{
    RECT r;
    int bpp = 16;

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
 *
 * Address:   0x8005FCBC
 * Sprite::~Sprite()
 */
Sprite::~Sprite()
{
    delete m_image;
}

/**
 * Draw a packed sprite through its VRAM slices, or upload and draw an unpacked
 * sprite directly.
 *
 * Address:   0x8005FD28
 * Sprite::draw(int, int, int, int, int, int)
 *
 * @param x  Screen X of the sprite's left edge.
 * @param y  Screen Y of the sprite's top edge.
 * @param UsePanelOT  Nonzero to submit through the panel ordering table.
 * @param r  Red tint level, or -1 to draw unshaded; packed sprites only.
 * @param g  Green tint level; packed sprites only.
 * @param b  Blue tint level; packed sprites only.
 */
void Sprite::draw(int x, int y, int UsePanelOT, int r, int g, int b)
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
 *
 * Address:   0x8005FD8C
 * EraseSprite::~EraseSprite()
 */
EraseSprite::~EraseSprite()
{
    Mem_Delete(mData);
}

/**
 * Build the item metrics and erase sprites used by a vertical shell menu.
 *
 * The entries are centred as a block between top and bottom unless ylist
 * gives their positions. Each entry gets a 550-pixel-wide erase sprite
 * captured from the screen behind it, and its text is drawn once in the
 * unselected colour before the initial selection is made.
 *
 * Address:   0x8005FDE0
 * VerticalMenu::VerticalMenu(int, int, int, char **, int, int *, int *, int)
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
VerticalMenu::VerticalMenu(int top, int bottom, int spacing, char **items,
                           int num, int *xlist, int *ylist, int selection)
{
    int tot_h = 0;

    item_spacing = spacing;
    num_items = num;
    font_scale = Mess_GetFontScale();
    font_scale_big = (font_scale * 320) / 256;

    for (int i = 0; i < num_items; i++)
    {
        strcpy(list[i].string, items[i]);
        list[i].w = Mess_TextWidth(items[i]);
        list[i].h = Mess_TextHeight(items[i]);
        list[i].x = (xlist != 0) ? xlist[i] : 320;
        list[i].baseline = Mess_TextHeightAboveBaseline(list[i].string);
        list[i].grayed = 0;
        tot_h += item_spacing + list[i].h;
    }

    int y = (top + bottom - tot_h) / 2;
    for (int i = 0; i < num_items; i++)
    {
        int item_y = y + (list[i].h >> 1);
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
 * Address:   0x800601A4
 * VerticalMenu::setString(int, char *)
 *
 * @param i  Menu-entry index to update.
 * @param string  Replacement label text.
 */
void VerticalMenu::setString(int i, char *string)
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
 *
 * Address:   0x80060214
 * VerticalMenu::~VerticalMenu()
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

    for (int i = 0; i < num_items; i++)
    {
        delete list[i].erase_sprite;
    }

}

/**
 * Draw all menu entries, rebuild the transition erase sprites when needed,
 * and advance the selection animation timer.
 *
 * Address:   0x80060368
 * VerticalMenu::draw(void)
 */
void VerticalMenu::draw()
{
    int tri_off;
    int y;
    int i;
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
 *
 * Address:   0x80060970
 * VerticalMenu::erase(void)
 */
void VerticalMenu::erase()
{
    int tri_off = (((list[selected].w >> 1) * font_scale_big) /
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

    for (int i = 0; i < num_items; i++)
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
 * Address:   0x80060AF4
 * VerticalMenu::select(int)
 *
 * @param num  Menu-entry index to select.
 */
void VerticalMenu::select(int num)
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
 * Address:   0x80060B40
 * VerticalMenu::getSelected(void)
 *
 * @return Current selected menu-entry index.
 */
int VerticalMenu::getSelected()
{
    return selected;
}

/**
 * Move the selection to the previous entry that is not greyed out, wrapping
 * from the first entry to the last.
 *
 * While a selection change is still being drawn (tick 61 or more) it only
 * clears both controllers' triggers.
 *
 * Address:   0x80060B4C
 * VerticalMenu::up(void)
 */
void VerticalMenu::up()
{
    if (tick >= 61)
    {
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return;
    }

    int choice = selected - 1;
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
 *
 * Address:   0x80060C04
 * VerticalMenu::down(void)
 */
void VerticalMenu::down()
{
    if (tick >= 61)
    {
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return;
    }

    int choice = selected + 1;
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
 *
 * Address:   0x80060CB8
 * VerticalDialog::~VerticalDialog()
 */
VerticalDialog::~VerticalDialog()
{
}

/**
 * Draw every dialog item's erase sprite and text at the menu font scale.
 *
 * Address:   0x80060D08
 * VerticalDialog::draw(void)
 */
void VerticalDialog::draw()
{
    Mess_SetTextJustify(0);
    Mess_SetFontScale(font_scale);

    for (int i = 0; i < num_items; i++)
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
int PadBuffer::mIgnoreTwo = 0;

/**
 * Destroy the shell's input buffer. Its controller states are stored inline.
 *
 * Address:   0x80060E94
 * PadBuffer::~PadBuffer()
 */
PadBuffer::~PadBuffer()
{
}
