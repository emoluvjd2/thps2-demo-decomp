// IMAGE.cpp -- Clipping boxes, CLUT transparency, 8-bit BMP loading, and the
// Image, SlicedImage2, Sprite2 and RotateSprite classes
// Object: IMAGE.CPP, text 0x8005C258-0x8005DAA4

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
#include "BMP8.h"
#include "PAL.h"
#include "FILEIO.h"
#include "RCOSSIN.h"

struct SDoubleBuffer;

/**
 * One rectangular pixel slice owned by SlicedImage2: its packed VRAM position,
 * size, and copied pixel words.
 */
struct Slice {
    short x;
    short y;
    short w;
    short h;
    unsigned short *data;
};

// Prototypes
void MakeTransparentClut2(int x, int y);
int Load8BitBMP_2(
    char *pData, char **data, int *ww, int *hh, unsigned short *clut);
int Load8BitBMP_(
    char *file, char **data, int *ww, int *hh, unsigned short *clut);

// Externals

#define IMAGE_SIN(angle) \
    (SinCosTable[(angle) & 0xfff].Sin)
#define IMAGE_COS(angle) \
    (SinCosTable[(angle) & 0xfff].Cos)

/** Locate a slice by its row-major index in the image's slice table. */
static inline Slice *imageSliceAt(const SlicedImage2 *image, int index)
{
    return (Slice *)(index * sizeof(Slice) + (unsigned long)image->SliceTab);
}

// Copy one slice's pixels from SRC into SLICE->data, allocating that buffer
// first when NEEDS_ALLOCATION is nonzero. After each row, SRC skips to the
// same column on the next source row.
#define IMAGE_COPY_SLICE_PIXELS(SLICE, SRC, SLICE_W, SLICE_H, SOURCE_W, NEEDS_ALLOCATION) \
    { \
        unsigned short *out; \
        unsigned short *in = (SRC); \
        if ((NEEDS_ALLOCATION) != 0) { \
            (SLICE)->data = (unsigned short *)Mem_New( \
                (SLICE_W) * (SLICE_H) * sizeof(unsigned short), 1, 1); \
        } \
        out = (SLICE)->data; \
        for (int j = 0; j < (SLICE_H); j++) { \
            int i = 0; \
            if ((SLICE_W) > 0) { \
                do { \
                    *out++ = *in++; \
                    i++; \
                } while (i < (SLICE_W)); \
            } \
            in += (SOURCE_W) - (SLICE_W); \
        } \
    }

// Functions

/**
 * Add a draw-area primitive for (x, y, w, h) to the panel ordering table.
 *
 * Address:   0x8005C258
 * SetClippingBox2(int, int, int, int)
 *
 * @param x  Left edge in screen pixels.
 * @param y  Top edge, relative to the current display buffer's Top.
 * @param w  Width in pixels.
 * @param h  Height in pixels.
 */
void SetClippingBox2(int x, int y, int w, int h) {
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
    pPoly = (unsigned int *)(pClip + 1);
}

/**
 * Reads the 256-entry CLUT at (x, y) back from VRAM, sets the
 * semi-transparency bit on every nonzero entry, and uploads it again.
 *
 * Address:   0x8005C2FC
 * MakeTransparentClut2(int, int)
 *
 * @param x  VRAM X coordinate of the CLUT.
 * @param y  VRAM Y coordinate of the CLUT.
 */
