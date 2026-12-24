#ifndef PAL_INC_H
#define PAL_INC_H

#include "TYPES.h"

/** Palette records, including one allocator word per record. */
extern Sint32 TotalPaletteUsage;

typedef struct tag_S_Pal S_Pal;

/** One linked palette allocation record. */
struct tag_S_Pal {
    Uint16 Clut;
    Uint8 slot;
    Uint8 flags;
    Uint16 Usage;
    Uint8 InVRAM;
    Uint8 RemapIndex;
    Uint32 Checksum;
    struct tag_S_Pal *pNext;
    struct tag_S_Pal *pPrevious;
};

/** Head of the linked list of allocated palettes. */
extern S_Pal *pPaletteList;

/** X coordinate of the shared 16-colour palette allocation area. */
extern Sint32 Pal16X;

/** Y coordinate of the shared 16-colour palette allocation area. */
extern Sint32 Pal16Y;

/** Initialize the palette allocator and its VRAM slot tables. */
void Pal_Init(void);

/** Find a palette allocation record by its asset checksum. */
S_Pal *Pal_FindPaletteEntry(Uint32 checksum);

/** Releases palette entries whose usage count reached zero. */
void Pal_RemoveUnusedPalettes(void);

/** Reserve and return the first available 16-colour palette slot. */
Sint32 GetFree16Slot(void);

/** Release a 16-colour palette slot identified by its CLUT value. */
void Free16Slot(Uint16 clut);

/** Reserve and return the first available 256-colour palette slot index. */
Sint32 GetFree256Slot(void);

/** Release a 256-colour palette slot identified by its CLUT value. */
void Free256Slot(Uint16 clut);

/** Return the 256-colour palette slot index corresponding to a CLUT value. */
Sint32 Get256SlotNumber(Uint16 clut);

/** Load one palette into VRAM and return its allocation record. */
S_Pal *Pal_LoadPalette(
    Uint32 checksum, Uint32 *pData,
    Uint8 flags, Sint32 Remap);

/** Copy one palette's VRAM contents into caller-owned memory. */
void Pal_CopyToMemory(S_Pal *palette, void *buffer);

/** Upload caller-owned palette data into an existing VRAM allocation. */
void Pal_StoreFromMemory(S_Pal *palette, void *buffer);

/** Palette capacities and record flags. */
enum PaletteConstants {
    Palette16SlotCount = 256,
    Palette256SlotCount = 75,
    Palette16ColourCount = 16,
    Palette256ColourCount = 256,
    PaletteFlag16Colour = 1,
    PaletteFlag256Colour = 2
};

/** Address of colour `index` in a palette's 16-bit colour array. */
#define PAL_COLOUR_AT_INDEX(data, index) \
    ((Uint16 *)((Sint32)(index) * sizeof(Uint16) + (Sint32)(data)))

#endif // PAL_INC_H
