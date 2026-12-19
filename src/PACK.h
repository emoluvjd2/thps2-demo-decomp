#ifndef PACK_H
#define PACK_H

struct TSPack;

/** Initialize the standard 512-by-240 VRAM pack layout. */
void Pack_Init(void);

/** VRAM layout selected by the pack allocator initialization routines. */
enum EPackInitType {
    PACK512x240 = 0,
    PACK640x480 = 1,
};

/* Packer state, defined by PACK.cpp. */

/** Suppress allocations that touch the bottom edge of the VRAM pack area. */
extern int Pack_NoBottom;

/** Suppress allocations that touch the right edge of the VRAM pack area. */
extern int Pack_NoRight;

/** Total heap bytes currently charged to VRAM pack-list entries. */
extern int TotalPackUsage;

void Pack_Init640x480(void);
TSPack *Pack_Pack(int Type, int WW, int H, int *X, int *Y, int BPP,
                  int Aligned, unsigned int checksum);
void Pack_Unpack(short X, short Y);
void Pack_DefragmentFully(void);

/** One rectangle in the VRAM pack allocator's free or occupied list. */
struct TSPack {
    unsigned short X;
    unsigned short Y;
    unsigned short W;
    unsigned short H;
    struct TSPack *pNext;
    char Type;
    unsigned char no_bottom;
    unsigned char bpp;
    unsigned char aligned;
};

#endif // PACK_H
