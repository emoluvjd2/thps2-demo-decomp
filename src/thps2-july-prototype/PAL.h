#ifndef PAL_INC_H
#define PAL_INC_H

#include "TYPES.h"

/** Heap bytes the palette records use, with the allocator's word for each. */
extern Sint32 TotalPaletteUsage;

typedef struct tag_S_Pal S_Pal;

/** One linked palette allocation record. */
struct tag_S_Pal
{
    Uint16 Clut;
    Uint8 slot;
    Uint8 flags;
    Uint16 Usage;
    Uint8 InVRAM;
    Uint8 RemapIndex;
    Uint32 Checksum;
    tag_S_Pal *pNext;
    tag_S_Pal *pPrevious;
};

/** Head of the linked list of allocated palettes. */
extern S_Pal *pPaletteList;

/** X coordinate of the shared 16-color palette allocation area. */
extern Sint32 Pal16X;

/** Y coordinate of the shared 16-color palette allocation area. */
extern Sint32 Pal16Y;

/** Reserve room in video memory for a number of 16- and 256-color palettes. */
void Pal_Init(Sint32 slots16, Sint32 slots256);

/** Give that room back. */
void Pal_Cleanup(void);

/** Find a palette allocation record by its asset checksum. */
S_Pal *Pal_FindPaletteEntry(Uint32 checksum);

/** Releases palette entries whose usage count reached zero. */
void Pal_RemoveUnusedPalettes(void);

/** Reserve and return the first available 16-color palette slot. */
Sint32 GetFree16Slot(void);

/** Release a 16-color palette slot identified by its CLUT value. */
void Free16Slot(Uint16 clut);

/** Reserve and return the first available 256-color palette slot index. */
Sint32 GetFree256Slot(void);

/** Release a 256-color palette slot identified by its CLUT value. */
void Free256Slot(Uint16 clut);

/** Return the 16-color palette slot index corresponding to a CLUT value. */
Sint32 Get16SlotNumber(Uint16 clut);

/** Return the 256-color palette slot index corresponding to a CLUT value. */
Sint32 Get256SlotNumber(Uint16 clut);

/** Load one palette into VRAM and return its allocation record. */
S_Pal *Pal_LoadPalette(Uint32 checksum, Uint32 *pData, Uint8 flags, Sint32 Remap);

/** Copy one palette's VRAM contents into caller-owned memory. */
void Pal_CopyToMemory(S_Pal *p_pal, void *p_buffer);

/** Upload caller-owned palette data into an existing VRAM allocation. */
void Pal_StoreFromMemory(S_Pal *p_pal, void *p_buffer);

/** Print how many palettes of each size are in use. */
void Pal_PrintUsage(void);

/** Palettes of each size that there is room for, and the colors in one. */
enum PaletteConstants {
    Palette16SlotCount = 256,
    Palette256SlotCount = 256,
    /** Room for 256-color palettes, except in the skater selection. */
    Default256Slots = 80,
    Palette16ColorCount = 16,
    Palette256ColorCount = 256
};

/** Flags of a palette: its size. */
enum { PALETTE_16_ENTRY = 1, PALETTE_256_ENTRY = 2 };

/** Words of a palette in a model file: its checksum, then two colors in each word. */
enum { Palette16Words = 1 + Palette16ColorCount * sizeof(Uint16) / sizeof(Uint32), Palette256Words = 1 + Palette256ColorCount * sizeof(Uint16) / sizeof(Uint32) };

/** The colors of a palette: five bits each for red, green and blue, and a bit above them. */
enum {
    /** One of the three, when it stands in the lowest bits. */
    PaletteComponentMask = 0x1F,
    /** Bits that a color of 0-255 has more in each of the three. */
    PaletteComponentShift = 3,
    PaletteRGBMask = 0x7FFF,
    PaletteSemiTransparent = 0x8000,
    /** Black that is drawn; a color of 0 is not. */
    PaletteOpaqueBlack = PaletteSemiTransparent
};

/** Magenta stands for the color that is not drawn. */
enum { TRANSPARENTCOLOUR = 0x7C1F };

#endif // PAL_INC_H
