// SHELLUTILS.cpp -- Loading of BMP files, and the state of the ordering table that menus are drawn into.

#include "SHELLUTILS.h"
#include "BMP8.h"
#include "DB.h"
#include "FILEIO.h"
#include "MEM.h"
#include "PAL.h"
#include "PAL256.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>

/** Entry of the ordering table for the next primitive of a menu. */
Sint32 OT_entry = OTSIZE;

/** Nothing uses this one. */
static Sint32 OT_half = 0;

/**
 * Decode an 8-bit BMP held in memory. Only Load8BitBMP uses this; the game has its own
 * copy in IMAGE.cpp.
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
 * Load an 8-bit BMP file and decode it with Load8BitBMP2. Nothing calls this.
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
    if (colors == 0) colors = Bmp8PaletteSize;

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
