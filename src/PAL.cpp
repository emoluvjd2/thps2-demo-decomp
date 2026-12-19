// PAL.cpp -- Palette allocator: 16- and 256-colour CLUT slots in VRAM,
// palette records and transparency handling.
// Object: PAL.CPP, text 0x8004B6EC-0x8004BF04

#include "TYPES.h"

// Palette coordinates, usage counter and editor transparency flag.
#include "PAL256.h"
#include "TOTALPALETTEUSAGE.h"
#include "TRANSPARENTPALFOREDITOR.h"

#include "PAL.h"
#include "MEM.h"
#include "PACK.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

bool TransparentPalForEditor = false;
int TotalPaletteUsage = 0;
tag_S_Pal *pPaletteList = 0;
int Pal16X = 0;
int Pal16Y = 0;
int Pal256X = 0;
int Pal256Y = 0;

static Uint8 Free16Slots[Palette16SlotCount];
static Uint8 Free256Slots[Palette256SlotCount];
Uint8 HasTrans16[Palette16SlotCount] = {};
Uint8 HasTrans256[Palette256SlotCount] = {};

// Functions

/**
 * Initialize the PS1 palette VRAM system
 * Sets up VRAM regions for 256-color and 16-color palettes, initializes
 * availability tracking arrays, and clears the palette linked list.
 * VRAM layout:
 *   256-color palettes: 256 pixels wide × 75 rows = 75 palette slots
 *   16-color palettes:  16 pixels wide × 256 rows = 256 palette slots
 *   Each palette row is one CLUT (Color Look-Up Table) entry in VRAM
 * Slot 0 of each type is reserved as the default palette:
 *   Index 0 = black (0,0,0) = transparent
 *   All other indices = gray (128,128,128) = placeholder
 * After initialization, the availability arrays track which VRAM rows
 * are free for loading new palette data.
 *
 * Address:   0x8004B6EC
 * void Pal_Init(void)
 */
void Pal_Init(void) {
    int i;
    RECT rec;

    // Clear palette linked list
    pPaletteList = 0;

    // Allocate VRAM rectangle for 256-color palettes (256 wide × 75 tall)
    Pack_Pack(
        -1, Palette256ColourCount, Palette256SlotCount,
        &Pal256X, &Pal256Y, Palette16ColourCount, 0, 0);

    // Allocate VRAM rectangle for 16-color palettes (16 wide × 256 tall)
    Pack_Pack(
        -1, Palette16ColourCount, Palette16SlotCount,
        &Pal16X, &Pal16Y, Palette16ColourCount, 0, 0);

    // Mark all 256 16-color palette slots as available
    i = 0;
    do {
        Free16Slots[i] = 1;
        i = i + 1;
    } while (i < Palette16SlotCount);

    // Reserve slot 0 of 256-color palettes, mark rest as available
    Free256Slots[0] = 0;
    i = 1;
    do {
        Free256Slots[i] = 1;
        i = i + 1;
    } while (i < Palette256SlotCount);

    // Clear default 256-color palette (slot 0) in VRAM
    Free256Slots[0] = 0;
    rec.x = Pal256X;
    rec.w = Palette256ColourCount;
    rec.y = Pal256Y;
    rec.h = 1;
    ClearImage(&rec, 0, 0, 0);
    DrawSync(0);

    // Remaining pixels (indices 1-255) = gray placeholder
    rec.x = rec.x + 1;
    rec.w = rec.w - 1;
    ClearImage(&rec, 128, 128, 128);
    DrawSync(0);

    // Clear default 16-color palette (slot 0) in VRAM
    Free16Slots[0] = 0;
    rec.x = Pal16X;
    rec.y = Pal16Y;
    rec.w = Palette16ColourCount;
    rec.h = 1;
    ClearImage(&rec, 0, 0, 0);
    DrawSync(0);

    // Remaining pixels (indices 1-15) = gray placeholder
    rec.x = rec.x + 1;
    rec.w = rec.w - 1;
    ClearImage(&rec, 128, 128, 128);
    DrawSync(0);
}

/**
 * Allocate and insert a palette record at the head of pPaletteList.
 * Initializes its checksum, usage, and residency fields and accounts for the
 * allocator's four-byte per-allocation overhead.
 *
 * Address:   0x8004B898
 * tag_S_Pal *NewPaletteEntry(unsigned int)
 *
 * @param checksum  Checksum identifying the palette.
 * @return Newly allocated palette record.
 */
