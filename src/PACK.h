#ifndef PACK_H
#define PACK_H

#include "TYPES.h"

/** One rectangle in the VRAM pack allocator's free or occupied list. */
typedef struct TSPack {
    Uint16 X;
    Uint16 Y;
    Uint16 W;
    Uint16 H;
    struct TSPack *pNext;
    char Type;
    Uint8 no_bottom;
    Uint8 bpp;
    Uint8 aligned;
} SPack;

/** Initialize the standard 512-by-240 VRAM pack layout. */
void Pack_Init(void);

/** VRAM layout selected by the pack allocator initialization routines. */
enum EPackInitType {
    PACK512x240 = 0,
    PACK640x480 = 1,
};

/* Packer state, defined by PACK.cpp. */

/** Suppress allocations that touch the bottom edge of the VRAM pack area. */
extern Sint32 Pack_NoBottom;

/** Suppress allocations that touch the right edge of the VRAM pack area. */
extern Sint32 Pack_NoRight;

/** Total heap bytes currently charged to VRAM pack-list entries. */
extern Sint32 TotalPackUsage;

void Pack_Init640x480(void);
SPack *Pack_Pack(Sint32 Type, Sint32 WW, Sint32 H, Sint32 *X, Sint32 *Y, Sint32 BPP,
                 Sint32 Aligned, Uint32 checksum);
void Pack_Unpack(Sint16 X, Sint16 Y);
void Pack_DefragmentFully(void);

#endif // PACK_H
