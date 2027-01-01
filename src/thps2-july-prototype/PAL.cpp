// PAL.cpp -- Palette allocator: 16- and 256-color CLUT slots in VRAM,
// palette records and transparency handling.

#include "TYPES.h"

#include "PAL256.h"
#include "TRANSPARENTPALFOREDITOR.h"

#include "PAL.h"
#include "MEM.h"
#include "PACK.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>

/** Number of slots for 16-color palettes. */
static Sint32 PAL_16_MAX = Palette16SlotCount;
/** Number of slots for 256-color palettes. */
static Sint32 PAL_256_MAX = Default256Slots;
/** X of the two palette areas in video memory. */
Sint32 Pal16X = 0;
Sint32 Pal256X = 0;

/** Give every color the semi-transparency bit; the park editor sets this. */
bool TransparentPalForEditor = false;

/** Heap bytes the palette records use. */
Sint32 TotalPaletteUsage = 0;

/** The newest palette record; each points to the one made before it. */
S_Pal *pPaletteList = 0;

/** Y of the two palette areas. */
Sint32 Pal16Y = 0;
Sint32 Pal256Y = 0;

/** Whether each palette slot is free. */
static Uint8 Free16Slots[Palette16SlotCount];
static Uint8 Free256Slots[Palette256SlotCount];

/** Whether the palette in each slot has a transparent color; the model drawing reads this. */
Uint8 HasTrans16[Palette16SlotCount] = {};
Uint8 HasTrans256[Palette256SlotCount] = {};

/**
 * Reserve room in video memory for the palettes, mark every slot free and
 * empty the list of palettes.
 *
 * A slot is one row of an area 16 or 256 pixels wide. The first slot of each
 * area stays reserved for a default palette: color 0 is black, which is
 * transparent, and all others are gray.
 *
 * @param slots16  Number of slots for 16-color palettes.
 * @param slots256  Number of slots for 256-color palettes.
 */
void Pal_Init(Sint32 slots16, Sint32 slots256)
{
    RECT rec;

    PAL_16_MAX = slots16;
    PAL_256_MAX = slots256;

    pPaletteList = 0;

    // Colors in video memory have 16 bits.
    Pack_Pack(PackAcrossPages, Palette256ColorCount, PAL_256_MAX, &Pal256X, &Pal256Y, 16, PackAnywhere, 0);
    Pack_Pack(PackAcrossPages, Palette16ColorCount, PAL_16_MAX, &Pal16X, &Pal16Y, 16, PackAnywhere, 0);

    for (Sint32 i = 0; i < Palette16SlotCount; i++)
    {
        Free16Slots[i] = 1;
    }

    Free256Slots[0] = 0;
    for (Sint32 i = 1; i < Palette256SlotCount; i++)
    {
        Free256Slots[i] = 1;
    }

    // Fill the default 256-color palette: black, then gray.
    Free256Slots[0] = 0;
    rec.x = Pal256X;
    rec.w = Palette256ColorCount;
    rec.y = Pal256Y;
    rec.h = 1;
    ClearImage(&rec, 0, 0, 0);
    DrawSync(0);

    rec.x = rec.x + 1;
    rec.w = rec.w - 1;
    ClearImage(&rec, 128, 128, 128);
    DrawSync(0);

    // Reserve and fill the default 16-color palette.
    Free16Slots[0] = 0;
    rec.x = Pal16X;
    rec.y = Pal16Y;
    rec.w = Palette16ColorCount;
    rec.h = 1;
    ClearImage(&rec, 0, 0, 0);
    DrawSync(0);

    rec.x = rec.x + 1;
    rec.w = rec.w - 1;
    ClearImage(&rec, 128, 128, 128);
    DrawSync(0);
}

/**
 * Give the palettes' place in video memory back to the packer.
 */
void Pal_Cleanup(void)
{
    Pack_Unpack(Pal256X, Pal256Y);
    Pack_Unpack(Pal16X, Pal16Y);
    Pal256X = 0;
    Pal16X = 0;
    Pack_DefragmentFully();
}

/**
 * Allocate and insert a palette record at the head of pPaletteList.
 * Initializes its checksum, usage, and residency fields and accounts for the
 * allocator's four-byte per-allocation overhead.
 *
 * @param checksum  Checksum identifying the palette.
 * @return Newly allocated palette record.
 */
S_Pal *NewPaletteEntry(Uint32 checksum)
{
    S_Pal *pNew;

    pNew = (S_Pal *)Mem_New(sizeof(S_Pal), SMALLHEAP, 1);
    TotalPaletteUsage += sizeof(S_Pal) + MemAllocationOverhead;
    pNew->pNext = pPaletteList;
    pNew->pPrevious = 0;
    pPaletteList = pNew;
    if (pNew->pNext != 0)
    {
        pNew->pNext->pPrevious = pNew;
    }
    pNew->Checksum = checksum;
    pNew->InVRAM = 0;
    pNew->Usage = 0;
    return pNew;
}

/**
 * Remove a palette entry from pPaletteList.
 * Its neighbors in the list are linked to each other, its memory is freed and
 * TotalPaletteUsage goes down by as much as the record took.
 *
 * @param pEntry  Palette record to unlink and free.
 */