tag_S_Pal *NewPaletteEntry(Uint32 checksum) {
    tag_S_Pal *pNew;
    int totalUsage;
    tag_S_Pal *listHead;

    pNew = (tag_S_Pal *)Mem_New(sizeof(tag_S_Pal), 0, 1);
    totalUsage = TotalPaletteUsage;
    listHead = pPaletteList;
    pNew->pPrevious = 0;
    pPaletteList = pNew;
    TotalPaletteUsage =
        totalUsage + sizeof(tag_S_Pal) + PaletteAllocationOverhead;
    pNew->pNext = listHead;
    if (listHead != 0) {
        listHead->pPrevious = pNew;
    }
    pNew->Checksum = checksum;
    pNew->InVRAM = 0;
    pNew->Usage = 0;
    return pNew;
}

/**
 * Remove a palette entry from pPaletteList.
 * Doubly-linked list unlink: updates next's prev and prev's next to skip
 * around this entry. If entry is the list head, replaces head with next.
 * Frees memory and updates TotalPaletteUsage for the record and allocator
 * overhead.
 *
 * Address:   0x8004B900
 * void RemovePaletteEntry(tag_S_Pal *)
 *
 * @param pEntry  Palette record to unlink and free.
 */
void RemovePaletteEntry(tag_S_Pal *pEntry) {
    // Unlink: update next's prev pointer
    if (pEntry->pNext != 0) {
        pEntry->pNext->pPrevious = pEntry->pPrevious;
    }
    // Unlink: update prev's next pointer
    if (pEntry->pPrevious != 0) {
        pEntry->pPrevious->pNext = pEntry->pNext;
    }
    // If we were the head, replace with our next
    if (pEntry == pPaletteList) {
        pPaletteList = pEntry->pNext;
    }
    Mem_Delete(pEntry);
    TotalPaletteUsage =
        TotalPaletteUsage - sizeof(tag_S_Pal) - PaletteAllocationOverhead;
}

/**
 * Search the palette list for a matching checksum.
 *
 * Address:   0x8004B974
 * tag_S_Pal *Pal_FindPaletteEntry(unsigned int)
 *
 * @param checksum  Checksum of the palette to find.
 * @return Matching palette record, or null when absent.
 */
tag_S_Pal *Pal_FindPaletteEntry(Uint32 checksum) {
    tag_S_Pal *pSearch;

    for (pSearch = pPaletteList;
         pSearch != 0 && pSearch->Checksum != checksum;
         pSearch = pSearch->pNext) {
    }
    return pSearch;
}

/**
 * Garbage-collect unreferenced palette entries
 * Walks the entire palette linked list. For each entry with Usage == 0:
 *   - If flags bit 0 (16-color): marks Free16Slots[slot] = 1
 *   - If flags bit 1 (256-color): marks Free256Slots[slot] = 1
 *   - Removes the palette entry from the list
 * Uses a save-next-before-remove pattern since RemovePaletteEntry frees memory.
 *
 * Address:   0x8004B9AC
 * void Pal_RemoveUnusedPalettes(void)
 */
void Pal_RemoveUnusedPalettes(void) {
    tag_S_Pal *pPal;
    tag_S_Pal *pNext;

    pPal = pPaletteList;
    while (pPal != 0) {
        pNext = pPal->pNext;
        if (pPal->Usage == 0) {
            // Free 16-color VRAM slot
            if ((pPal->flags & PaletteFlag16Colour) != 0) {
                Free16Slots[pPal->slot] = 1;
            }
            // Free 256-color VRAM slot
            if ((pPal->flags & PaletteFlag256Colour) != 0) {
                Free256Slots[pPal->slot] = 1;
            }
            RemovePaletteEntry(pPal);
        }
        pPal = pNext;
    }
}

/**
 * Find a free 16-color palette VRAM slot
 * Scans Free16Slots[0..255] for the first available slot (value != 0).
 * Marks the found slot as used (0) and returns its index.
 * If no slot is free, returns 256 (past end) — caller must handle.
 *
 * Address:   0x8004BA68
 * int GetFree16Slot(void)
 *
 * @return Index of the reserved slot, or 256 when none was free.
 */
int GetFree16Slot(void) {
    int i;

    i = 0;
    if (Free16Slots[i] == 0) {
        do {
            i++;
        } while (i < Palette16SlotCount && Free16Slots[i] == 0);
    }
    Free16Slots[i] = 0;
    return i;
}


/**
 * Free a 16-color palette slot by its CLUT value.
 * Iterates all 256 16-color palette slots, calling GetClut to compute each
 * slot's CLUT value. When the matching slot is found, marks it as available
 * (Free16Slots[i] = 1).
 *
 * Address:   0x8004BAB8
 * void Free16Slot(unsigned short)
 *
 * @param clut  Palette CLUT (color lookup table) address.
 */