void MakeTransparentClut2(int x, int y) {
    unsigned short *buf =
        (unsigned short *)Mem_New(256 * sizeof(unsigned short), 1, 1);
    RECT temp;
    temp.x = x;
    temp.y = y;
    temp.w = 256;
    temp.h = 1;
    StoreImage(&temp, (unsigned long *)buf);
    DrawSync(0);
    unsigned short *buf2 = buf;
    int i = 0;
    do {
        unsigned short val = *buf2;
        if (val != 0) {
            *buf2 = val | 0x8000;
        }
        i++;
        buf2++;
    } while (i < 256);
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
 * Address:   0x8005C3B8
 * Load8BitBMP_2(char *, char **, int *, int *, unsigned short *)
 *
 * @param pData  Complete in-memory BMP file.
 * @param data  Receives the allocated, top-down pixel buffer.
 * @param ww  Receives the four-byte-aligned image width.
 * @param hh  Receives the image height.
 * @param clut  Receives the uploaded palette's CLUT identifier.
 * @return 1 after the palette and pixel data have been decoded.
 */
int Load8BitBMP_2(
    char *pData, char **data, int *ww, int *hh, unsigned short *clut) {
    unsigned short colorTab[Bmp8PaletteSize];
    int clutx;
    int cluty;
    int w;
    int h;
    int colors;
    int transparent_color;
    char *pColor;
    RECT r;
    int pad;
    char *in;
    char *out;

    const unsigned short *header = (const unsigned short *)pData;
    *data = 0;
    w = header[Bmp8WidthWord];
    colors = header[Bmp8ColorCountWord];
    h = header[Bmp8HeightWord];
    if (colors == 0) {
        colors = Bmp8PaletteSize;
    }
    pColor = pData + Bmp8PaletteOffset;
    int i = 0;
    transparent_color = 0;
    if (colors != 0) {
        unsigned short opaqueBlack = 0x8000;
        unsigned short *pal = colorTab;
        do {
            unsigned short r = pColor[0];
            unsigned short g = pColor[1];
            unsigned short b = pColor[2];
            if (r >= 248) {
                if (g == 0) {
                    if (b >= 248) {
                        transparent_color = i;
                        *pal = 0;
                        goto next;
                    }
                }
            }
            r = r >> 3;
            g = g >> 3;
            b = b >> 3;
            if (r == 0) {
                if (g == 0) {
                    if (b == 0) {
                        *pal = opaqueBlack;
                        goto next;
                    }
                }
            }
            *pal = b + ((r << 10) + (g << 5));
        next:
            pColor += Bmp8PaletteEntryBytes;
            i++;
            pal++;
        } while (i < colors);
    }
    clutx = Pal256X;
    int slot = GetFree256Slot();
    cluty = Pal256Y + slot;
    r.w = Bmp8PaletteSize;
    r.h = 1;
    r.x = clutx;
    r.y = cluty;
    LoadImage(&r, (unsigned long *)colorTab);
    DrawSync(0);

    int t = w;
    if (w < 0) {
        t = w + 3;
    }
    pad = t >> 2;
    pad = w - (pad << 2);
    if (pad > 0) {
        pad = 4 - pad;
    }
    w = w + pad;

    // Allocate pixel buffer and copy rows (BMP is bottom-up)
    int rowBytes = w * h;
    *data = (char *)Mem_New(rowBytes, 1, 1);
    in = pData + (colors * Bmp8PaletteEntryBytes + Bmp8PaletteOffset);
    out = *data + (h - 1) * w;
    int j = 0;
    if (h != 0) {
        do {
            for (int i = 0; i < w - pad; i++) {
                *out++ = *in++;
            }
            for (int i = 0; i < pad; i++) {
                *out++ = transparent_color;
                in++;
            }
            j++;
            out -= w * 2;
        } while (j < h);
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
 * Address:   0x8005C610
 * Load8BitBMP_(char *, char **, int *, int *, unsigned short *)
 *
 * @param file  BMP filename to open.
 * @param data  Receives the allocated decoded pixel buffer.
 * @param ww  Receives the four-byte-aligned image width.
 * @param hh  Receives the image height.
 * @param clut  Receives the uploaded palette's CLUT identifier.
 * @return 1 on success, or 0 if the file cannot be opened or buffered.
 */
int Load8BitBMP_(
    char *file, char **data, int *ww, int *hh, unsigned short *clut) {
    int size = FileIO_Open(file);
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
 *
 * Address:   0x8005C6DC
 * Image::Image(void)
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
 *
 * Address:   0x8005C718
 * SlicedImage2::SlicedImage2(void)
 */
SlicedImage2::SlicedImage2() {
    InMemory = 0;
    Packed = 0;
    SliceTab = 0;
}

/**
 * Construct a sliced image and copy the given pixel data into its slices.
 *
 * Address:   0x8005C758
 * SlicedImage2::SlicedImage2(void *, int, int, int, int, unsigned char, unsigned short)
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
    void *pData, int width, int height,
    int slice_width, int slice_height, unsigned char bpp,
    unsigned short clut) {
    InMemory = 0;
    Packed = 0;
    SliceTab = 0;
    newSlicedImage2(
        pData, width, height, slice_width, slice_height, bpp, clut);
}

/**
 * Destroy a sliced image: release its VRAM rectangles, copied pixels and slice
 * table.
 *
 * Address:   0x8005C810
 * SlicedImage2::~SlicedImage2()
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
 * Address:   0x8005C8A0
 * SlicedImage2::newSlicedImage2(void *, int, int, int, int, unsigned char, unsigned short)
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
    void *pData, int width, int height,
    int slice_width, int slice_height, unsigned char bpp,
    unsigned short clut) {
    W = width;
    H = height;
    SliceW = slice_width;
    SliceH = slice_height;
    Clut = clut;
    if (bpp == 4) goto shift2;
    BppShift = ((bpp ^ 8) < 1u);
    goto shiftDone;
shift2:
    BppShift = 2;
shiftDone:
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
 * Address:   0x8005C948
 * SlicedImage2::setData(void *)
 *
 * @param data  Source pixel words, W words per row.
 */
void SlicedImage2::setData(void *data) {
    int remX;
    int remY;
    unsigned short *line_start;
    int j;
    unsigned short *in;
    int i;

    remX = this->W % this->SliceW;
    if (remX == 0) {
        remX = this->SliceW;
    }
    remY = this->H % this->SliceH;
    if (remY == 0) {
        remY = this->SliceH;
    }

    if (!this->InMemory) {
        int sliceCountX = (this->W + this->SliceW - 1) / this->SliceW;
        int sliceCountY = (this->H + this->SliceH - 1) / this->SliceH;
        this->SliceCountX = sliceCountX;
        this->SliceCountY = sliceCountY;
        int gridW = (short)sliceCountX;
        int sliceTableStride = (short)sliceCountY * sizeof(Slice);
        this->SliceTab = (Slice *)Mem_New(
            gridW * sliceTableStride, 1, 1);
    }

    line_start = (unsigned short *)data;
    for (j = 0; j < this->SliceCountY - 1; j++) {
        unsigned short *in = line_start;
        int i;
        for (i = 0; i < this->SliceCountX - 1; i++) {
            unsigned short *src = in;
            int index = j * this->SliceCountX + i;
            int sliceh = this->SliceH;
            int sourceW = this->W;
            const bool needsAllocation = !this->InMemory;
            Slice *slice = imageSliceAt(this, index);
            int slicew = this->SliceW;
            IMAGE_COPY_SLICE_PIXELS(
                slice, src, slicew, sliceh, sourceW, needsAllocation);
            slice->w = slicew;
            slice->h = sliceh;
            in += this->SliceW;
        }

        {
            unsigned short *src = in;
            int index = j * this->SliceCountX + i;
            int sliceh = this->SliceH;
            int sourceW = this->W;
            const bool needsAllocation = !this->InMemory;
            Slice *slice = imageSliceAt(this, index);
            IMAGE_COPY_SLICE_PIXELS(
                slice, src, remX, sliceh, sourceW, needsAllocation);
            slice->w = remX;
            slice->h = sliceh;
        }

        line_start += this->W * this->SliceH;
    }

    in = line_start;
    for (i = 0; i < this->SliceCountX - 1; i++) {
        unsigned short *src = in;
        int index = j * this->SliceCountX + i;
        int sourceW = this->W;
        const bool needsAllocation = !this->InMemory;
        Slice *slice = imageSliceAt(this, index);
        int slicew = this->SliceW;
        IMAGE_COPY_SLICE_PIXELS(
            slice, src, slicew, remY, sourceW, needsAllocation);
        slice->w = slicew;
        slice->h = remY;
        in += this->SliceW;
    }

    {
        unsigned short *src = in;
        int index = j * this->SliceCountX + i;
        int sourceW = this->W;
        const bool needsAllocation = !this->InMemory;
        Slice *slice = imageSliceAt(this, index);
        IMAGE_COPY_SLICE_PIXELS(
            slice, src, remX, remY, sourceW, needsAllocation);
        slice->w = remX;
        slice->h = remY;
    }

    this->InMemory = 1;
    if (this->Packed != 0) {
        this->repack();
    }
}

/**
 * Free every slice's pixel buffer and mark the image as not in memory.
 *
 * Address:   0x8005CE7C
 * SlicedImage2::removeFromMemory(void)
 */
void SlicedImage2::removeFromMemory() {
    if (SliceCountX * SliceCountY > 0) {
        int i = 0;
        do {
            Mem_Delete(SliceTab[i].data);
            i++;
        } while (i < SliceCountX * SliceCountY);
    }
    InMemory = 0;
}

/**
 * Allocate a VRAM rectangle for each slice, record its position, mark the
 * image packed, and upload the pixels.
 *
 * Pack_NoBottom and Pack_NoRight are set while the rectangles are allocated
 * and restored afterwards.
 *
 * Address:   0x8005CF08
 * SlicedImage2::pack(void)
 */
void SlicedImage2::pack() {
    int totalTiles = SliceCountX * SliceCountY;
    int temp1 = Pack_NoBottom;
    int temp2 = Pack_NoRight;
    Pack_NoBottom = 1;
    Pack_NoRight = 1;
    if (totalTiles > 0) {
        int i = 0;
        do {
            int tileW = SliceTab[i].w;
            int tileH = SliceTab[i].h;
            int shift = BppShift;
            int packW = 16 >> shift;
            int shiftedW = tileW << shift;
            int x, y;
            Pack_Pack(
                0, shiftedW, tileH, &x, &y, packW, 0, 0);
            SliceTab[i].x = x;
            SliceTab[i].y = y;
            i++;
        } while (i < SliceCountX * SliceCountY);
    }
    Pack_NoBottom = temp1;
    Pack_NoRight = temp2;
    Packed = 1;
    repack();
}

/**
 * Upload every slice's pixel data to its VRAM rectangle.
 *
 * Address:   0x8005D030
 * SlicedImage2::repack(void)
 */
void SlicedImage2::repack() {
    int j = 0;
    if (SliceCountY > 0) {
        do {
            int i = 0;
            short colLimit = SliceCountX;
            // Holds the column count, then the slice-table address.
            int tilePtr = (unsigned short)SliceCountX;
            if (colLimit > 0) {
                do {
                    int index = j * (short)tilePtr + i;
                    tilePtr = (int)SliceTab;
                    Slice *slice =
                        (Slice *)(index * sizeof(Slice) + tilePtr);
                    RECT r;
                    r.w = slice->w;
                    r.h = slice->h;
                    r.x = slice->x;
                    unsigned short tileY = slice->y;
                    i++;
                    r.y = tileY;
                    LoadImage(
                        &r, (unsigned long *)slice->data);
                    DrawSync(0);
                    tilePtr = (unsigned short)SliceCountX;
                } while (i < SliceCountX);
            }
            j++;
        } while (j < SliceCountY);
    }
}

/**
 * Release every slice's VRAM rectangle and mark the image as not packed.
 *
 * Address:   0x8005D114
 * SlicedImage2::unpack(void)
 */
void SlicedImage2::unpack() {
    if (SliceCountX * SliceCountY > 0) {
        int i = 0;
        do {
            Pack_Unpack(
                SliceTab[i].x, SliceTab[i].y);
            i++;
        } while (i < SliceCountX * SliceCountY);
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
 * Address:   0x8005D1A4
 * SlicedImage2::draw(int, int, int)
 *
 * @param x  Screen X of the image's justification point.
 * @param y  Screen Y of the image's justification point.
 * @param drawFirst Nonzero to add the quads at entry 0xfff of the main
 *                  ordering table; zero to use the panel ordering table.
 */
void SlicedImage2::draw(int x, int y, int drawFirst) {
    POLY_FT4 *apoly;
    unsigned int *pOT;
    int just_x;
    int just_y;
    int dx;
    int dy;
    int index;
    int yt;

    if (Packed == 0) {
        return;
    }

    if (drawFirst != 0) {
        pOT = pDoubleBuffer->OrderingTable + 0xfff;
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

    if ((unsigned short)(SliceCountY - 1) >= 15) {
        printf("weird SliceCountY\n");
        if ((unsigned short)(SliceCountY - 1) >= 15) {
            printf("weird SliceCountY\n");
        }
    }
    if ((unsigned int)BppShift >= 3) {
        printf("weird BppShift %d\n", BppShift);
    }

    for (int j = 0; j < SliceCountY; j++) {
        int xt = x - just_x;
        int i = 0;
        if (SliceCountX > 0) {
            do {
                if (SliceW < SliceTab[index].w) {
                    printf("weird slice width\n");
                }
                if (SliceTab[index].h > SliceH) {
                    printf("weird slice height\n");
                }
                if ((unsigned short)(SliceTab[index].x - 512) >= 512) {
                    printf("weird slice x loc\n");
                }
                if ((unsigned short)SliceTab[index].y >= 512) {
                    printf("weird slice y loc\n");
                }

                apoly = (POLY_FT4 *)pPoly;
                pPoly = (unsigned int *)(apoly + 1);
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
                setUV0(
                    apoly,
                    (SliceTab[index].x & 0x3f) << BppShift,
                    SliceTab[index].y);
                apoly->u1 = (SliceTab[index].w + (SliceTab[index].x & 0x3f)) << BppShift;
                apoly->v1 = SliceTab[index].y;
                apoly->u2 = (SliceTab[index].x & 0x3f) << BppShift;
                {
                    Slice *slice = imageSliceAt(this, index);
                    unsigned char sliceY = slice->y;
                    unsigned char sliceH = slice->h;
                    apoly->v2 = sliceH + sliceY;
                }
                apoly->u3 = (SliceTab[index].w + (SliceTab[index].x & 0x3f)) << BppShift;
                {
                    Slice *slice = imageSliceAt(this, index);
                    unsigned char sliceY = slice->y;
                    unsigned char sliceH = slice->h;
                    apoly->v3 = sliceH + sliceY;
                }
                setRGB0(apoly, R, G, B);
                setSemiTrans(apoly, Transparent != 0);
                setShadeTex(apoly, Shaded == 0);

                xt += dx;
                apoly->tpage =
                    (((2 - BppShift) & 3) << 7) |
                    ((TransType & 3) << 5) |
                    (((short)(SliceTab[index].y & 0x100)) >> 4) |
                    ((SliceTab[index].x & 0x3ff) >> 6) |
                    ((SliceTab[index].y & 0x200) << 2);
                apoly->clut = Clut;
                addPrim(pOT, apoly);

                index++;
                i++;
            } while (i < SliceCountX);
        }
        yt += dy;
    }
}

/**
 * Loads an 8-bit BMP file, slices it, optionally packs it, and sets
 * the semi-transparency bit on the nonzero entries of its CLUT.
 *
 * Address:   0x8005D764
 * Sprite2::Sprite2(char *, int, int, int)
 *
 * @param filename  8-bit BMP file to load.
 * @param pack Nonzero to upload the constructed slices to VRAM immediately.
 * @param slice_w Maximum width of one VRAM slice.
 * @param slice_h Maximum height of one VRAM slice.
 */
Sprite2::Sprite2(
    char *filename, int pack, int slice_w, int slice_h) {
    unsigned short clut;
    char *pixel_data_buf;
    int w;
    int h;
    Load8BitBMP_(filename, &pixel_data_buf, &w, &h, &clut);
    newSlicedImage2(
        pixel_data_buf, w, h, slice_w, slice_h, 8, clut);
    Mem_Delete(pixel_data_buf);
    if (pack != 0) {
        this->pack();
    }
    int slot = Get256SlotNumber(clut);
    int palY = Pal256Y;
    int palX = Pal256X;
    MakeTransparentClut2(palX, palY + slot);
}

/**
 * Decodes an 8-bit BMP held in memory, slices it, optionally packs it, and
 * sets the semi-transparency bit on the nonzero entries of its CLUT.
 *
 * Address:   0x8005D850
 * Sprite2::Sprite2(unsigned char *, int, int, int)
 *
 * @param buffer  In-memory BMP file.
 * @param pack Nonzero to upload the constructed slices to VRAM immediately.
 * @param slice_w Maximum width of one VRAM slice.
 * @param slice_h Maximum height of one VRAM slice.
 */
Sprite2::Sprite2(
    unsigned char *buffer, int pack, int slice_w, int slice_h) {
    unsigned short clut;
    char *pixel_data_buf;
    int w;
    int h;
    Load8BitBMP_2((char *)buffer, &pixel_data_buf, &w, &h, &clut);
    newSlicedImage2(
        pixel_data_buf, w, h, slice_w, slice_h, 8, clut);
    Mem_Delete(pixel_data_buf);
    if (pack != 0) {
        this->pack();
    }
    int slot = Get256SlotNumber(clut);
    int palY = Pal256Y;
    int palX = Pal256X;
    MakeTransparentClut2(palX, palY + slot);
}

/**
 * Destroy a sprite, freeing its 256-colour palette slot when BppShift is 1,
 * then destroying the SlicedImage2 base.
 *
 * Address:   0x8005D93C
 * Sprite2::~Sprite2()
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
 * Address:   0x8005D9AC
 * Sprite2::setData(void *)
 *
 * @param data  In-memory BMP file.
 */
void Sprite2::setData(void *data) {
    char *pixel_data_buf;
    unsigned short clut;
    int w;
    int h;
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
 * Address:   0x8005DA24
 * SlicedImage2::screenWidth(void)
 *
 * @return Scaled screen width in pixels.
 */
int SlicedImage2::screenWidth() {
    return ((W << BppShift) * Scale) >> 12;
}

/**
 * Return the image's height on screen at its current scale.
 *
 * Address:   0x8005DA44
 * SlicedImage2::screenHeight(void)
 *
 * @return Scaled screen height in pixels.
 */
int SlicedImage2::screenHeight() {
    return (H * Scale) >> 12;
}

/**
 * Build a rotatable sprite from an 8-bit BMP file, with aspect correction
 * selected (AspectType 1).
 *
 * Address:   0x8005DA60
 * RotateSprite::RotateSprite(char *, int, int, int)
 *
 * @param filename  8-bit BMP file to load.
 * @param pack Nonzero to upload the constructed slices to VRAM immediately.
 * @param slice_w Maximum width of one VRAM slice.
 * @param slice_h Maximum height of one VRAM slice.
 */
RotateSprite::RotateSprite(
    char *filename, int pack, int slice_w, int slice_h)
    : Sprite2(filename, pack, slice_w, slice_h) {
    AspectType = 1;
}

/**
 * Draw the sprite's slices as quads rotated about its justification point.
 *
 * Does nothing unless the image is packed. The quads go to the panel ordering
 * table; with AspectType 1 their screen Y offsets are scaled by 5/8.
 *
 * Address:   0x8005DAA4
 * RotateSprite::draw(int, int, int)
 *
 * @param x  Screen X of the sprite's justification point.
 * @param y  Screen Y of the sprite's justification point.
 * @param rot  Twelve-bit rotation-table angle; values wrap every 4096 units.
 */
void RotateSprite::draw(int x, int y, int rot) {
    POLY_FT4 *apoly;
    unsigned int *pOT;
    int dux[2];
    int duy[2];
    int dvx[2];
    int dvy[2];
    int aspect;
    int just_ux;
    int just_uy;
    int just_vx;
    int just_vy;
    int just_u;
    int just_v;
    int xbig1;
    int ybig1;
    int slice_type_y;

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
        int i = 0;
        do {
            dux[i] = IMAGE_COS(rot);
            duy[i] = (-IMAGE_SIN(rot) * aspect) >> 12;
            dvx[i] = IMAGE_SIN(rot);
            dvy[i] = (IMAGE_COS(rot) * aspect) >> 12;
            dux[i] = (dux[i] * Scale) >> 12;
            duy[i] = (duy[i] * Scale) >> 12;
            dvx[i] = (dvx[i] * Scale) >> 12;
            dvy[i] = (dvy[i] * Scale) >> 12;
            i++;
        } while (i < 2);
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
        int j;
        int entry;
        int rowLimit;
        int colLimit;
        unsigned short sliceCount;
        // Signed and unsigned views of the same 16-bit slice count.
        union {
            short signedCount;
            unsigned short unsignedCount;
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
                int xbig2;
                int ybig2;
                int slice_type_x;
                if (j == (short)sliceCount - 1) {
                    slice_type_y = 1;
                }

                {
                    int i;
                    xbig2 = xbig1;
                    ybig2 = ybig1;
                    slice_type_x = 0;
                    i = 0;
                    // sliceCount holds the column count here and the row
                    // count after each row.
                    sliceCount = SliceCountX;
                    if ((short)sliceCount > 0) {
                        do {
                            if (i == (short)sliceCount - 1) {
                                slice_type_x = 1;
                            }

                            apoly = (POLY_FT4 *)pPoly;
                            pPoly = (unsigned int *)(apoly + 1);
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
