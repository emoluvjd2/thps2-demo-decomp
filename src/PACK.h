#ifndef PACK_H
#define PACK_H

#include "TYPES.h"

/**
 * Width of a texture page in words of 16 bits, and the number of its lines,
 * which is also the most pixels across that a texture can have.
 */
enum { PageWidth = 64, PageSize = 256 };

/** A free or occupied rectangle of video memory, in words of 16 bits. */
typedef struct TSPack {
    Uint16 X;
    Uint16 Y;
    Uint16 W;
    Uint16 H;
    TSPack *pNext;
    /** What the rectangle was asked for. Nothing reads these four. */
    char Type;
    Uint8 no_bottom;
    Uint8 bpp;
    Uint8 aligned;
} SPack;

/** Pack the space to the right of a display 512 pixels wide. */
void Pack_Init(void);

/** Size of the display the packer was set up for. */
enum EPackInitType {
    PACK512x240 = 0,
    PACK640x480 = 1,
};

/** Keep new rectangles away from the bottom edge of their texture page. */
extern Sint32 Pack_NoBottom;

/** Keep new rectangles away from the right edge of their texture page. */
extern Sint32 Pack_NoRight;

/** Heap bytes the packer's rectangles use. */
extern Sint32 TotalPackUsage;

/** Pack the space to the right of a display 640 pixels wide. */
void Pack_Init640x480(void);

/** Type of Pack_Pack: whether a rectangle may cross the edge of a texture page. */
enum { PackInPage = 0, PackAcrossPages = -1 };

/** Aligned of Pack_Pack: where in video memory a rectangle may be. */
enum {
    PackAnywhere = 0,
    /** At a multiple of its own size, cut out of a larger rectangle if necessary. */
    PackAligned = 2,
    /** The same, or nowhere. */
    PackAlignedOnly = -1
};

/** Find room for a texture and return its rectangle, or null. */
SPack *Pack_Pack(Sint32 Type, Sint32 WW, Sint32 H, Sint32 *X, Sint32 *Y, Sint32 BPP,
                 Sint32 Aligned, Uint32 checksum);

/** Free the rectangle at a place. */
void Pack_Unpack(Sint16 X, Sint16 Y);

/** Join the free space into rectangles as large as possible. */
void Pack_DefragmentFully(void);

#endif // PACK_H
