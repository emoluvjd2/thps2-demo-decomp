#ifndef PACK_H
#define PACK_H

#include "TYPES.h"

/** One rectangle in the VRAM pack allocator's free or occupied list. */
typedef struct TSPack {
    u16 X;
    u16 Y;
    u16 W;
    u16 H;
    struct TSPack *pNext;
    char Type;
    u8 no_bottom;
    u8 bpp;
    u8 aligned;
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
extern s32 Pack_NoBottom;

/** Suppress allocations that touch the right edge of the VRAM pack area. */
extern s32 Pack_NoRight;

/** Total heap bytes currently charged to VRAM pack-list entries. */
extern s32 TotalPackUsage;

void Pack_Init640x480(void);
SPack *Pack_Pack(s32 Type, s32 WW, s32 H, s32 *X, s32 *Y, s32 BPP,
                 s32 Aligned, u32 checksum);
void Pack_Unpack(s16 X, s16 Y);
void Pack_DefragmentFully(void);

#endif // PACK_H