void RemovePaletteEntry(S_Pal *pEntry)
{
    if (pEntry->pNext != 0)
    {
        pEntry->pNext->pPrevious = pEntry->pPrevious;
    }
    if (pEntry->pPrevious != 0)
    {
        pEntry->pPrevious->pNext = pEntry->pNext;
    }
    if (pEntry == pPaletteList)
    {
        pPaletteList = pEntry->pNext;
    }
    Mem_Delete(pEntry);
    TotalPaletteUsage -= sizeof(S_Pal) + MemAllocationOverhead;
}

/**
 * Search the palette list for a matching checksum.
 *
 * @param checksum  Checksum of the palette to find.
 * @return Matching palette record, or null when absent.
 */
S_Pal *Pal_FindPaletteEntry(Uint32 checksum)
{
    S_Pal *pSearch;

    for (pSearch = pPaletteList; pSearch != 0 && pSearch->Checksum != checksum; pSearch = pSearch->pNext)
    {
    }
    return pSearch;
}

/**
 * Remove every palette that nothing uses any more and free its slot.
 */
void Pal_RemoveUnusedPalettes(void)
{
    S_Pal *pPal;

    pPal = pPaletteList;
    while (pPal != 0)
    {
        S_Pal *pNext = pPal->pNext;
        if (pPal->Usage == 0)
        {
            if ((pPal->flags & PALETTE_16_ENTRY) != 0)
            {
                Free16Slots[pPal->slot] = 1;
            }
            if ((pPal->flags & PALETTE_256_ENTRY) != 0)
            {
                Free256Slots[pPal->slot] = 1;
            }
            RemovePaletteEntry(pPal);
        }
        pPal = pNext;
    }
}

/**
 * Reserve the first free slot for a 16-color palette. When none is free the game
 * writes behind the last slot, a mistake of the original.
 *
 * @return Index of the reserved slot, or the number of slots when none was free.
 */
Sint32 GetFree16Slot(void)
{
    Sint32 i;

    i = 0;
    while (i < PAL_16_MAX && Free16Slots[i] == 0)
    {
        i++;
    }
    Free16Slots[i] = 0;
    return i;
}

/**
 * Free the slot of a 16-color palette.
 *
 * @param clut  Place of the palette in video memory, as drawing primitives hold it.
 */
void Free16Slot(Uint16 clut)
{
    Sint32 i;

    for (i = 0; i < PAL_16_MAX; i++)
    {
        if (GetClut(Pal16X, Pal16Y + i) == clut)
        {
            break;
        }
    }
    Free16Slots[i] = 1;
}

/**
 * Reserve the first free slot for a 256-color palette. When none is free the game
 * marks the one after the last, a mistake of the original.
 *
 * @return Index of the reserved slot, or the number of slots when none was free.
 */
Sint32 GetFree256Slot(void)
{
    Sint32 i;

    i = 0;
    while (i < PAL_256_MAX && Free256Slots[i] == 0)
    {
        i++;
    }
    Free256Slots[i] = 0;
    return i;
}

/**
 * Free the slot of a 256-color palette.
 *
 * @param clut  Place of the palette in video memory, as drawing primitives hold it.
 */
void Free256Slot(Uint16 clut)
{
    Sint32 i;

    for (i = 0; i < PAL_256_MAX; i++)
    {
        if (GetClut(Pal256X, Pal256Y + i) == clut)
        {
            break;
        }
    }
    Free256Slots[i] = 1;
}

/**
 * Find the slot of a 256-color palette.
 *
 * @param clut  Place of the palette in video memory, as drawing primitives hold it.
 * @return Index of the slot there, or the number of slots when none matches.
 */
Sint32 Get256SlotNumber(Uint16 clut)
{
    Sint32 i;

    for (i = 0; i < PAL_256_MAX; i++)
    {
        if (GetClut(Pal256X, Pal256Y + i) == clut)
        {
            break;
        }
    }
    return i;
}

/**
 * Find the slot of a 16-color palette.
 *
 * @param clut  Place of the palette in video memory, as drawing primitives hold it.
 * @return Index of the slot there, or the number of slots when none matches.
 */
Sint32 Get16SlotNumber(Uint16 clut)
{
    Sint32 i;

    for (i = 0; i < PAL_16_MAX; i++)
    {
        if (GetClut(Pal16X, Pal16Y + i) == clut)
        {
            break;
        }
    }
    return i;
}

/**
 * Load palette data into VRAM while detecting and remapping transparency.
 *
 * Every magenta color becomes transparent black.  Before the first,
 * only black colors get the semi-transparency bit (every color when
 * TransparentPalForEditor is set); after it, every non-magenta color does,
 * and a palette with no magenta gets the bit on all colors.  With
 * Remap, the transparent color is swapped into entry zero and its old index
 * is kept in RemapIndex.  The colors go to a free 16- or 256-color slot.
 *
 * @param checksum  Asset checksum for the new palette record.
 * @param pData  The colors, two in each word. They are changed in place.
 * @param flags  PALETTE_16_ENTRY for a 16-color palette; otherwise the
 *               palette has 256 colors.
 * @param Remap  Whether to move the transparent color to entry zero.
 * @return Newly allocated and resident palette record.
 */