void Free16Slot(unsigned short clut) {
    int i;

    for (i = 0; i < Palette16SlotCount; i++) {
        if (GetClut(Pal16X, Pal16Y + i) == clut) {
            break;
        }
    }
    Free16Slots[i] = 1;
}


/**
 * Find a free 256-color palette VRAM slot
 * Scans Free256Slots[0..74] for the first available slot (value != 0).
 * Marks the found slot as used (0) and returns its index.
 *
 * Address:   0x8004BB1C
 * int GetFree256Slot(void)
 *
 * @return Index of the reserved slot, or 75 when none was free.
 */
int GetFree256Slot(void) {
    int i;

    i = 0;
    if (Free256Slots[i] == 0) {
        do {
            i++;
        } while (i < Palette256SlotCount && Free256Slots[i] == 0);
    }
    Free256Slots[i] = 0;
    return i;
}


/**
 * Free a 256-color palette slot by its CLUT value.
 * Iterates all 75 256-color palette slots, calling GetClut to compute each
 * slot's CLUT value. When the matching slot is found, marks it as available
 * (Free256Slots[i] = 1).
 *
 * Address:   0x8004BB6C
 * void Free256Slot(unsigned short)
 *
 * @param clut  Palette CLUT (color lookup table) address.
 */
void Free256Slot(unsigned short clut) {
    int i;

    for (i = 0; i < Palette256SlotCount; i++) {
        if (GetClut(Pal256X, Pal256Y + i) == clut) {
            break;
        }
    }
    Free256Slots[i] = 1;
}


/**
 * Look up a 256-color palette slot by CLUT value
 * Iterates all 75 256-color palette slots, calling GetClut to compute each
 * slot's CLUT value. Returns the slot index when a match is found, or 75
 * if no match exists.
 *
 * Address:   0x8004BBD0
 * int Get256SlotNumber(unsigned short)
 *
 * @param clut  Palette CLUT (color lookup table) address.
 * @return Index of the slot with that CLUT, or 75 when none matches.
 */
int Get256SlotNumber(unsigned short clut) {
    int i;

    for (i = 0; i < Palette256SlotCount; i++) {
        if (GetClut(Pal256X, Pal256Y + i) == clut) {
            break;
        }
    }
    return i;
}


/**
 * Load palette data into VRAM while detecting and remapping transparency.
 *
 * The first magenta (0x7C1F) colour becomes transparent black.  Before it,
 * only black colours get the semi-transparency bit (every colour when
 * TransparentPalForEditor is set); after it, every non-magenta colour does,
 * and a palette with no magenta gets the bit on all colours.  With
 * Remap, the transparent colour is swapped into entry zero and its old index
 * is kept in RemapIndex.  The colours go to a free 16- or 256-colour slot.
 *
 * Address:   0x8004BC24
 * tag_S_Pal *Pal_LoadPalette(unsigned int, unsigned int *, unsigned char, int)
 *
 * @param checksum  Asset checksum for the new palette record.
 * @param pData  Packed ABGR1555 palette colours.
 * @param flags  PaletteFlag16Colour for a 16-colour palette; otherwise the
 *               palette has 256 colours.
 * @param Remap  Whether to move the transparent colour to entry zero.
 * @return Newly allocated and resident palette record.
 */
