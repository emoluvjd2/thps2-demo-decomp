#ifndef BMP8_INC_H
#define BMP8_INC_H

#include "TYPES.h"

/**
 * The two headers at the start of a Windows bitmap; the palette follows them.
 * The 32-bit fields do not stand at whole words, so each is two halves, the
 * low one first.
 */
struct BmpHeader
{
    Uint16 Type;
    Uint16 FileSize[2];
    Uint16 Reserved[2];
    Uint16 PixelOffset[2];

    Uint16 InfoSize[2];
    Uint16 Width[2];
    Uint16 Height[2];
    Uint16 Planes;
    Uint16 BitsPerPixel;
    Uint16 Compression[2];
    Uint16 ImageSize[2];
    Uint16 PixelsPerMeterX[2];
    Uint16 PixelsPerMeterY[2];
    /** Colors in the palette, or 0 for as many as the pixels can tell apart. */
    Uint16 ColorsUsed[2];
    Uint16 ColorsImportant[2];
};

enum {
    Bmp8PaletteEntryBytes = 4,
    Bmp8PaletteSize = 256,
    /** Red and blue from here on, without green, stand for the transparent color. */
    Bmp8MagentaLevel = 248
};

#endif