S_Pal *Pal_LoadPalette(Uint32 checksum, Uint32 *pData, Uint8 flags, Sint32 Remap)
{
    Uint16 *pColors = (Uint16 *)pData;
    S_Pal *pNew;
    Sint32 transparent_encountered;
    Uint16 *pEntry;
    RECT rec;
    Sint32 entries;
    Sint32 transparent_index;

    pNew = NewPaletteEntry(checksum);
    transparent_encountered = 0;
    pEntry = pColors;
    entries = Palette256ColorCount;
    pNew->flags = flags;
    rec.h = 1;

    if (flags & PALETTE_16_ENTRY)
    {
        entries = Palette16ColorCount;
    }

    transparent_index = 0;
    for (Sint32 i = 0; i < entries; i++, pEntry++)
    {
        if ((*pEntry & PaletteRGBMask) == TRANSPARENTCOLOUR)
        {
            if (transparent_encountered == 0)
            {
                transparent_index = i;
                transparent_encountered = 1;
            }
            *pEntry = 0;
        }
        else if (transparent_encountered != 0 || *pEntry == 0 || TransparentPalForEditor)
        {
            *pEntry |= PaletteSemiTransparent;
        }
    }

    // Exchange the transparent color with the first one.
    if (Remap != 0 && transparent_encountered != 0)
    {
        Uint16 first = pColors[0];
        Uint16 transparent = pColors[transparent_index];

        pColors[transparent_index] = first;
        pColors[0] = transparent;
        pNew->RemapIndex = transparent_index;
    }
    else
    {
        pNew->RemapIndex = 0;
    }

    // Without a transparent color all colors get the semi-transparency bit.
    if (transparent_encountered == 0)
    {
        pEntry = pColors;
        for (Sint32 i = 0; i < entries; i++)
        {
            *pEntry++ |= PaletteSemiTransparent;
        }
    }

    if (entries == Palette16ColorCount)
    {
        pNew->slot = GetFree16Slot();
        rec.x = Pal16X;
        rec.y = Pal16Y + pNew->slot;
        pNew->Clut = getClut(Pal16X, Pal16Y + pNew->slot);
        if (transparent_encountered != 0)
        {
            HasTrans16[pNew->slot] = 1;
        }
        else
        {
            HasTrans16[pNew->slot] = 0;
        }
    }
    else
    {
        pNew->slot = GetFree256Slot();
        rec.x = Pal256X;
        rec.y = Pal256Y + pNew->slot;
        pNew->Clut = getClut(Pal256X, Pal256Y + pNew->slot);
        if (transparent_encountered != 0)
        {
            HasTrans256[pNew->slot] = 1;
        }
        else
        {
            HasTrans256[pNew->slot] = 0;
        }
    }

    rec.w = entries;
    LoadImage(&rec, (unsigned long *)pData);
    pNew->InVRAM = 1;
    return pNew;
}

/**
 * Copy the colors of a palette from video memory to a buffer.
 *
 * @param p_pal  Palette to read.
 * @param p_buffer  Destination buffer for palette colors.
 */
void Pal_CopyToMemory(S_Pal *p_pal, void *p_buffer)
{
    RECT rc;

    if (p_pal->flags & PALETTE_16_ENTRY)
    {
        rc.x = Pal16X;
        rc.w = Palette16ColorCount;
        rc.h = 1;
        rc.y = Pal16Y + p_pal->slot;
    }
    else
    {
        rc.x = Pal256X;
        rc.w = Palette256ColorCount;
        rc.h = 1;
        rc.y = Pal256Y + p_pal->slot;
    }
    StoreImage(&rc, (unsigned long *)p_buffer);
}

/**
 * Write the colors of a palette from a buffer to its slot in video memory.
 *
 * @param p_pal  Palette to write.
 * @param p_buffer  Source buffer containing palette colors.
 */
void Pal_StoreFromMemory(S_Pal *p_pal, void *p_buffer)
{
    if (p_pal->flags & PALETTE_16_ENTRY)
    {
        LoadClut2((unsigned long *)p_buffer, Pal16X, Pal16Y + p_pal->slot);
    }
    else
    {
        LoadClut((unsigned long *)p_buffer, Pal256X, Pal256Y + p_pal->slot);
    }
}

/**
 * Print how many palettes of each size are in use. A best guess: nothing calls it,
 * and only its texts are left.
 */
void Pal_PrintUsage(void)
{
    Sint32 used = 0;
    for (Sint32 i = 0; i < PAL_256_MAX; i++)
    {
        if (!Free256Slots[i]) used++;
    }
    printf("8-bit palettes used: %d out of %d\n", used, PAL_256_MAX);

    used = 0;
    for (Sint32 i = 0; i < PAL_16_MAX; i++)
    {
        if (!Free16Slots[i]) used++;
    }
    printf("4-bit palettes used: %d out of %d\n", used, PAL_16_MAX);
}