tag_S_Pal *Pal_LoadPalette(
    unsigned int checksum, unsigned int *pData, unsigned char flags, int Remap) {
    tag_S_Pal *pNew;
    int transparent_encountered;
    Uint16 *pEntry;
    RECT rec;
    int entries;
    int transparent_index;

    pNew = NewPaletteEntry(checksum);
    transparent_encountered = 0;
    pEntry = (Uint16 *)pData;
    entries = Palette256ColourCount;
    pNew->flags = flags;
    rec.h = 1;

    if (flags & PaletteFlag16Colour) {
        entries = Palette16ColourCount;
    }

    {
        int i;
        transparent_index = 0;
        i = 0;
        if (entries != 0) {
            do {
                if ((*pEntry & 0x7FFF) == 0x7c1f) {
                    // Transparent key color (magenta)
                    if (transparent_encountered == 0) {
                        *pEntry = 0;
                        transparent_index = i;
                        transparent_encountered = 1;
                    }
                } else {
                    if (transparent_encountered != 0) goto store_color;
                    if ((*pEntry & 0xFFFF) == 0) goto store_color;
                    if (TransparentPalForEditor != 0) {
                        store_color:
                        *pEntry = *pEntry | 0x8000;
                    }
                }
                i = i + 1;
                pEntry = pEntry + 1;
            } while (i < entries);
        }
    }

    // Swap transparent color to index 0
    if (Remap != 0 && transparent_encountered != 0) {
        Uint16 tmp;
        tmp = *pData;
        Uint16 transColor = *PAL_COLOUR_AT_INDEX(pData, transparent_index);
        *PAL_COLOUR_AT_INDEX(pData, transparent_index) = tmp;
        *(Uint16 *)pData = transColor;
        pNew->RemapIndex = transparent_index;
    } else {
        pNew->RemapIndex = 0;
    }

    // If no transparent found, set STP bit on all colors
    if (transparent_encountered == 0) {
        pEntry = (Uint16 *)pData;
        for (int i = 0; i < entries; i++) {
            *pEntry = *pEntry | 0x8000;
            pEntry = pEntry + 1;
        }
    }

    if (entries == Palette16ColourCount) {
        pNew->slot = GetFree16Slot();
        rec.x = Pal16X;
        rec.y = (short)(Pal16Y + pNew->slot);
        pNew->Clut = (Uint16)(((Pal16Y + pNew->slot) << 6) | ((Pal16X >> 4) & 0x3F));
        if (transparent_encountered != 0) {
            HasTrans16[pNew->slot] = 1;
        } else {
            HasTrans16[pNew->slot] = 0;
        }
    } else {
        pNew->slot = GetFree256Slot();
        rec.x = Pal256X;
        rec.y = (short)(Pal256Y + pNew->slot);
        pNew->Clut = (Uint16)(((Pal256Y + pNew->slot) << 6) | ((Pal256X >> 4) & 0x3F));
        if (transparent_encountered != 0) {
            HasTrans256[pNew->slot] = 1;
        } else {
            HasTrans256[pNew->slot] = 0;
        }
    }

    rec.w = entries;
    LoadImage(&rec, (unsigned long *)pData);
    pNew->InVRAM = 1;
    return pNew;
}


/**
 * Copy palette data from VRAM to memory
 * Reads a palette's VRAM region into a memory buffer via StoreImage.
 * Builds a RECT on the stack based on the palette type:
 *   16-color (flags bit 0 set):  w=16,  VRAM coords from Pal16 globals
 *   256-color (flags bit 0 clear): w=256, VRAM coords from Pal256 globals
 * Y coordinate = base Y + slot; height is always 1 row.
 *
 * Address:   0x8004BE84
 * void Pal_CopyToMemory(tag_S_Pal *, void *)
 *
 * @param p_pal  Palette record identifying the VRAM slot.
 * @param p_buffer  Destination buffer for palette colours.
 */
void Pal_CopyToMemory(tag_S_Pal *p_pal, void *p_buffer) {
    RECT rc;

    if (p_pal->flags & PaletteFlag16Colour) {
        // 16-color palette
        rc.x = Pal16X;
        rc.w = Palette16ColourCount;
        rc.h = 1;
        rc.y = (short)(Pal16Y + p_pal->slot);
    } else {
        // 256-color palette
        rc.x = Pal256X;
        rc.w = Palette256ColourCount;
        rc.h = 1;
        rc.y = (short)(Pal256Y + p_pal->slot);
    }
    StoreImage(&rc, (unsigned long *)p_buffer);
}

/**
 * Upload palette data from RAM to VRAM; the reverse of Pal_CopyToMemory.
 * Checks flags bit 0 to determine 16-color vs 256-color palette,
 * then calls the appropriate PSY-Q LoadClut function with VRAM coordinates
 * derived from the palette slot index.
 * For 16-color (bit 0 set): LoadClut2(data, Pal16X, Pal16Y + slot)
 * For 256-color (bit 0 clear): LoadClut(data, Pal256X, Pal256Y + slot)
 *
 * Address:   0x8004BF04
 * void Pal_StoreFromMemory(tag_S_Pal *, void *)
 *
 * @param p_pal  Palette record identifying the VRAM slot.
 * @param p_buffer  Source buffer containing palette colours.
 */
void Pal_StoreFromMemory(tag_S_Pal *p_pal, void *p_buffer) {
    if (p_pal->flags & PaletteFlag16Colour) {
        /* 16-color palette */
        LoadClut2((unsigned long *)p_buffer,
                  Pal16X, Pal16Y + p_pal->slot);
    } else {
        /* 256-color palette */
        LoadClut((unsigned long *)p_buffer,
                 Pal256X, Pal256Y + p_pal->slot);
    }
}
