#ifndef PAL_INC_H
#define PAL_INC_H

/** One linked palette allocation record. */
struct tag_S_Pal {
    unsigned short Clut;
    unsigned char slot;
    unsigned char flags;
    unsigned short Usage;
    unsigned char InVRAM;
    unsigned char RemapIndex;
    unsigned int Checksum;
    struct tag_S_Pal *pNext;
    struct tag_S_Pal *pPrevious;
};

/** Head of the linked list of allocated palettes. */
extern tag_S_Pal *pPaletteList;

/** X coordinate of the shared 16-colour palette allocation area. */
extern int Pal16X; // 0x800DA37C

/** Y coordinate of the shared 16-colour palette allocation area. */
extern int Pal16Y; // 0x800DA380

/** Initialize the palette allocator and its VRAM slot tables. */
void Pal_Init(void);

/** Find a palette allocation record by its asset checksum. */
tag_S_Pal *Pal_FindPaletteEntry(unsigned int checksum);

/** Releases palette entries whose usage count reached zero. */
void Pal_RemoveUnusedPalettes(void);

/** Reserve and return the first available 16-colour palette slot. */
int GetFree16Slot(void);

/** Release a 16-colour palette slot identified by its CLUT value. */
void Free16Slot(unsigned short clut);

/** Reserve and return the first available 256-colour palette slot index. */
int GetFree256Slot(void);

/** Release a 256-colour palette slot identified by its CLUT value. */
void Free256Slot(unsigned short clut);

/** Return the 256-colour palette slot index corresponding to a CLUT value. */
int Get256SlotNumber(unsigned short clut);

/** Load one palette into VRAM and return its allocation record. */
tag_S_Pal *Pal_LoadPalette(
    unsigned int checksum, unsigned int *pData,
    unsigned char flags, int Remap);

/** Copy one palette's VRAM contents into caller-owned memory. */
void Pal_CopyToMemory(tag_S_Pal *palette, void *buffer);

/** Upload caller-owned palette data into an existing VRAM allocation. */
void Pal_StoreFromMemory(tag_S_Pal *palette, void *buffer);

/** Palette capacities, record flags, and allocator accounting constants. */
enum PaletteConstants {
    Palette16SlotCount = 256,
    Palette256SlotCount = 75,
    Palette16ColourCount = 16,
    Palette256ColourCount = 256,
    PaletteAllocationOverhead = 4,
    PaletteFlag16Colour = 1,
    PaletteFlag256Colour = 2
};

/** Address of colour `index` in a palette's 16-bit colour array. */
#define PAL_COLOUR_AT_INDEX(data, index) \
    ((unsigned short *)((int)(index) * sizeof(unsigned short) + (int)(data)))

#endif // PAL_INC_H
