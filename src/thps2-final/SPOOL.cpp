// SPOOL.cpp -- PSX region loading: the spool queue, region slots, texture
// hash table, texture and palette upload, animation packets and environment
// regions.

#include "TYPES.h"
#include "FILEIO.h"
#include "globals.h"
#include "SPOOL.h"
#include "M3DZONE.h"
#include "M3DINIT.h"
#include "PACK.h"
#include "PHYSICS.h"
#include "PSXREGION.h"
#include "GPUCODES.h"
#include "PSXFILE.h"
#include <STDDEF.H>
#include <STDIO.H>
#include <LIBGTE.H>
#include "SMODEL.h"
#include "M3DFACE.h"
#include "TEXTURE.h"
#include "SPOOLANIM.h"
#include "MEM.h"
#include "PAL.h"
#include "UTILS.h"
#include "STRLIB.h"
#include <LIBGPU.H>
#include "MAIN.h"
#include "RFRONT.h"
#include "CAREER.h"
#include "STATS.h"
#include "PLAYERS.h"
#include "CUSTOMSKATER.h"
#include "CBRUCE.h"

#include "SPOOLQUEUE.h"
#include "ENVREGIONS.h"
#include "ENVIROLIST.h"
#include "SPOOLSTATE.h"
#include "DEFAULTANIMATIONS.h"
#include "SPOOLENV.h"

/** The files that wait to be loaded: a circular queue from SpoolPos to FreePos. */
SQueue SpoolQ[QUEUESIZE] = {};
/** The PSX files in memory. An empty name marks a free slot. */
SPSXRegion PSXRegion[PSXRegionCapacity] = {};

/** Lists in the hash table of the textures, and the bits of a checksum that choose one. */
enum { TEXTUREHASHTABSIZE = 512, TEXTUREHASHTABMASK = TEXTUREHASHTABSIZE - 1 };
/** Texture entries by the low bits of their checksums, each bucket a linked list. */
Texture *TextureChecksumHashTable[TEXTUREHASHTABSIZE] = {};

/** Nothing uses this table. */
Uint32 *Memories[PSXRegionCapacity] = {};

/** Regions of the two parts of the level, or NoRegion. */
Sint32 EnvRegions[2] = {NoRegion, NoRegion};
/** Texture wibble packet of the file that is processed, or null. */
static Uint32 *pCurrentTexWibPacket = 0;
/** Texture wibble packet of each part of the level. */
Uint32 *pTexWibPacket[2] = {};
/** First item of the level. */
Item *EnviroList = 0;
/** Part of the level that the next file replaces when both are in use. */
Sint32 OtherEnvIndex = 0;
/** Entry of SpoolQ that is loaded now. */
Sint32 SpoolPos = 0;
/** Entry of SpoolQ that takes the next request. */
static Sint32 FreePos = 0;
/** Newest animation packet of all loaded files. */
SAnimPacket *AnimPackets = 0;
/** Added to the texture and palette checksums of the file that is processed. */
Sint32 GChecksumOffset = 0;
/** Whether the smooth cheat may change the palettes of the file that is processed. */
Sint32 GAllowSmoothCheat = 0;
/** Bytes that all texture entries take, with what the allocator adds to each. */
Sint32 TotalTextureUsage = 0;

/** Position of NextTexture: the bucket and the entry it returns next. */
static Sint32 HashIndex;
static Texture *pCurrentTex;

Texture *NewTextureEntry(Uint32 checksum);
void RemoveTextureEntry(Texture *pEntry);
void GotoStartOfTextureList(void);
Texture *NextTexture(void);
void AttachNewEnviro(Sint32 region);
void Spool_LoadTexturesToVRAM(Sint32 Region, Sint32 defrag);
void DetachOldEnviro(Uint8 index);
void PreProcessAnimPacket(Uint32 *pPSX, Uint32 *pPacket);
void LoadNameExt(char *Name, char *Ext);

/**
 * Reset the spool system at startup or on a level change.
 *
 * Marks all 20 spool queue entries unoccupied, resets the names, flags and
 * data pointers of the 20 PSX region slots (an empty Filename marks a free
 * slot; WhichHeap returns to the big heap), empties the 512-bucket texture checksum
 * hash table, and resets the queue positions, animation packet list, and
 * environment regions.
 */
void Spool_Init(void)
{
    Sint32 i;

    for (i = 0; i < QUEUESIZE; i++)
        SpoolQ[i].Occupied = 0;

    SpoolPos = 0;
    FreePos = 0;
    for (i = 0; i < PSXRegionCapacity; i++)
    {
        PSXRegion[i].Filename[0] = 0;
        PSXRegion[i].Protected = 0;
        PSXRegion[i].Usable = RegionEmpty;
        PSXRegion[i].ppModels = 0;
        PSXRegion[i].pPSX = 0;
        PSXRegion[i].pAnimFile = 0;
        PSXRegion[i].pHierarchy = 0;
        PSXRegion[i].pColourPulseData = 0;
        PSXRegion[i].pTexWibData = 0;
        PSXRegion[i].pHooks = 0;
        PSXRegion[i].TexturesInRAM = 0;
        PSXRegion[i].KeepTexturesInRAM = 0;
        PSXRegion[i].WhichHeap = BIGHEAP;
        PSXRegion[i].Shift = 0;
        PSXRegion[i].Build = OrdinaryBuild;
    }

    for (i = 0; i < TEXTUREHASHTABSIZE; i++)
        TextureChecksumHashTable[i] = 0;

    AnimPackets = 0;
    EnvRegions[0] = NoRegion;
    EnvRegions[1] = NoRegion;
    EnviroList = 0;
    OtherEnvIndex = 0;
}

/**
 * Find an unused PSX region slot: the first of the 20 slots whose Filename is
 * empty.
 *
 * @return The free slot index (0-19), or NoRegion when every slot is in use.
 */
Sint32 Spool_FreeRegion(void)
{
    Sint32 freeregion = NoRegion;

    for (Sint32 i = 0; i < PSXRegionCapacity; i++)
    {
        if (PSXRegion[i].Filename[0] == 0)
        {
            freeregion = i;
            break;
        }
    }

    return freeregion;
}

/**
 * Look up a model by checksum in a PSX region's model checksum table.
 *
 * @param Checksum  Model checksum to find.
 * @param Region  PSX region index.
 * @return Index of the model. Nothing is returned for a model that is missing.
 */
Uint32 Spool_GetModel(Uint32 Checksum, Sint32 Region)
{
    Uint32 NumModels = PSXFile_ModelCount(PSXRegion[Region].ppModels);
    Uint32 *pChecksums = PSXRegion[Region].pModelChecksums;

    for (Uint32 i = 0; i < NumModels; i++, pChecksums++)
    {
        if (*pChecksums == Checksum) return i;
    }
}

/**
 * Find the first environment item whose model has the given checksum.
 *
 * Walks EnviroList, looking up a region's model checksum table only when the
 * item's region differs from the previous item's.
 *
 * @param Checksum  Model checksum to find.
 * @return The matching environment item, or null when no item uses the model.
 */
Item *Spool_FindEnviroItem(Uint32 Checksum)
{
    Item *pItem = EnviroList;
    Sint32 Region = NoRegion;
    Uint32 *pChecksums;

    while (pItem != 0)
    {
        if (pItem->Region != Region)
        {
            Region = pItem->Region;
            pChecksums = PSXRegion[Region].pModelChecksums;
        }

        if (pChecksums[pItem->Model] == Checksum)
        {
            return pItem;
        }

        pItem = pItem->NextItem;
    }

    return 0;
}

/**
 * Return the mesh checksum of an item's model.
 *
 * @param pItem  Item of any loaded region.
 */
Uint32 Spool_GetModelChecksum(Item *pItem)
{
    return PSXRegion[pItem->Region].pModelChecksums[pItem->Model];
}

/**
 * Allocate a texture entry and link it at the head of its hash bucket.
 *
 * TotalTextureUsage grows by the entry size plus 4 bytes of Mem_New overhead.
 *
 * @param checksum  Texture checksum.
 * @return The new entry, with zero usage and not yet in VRAM.
 */
Texture *NewTextureEntry(Uint32 checksum)
{
    Texture *pNew = (Texture *)Mem_New(sizeof(Texture), SMALLHEAP, 1);
    TotalTextureUsage += sizeof(Texture) + MemAllocationOverhead;

    Uint32 Lower = checksum & TEXTUREHASHTABMASK;
    pNew->pNext = TextureChecksumHashTable[Lower];
    pNew->pPrevious = 0;
    TextureChecksumHashTable[Lower] = pNew;
    if (pNew->pNext) pNew->pNext->pPrevious = pNew;

    pNew->Checksum = checksum;
    pNew->InVRAM = 0;
    pNew->Usage = 0;
    return pNew;
}

/**
 * Unlink a texture entry from its doubly-linked hash bucket, free it, and
 * subtract its size plus allocator overhead from TotalTextureUsage.
 *
 * @param pEntry  Entry to remove.
 */
void RemoveTextureEntry(Texture *pEntry)
{
    Uint32 Lower;

    if (pEntry->pNext != 0)
    {
        pEntry->pNext->pPrevious = pEntry->pPrevious;
    }
    if (pEntry->pPrevious != 0)
    {
        pEntry->pPrevious->pNext = pEntry->pNext;
    }
    Lower = pEntry->Checksum & TEXTUREHASHTABMASK;
    if (pEntry == TextureChecksumHashTable[Lower])
    {
        TextureChecksumHashTable[Lower] = pEntry->pNext;
    }
    Mem_Delete(pEntry);
    TotalTextureUsage -= sizeof(Texture) + MemAllocationOverhead;
}

/**
 * Find a texture entry by its checksum.
 *
 * @param checksum  Texture checksum.
 * @return The matching entry, or null when none exists.
 */
Texture *Spool_FindTextureEntry(Uint32 checksum)
{
    Texture *pSearch;

    for (pSearch = TextureChecksumHashTable[checksum & TEXTUREHASHTABMASK]; pSearch != 0 && pSearch->Checksum != checksum; pSearch = pSearch->pNext)
    {
    }
    return pSearch;
}

/**
 * Reset the texture iterator to the first entry of hash bucket 0.
 *
 * Used with NextTexture to visit every texture entry across all 512 buckets.
 */
void GotoStartOfTextureList(void)
{
    pCurrentTex = TextureChecksumHashTable[0];
    HashIndex = 0;
}

/**
 * Return the texture iterator's current entry and advance it.
 *
 * When the current bucket's chain is exhausted, the iterator moves on to the
 * next bucket that holds a texture. It reads the next bucket before checking
 * the limit, so at the end it reads the word behind the table, a mistake of the
 * original without effect.
 *
 * @return The next texture entry, or null after the final hash bucket.
 */
Texture *NextTexture(void)
{
    Texture *pReturnedTex;

    if (HashIndex >= TEXTUREHASHTABSIZE) return 0;

    pReturnedTex = pCurrentTex;
    if (pReturnedTex != 0)
    {
        pCurrentTex = pReturnedTex->pNext;
        return pReturnedTex;
    }

    // The bucket is used up: go on to the next one that holds a texture.
    do
    {
        HashIndex++;
        pCurrentTex = TextureChecksumHashTable[HashIndex];
        if (HashIndex >= TEXTUREHASHTABSIZE) return 0;
    } while (pCurrentTex == 0);

    pReturnedTex = pCurrentTex;
    pCurrentTex = pReturnedTex->pNext;
    return pReturnedTex;
}

/**
 * Skip past the tagged packet chain in a PSX file.
 *
 * The chain starts at the file offset stored in word 1. Each packet is
 * [tag:Uint32] [size:Uint32] [data:size bytes], and a tag of -1 ends the chain.
 *
 * @param pPSX  Loaded PSX file.
 * @return The address just past the -1 terminator, where the model checksum
 *         table begins.
 */
Uint32 *Spool_SkipPackets(Uint32 *pPSX)
{
    Uint32 *pPacket = PSXFile_Packets(pPSX);
    while (pPacket[PSXPacket_Type] != PK_END)
    {
        pPacket++;
        Sint32 NumBytes = *pPacket++;
        pPacket = (Uint32 *)((char *)pPacket + NumBytes);
    }
    return pPacket + 1;
}

/**
 * Release a PSX region's references to its textures.
 *
 * The region's texture table follows its model checksum table (found with
 * Spool_SkipPackets); each Texture entry listed there has its Usage count
 * decremented. Entries left unused are freed later by
 * Spool_RemoveUnusedTextures. Regions with animations only hold no texture
 * references.
 *
 * @param region  PSX region index.
 */
void DecrementTextureUsage(Sint32 region)
{
    Uint32 *pPSX = PSXRegion[region].pPSX;

    // Animation-only regions have no texture references to release.
    if (PSXRegion[region].Usable == RegionAnimationsOnly) return;
    Uint32 *pNumModels = PSXFile_ModelCountWord(pPSX, PSXFile_ItemCount(pPSX));
    Uint32 NumModels = *pNumModels;
    pPSX = Spool_SkipPackets(pPSX);
    Uint32 *ChecksumTable = pPSX + (NumModels + 1);
    Uint32 NumChecksums = ChecksumTable[-1];
    for (Sint32 i = 0; i < NumChecksums; i++)
        ((Texture *)ChecksumTable[i])->Usage--;
}

/**
 * Free every texture that no PSX region uses.
 *
 * A texture that is in VRAM first releases its palette reference and its VRAM
 * rectangle.
 */
void Spool_RemoveUnusedTextures(void)
{
    Texture *pTex;

    GotoStartOfTextureList();
    while ((pTex = NextTexture()) != 0)
    {
        if (pTex->Usage == 0)
        {
            if (pTex->InVRAM)
            {
                pTex->pPalette->Usage--;
                Pack_Unpack(pTex->x, pTex->y);
            }
            RemoveTextureEntry(pTex);
        }
    }
}

/**
 * Meant to remove the textures of the library regions, but does nothing. Nothing
 * uses the buffer; that it held a text is a best guess.
 */
void Spool_RemoveLibraryTextures(void)
{
    char Buffer[16];
}

/** The count of a texture's users does not go above this. */
enum { MaxTextureUsage = 0xFFFF };

/** The smooth cheat makes every color of a palette this gray. */
enum { SmoothCheatColor = 0x4210 };

/** A texture in a PSX file. */
struct PSXTexture
{
    Uint32 Flags;
    Uint32 NumColors;
    Uint32 PaletteChecksum;
    /** Place in the file's table of texture checksums. */
    Uint32 TextureIndex;
    Uint16 Width;
    Uint16 Height;
    /** One or two pixels each, to the end of the texture. */
    Uint8 Pixels[1];
};

/** Request aligned placement when packing this texture into VRAM. */
enum { PSXTexture_Aligned = 1 };

/**
 * Prepare a PSX file that has just been loaded into a region slot.
 *
 *  1. Convert the model table's file-relative offsets into pointers.
 *  2. Add GChecksumOffset to each texture checksum in the file's texture table
 *     and replace it with its Texture entry, creating entries as needed, and
 *     count the reference.
 *  3. In every textured face (flag bit 0), replace the texture index in face
 *     word 4 with the resolved Texture entry.
 *  4. Remove textures and palettes no longer used by any region.
 *  5. Load the file's 16-color palettes (9 words each: checksum and 8 color
 *     words) and 256-color palettes (129 words each: checksum and 128 color
 *     words) that are not already loaded. The smooth cheat makes them gray first.
 *  6. Upload the textures to VRAM; the "bits" region packs with Pack_NoBottom
 *     and Pack_NoRight set. Unless the region keeps its textures in RAM,
 *     shrink the allocation to drop the palette and texture data.
 *  7. Apply the runtime model fixups with M3dInit_ParsePSX.
 *  8. Walk the tagged packet chain (tag, size, data) that starts at the file
 *     offset in word 1. The tags are those of PSXPacketType:
 *       PK_TEXTUREWIBBLE  texture wibble data -> pTexWibData
 *       PK_COLOURPULSE    color pulse data    -> pColourPulseData
 *       PK_ZONE           environment zone    -> M3dZone_SetZone
 *       PK_3DANIM, PK_COMPRESSED3DANIM
 *                         animation file      -> pAnimFile, and sets IsSuper
 *       PK_ANIMATIONINFO  sprite animations   -> PreProcessAnimPacket
 *       PK_HIERARCHY      hierarchy           -> pHierarchy
 *       PK_VERTEXCOLOURS  color table         -> pColourTable
 *  9. Mark the region usable.
 *
 * @param region  PSX region index.
 */
void ProcessNewPSX(Sint32 region)
{
    Uint32 *pPSX;
    Sint32 NumItems;
    SModel **ppModels;
    Uint32 NumModels;
    Uint32 *pChecksums;
    Uint32 *ChecksumTable;
    Uint32 NumChecksums;
    Uint32 GeometryAndTableSize;
    Uint32 *pPaletteInfo;
    Uint32 Num16CPalettes;
    Uint32 Num256CPalettes;
    Uint32 *pPacket;
    Sint32 PacketType;

    pCurrentTexWibPacket = 0;
    pPSX = PSXRegion[region].pPSX;

    NumItems = PSXFile_ItemCount(pPSX);

    // The file holds the offset of each model; turn them into pointers in place.
    Uint32 *pOffsets = PSXFile_ModelCountWord(pPSX, NumItems) + 1;
    ppModels = (SModel **)pOffsets;
    NumModels = PSXFile_ModelCount(ppModels);
    for (Sint32 i = 0; i < NumModels; i++)
        pOffsets[i] += (Uint32)pPSX;
    PSXRegion[region].ppModels = ppModels;

    pChecksums = Spool_SkipPackets(pPSX);
    PSXRegion[region].pModelChecksums = pChecksums;
    pPacket = PSXFile_Packets(pPSX);

    ChecksumTable = pChecksums + NumModels + 1;
    NumChecksums = ChecksumTable[-1];
    Sint32 Offset = GChecksumOffset;
    if (Offset)
    {
        for (Sint32 i = 0; i < NumChecksums; i++)
            ChecksumTable[i] += Offset;
    }

    for (Sint32 i = 0; i < NumChecksums; i++)
    {
        Texture *pTextureEntry = Spool_FindTextureEntry(ChecksumTable[i]);
        if (pTextureEntry == 0) pTextureEntry = NewTextureEntry(ChecksumTable[i]);
        if (pTextureEntry->Usage < MaxTextureUsage) pTextureEntry->Usage++;
        ChecksumTable[i] = (Uint32)pTextureEntry;
    }

    for (Sint32 m = 0; m < NumModels; m++)
    {
        SModel *pModel = ppModels[m];
        Uint32 NumVertices = pModel->NumVertices;
        Uint32 NumNormals = pModel->NumNormals;
        Uint32 NumFaces = pModel->NumFaces;
        Uint32 *pFace = M3dFace_First(pModel->Vertices + NumVertices, NumNormals);

        for (Sint32 j = 0; j < NumFaces; j++)
        {
            if (*pFace & FACEFLAGS_TEXTURED)
            {
                M3dFace_TexturedPacket(pFace).texture.Rel.Checksum = ChecksumTable[M3dFace_TexturedPacket(pFace).texture.Rel.Checksum];
            }
            pFace += FACELEN(*pFace);
        }
    }

    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();

    Pack_NoBottom = 0;
    Pack_NoRight = 0;
    if (PSXRegion[region].Filename[0] == 'b' && PSXRegion[region].Filename[1] == 'i' && PSXRegion[region].Filename[2] == 't' && PSXRegion[region].Filename[3] == 's' &&
        PSXRegion[region].Filename[4] == 0)
    {
        Pack_NoBottom = 1;
        Pack_NoRight = 1;
    }

    // The checksums of the models follow the packets, then the number of textures and their checksums.
    GeometryAndTableSize = (char *)Spool_SkipPackets(pPSX) - (char *)pPSX + NumModels * sizeof(Uint32) + sizeof(Uint32) + NumChecksums * sizeof(Uint32);
    pPaletteInfo = (Uint32 *)((char *)pPSX + GeometryAndTableSize);

    Num16CPalettes = *pPaletteInfo++;
    for (Sint32 i = 0; i < Num16CPalettes; i++)
    {
        if (!Pack_NoRight && Career_GetCheat(CHEAT_SMOOTH) && GAllowSmoothCheat)
        {
            Uint16 *pColors = (Uint16 *)(pPaletteInfo + 1);
            for (Sint32 j = 0; j < Palette16ColorCount; j++)
                *pColors++ = SmoothCheatColor;
        }
        if (Pal_FindPaletteEntry(*pPaletteInfo + GChecksumOffset) == 0) Pal_LoadPalette(*pPaletteInfo + GChecksumOffset, pPaletteInfo + 1, PALETTE_16_ENTRY, 1);
        pPaletteInfo += Palette16Words;
    }

    Num256CPalettes = *pPaletteInfo++;
    for (Sint32 i = 0; i < Num256CPalettes; i++)
    {
        if (!Pack_NoRight && Career_GetCheat(CHEAT_SMOOTH) && GAllowSmoothCheat)
        {
            Uint16 *pColors = (Uint16 *)(pPaletteInfo + 1);
            for (Sint32 j = 0; j < Palette256ColorCount; j++)
                *pColors++ = SmoothCheatColor;
        }
        if (Pal_FindPaletteEntry(*pPaletteInfo + GChecksumOffset) == 0) Pal_LoadPalette(*pPaletteInfo + GChecksumOffset, pPaletteInfo + 1, PALETTE_256_ENTRY, 1);
        pPaletteInfo += Palette256Words;
    }

    PSXRegion[region].TexturesInRAM = 1;
    Spool_LoadTexturesToVRAM(region, 0);
    Pack_NoBottom = 0;
    Pack_NoRight = 0;

    if (PSXRegion[region].KeepTexturesInRAM == 0)
    {
        Mem_Shrink(pPSX, GeometryAndTableSize);
        PSXRegion[region].TexturesInRAM = 0;
        PSXRegion[region].Size = GeometryAndTableSize;
    }

    M3dInit_ParsePSX(region);
    PSXRegion[region].IsSuper = 0;
    PSXRegion[region].pTexWibData = 0;
    PSXRegion[region].pColourPulseData = 0;
    PSXRegion[region].pColourTable = 0;

    while ((PacketType = *pPacket) != PK_END)
    {
        pPacket++;
        Sint32 NumBytes = *pPacket++;

        switch (PacketType)
        {
        case PK_ZONE: M3dZone_SetZone(Spool_GetEnvIndex(region), pPacket); break;
        case PK_ANIMATIONINFO: PreProcessAnimPacket(pPSX, pPacket); break;
        case PK_3DANIM:
        case PK_COMPRESSED3DANIM:
            PSXRegion[region].pAnimFile = pPacket;
            PSXRegion[region].IsSuper = 1;
            break;
        case PK_VERTEXCOLOURS: PSXRegion[region].pColourTable = pPacket; break;
        case PK_TEXTUREWIBBLE:
            PSXRegion[region].pTexWibData = pPacket;
            M3dInit_FlagZeroWibbles((STexWibItemInfo *)pPacket);
            pCurrentTexWibPacket = pPacket - PSXPacket_HeaderWords;
            break;
        case PK_COLOURPULSE: PSXRegion[region].pColourPulseData = pPacket; break;
        case PK_HIERARCHY: PSXRegion[region].pHierarchy = (Uint16 *)pPacket; break;
        }
        pPacket = (Uint32 *)((char *)pPacket + NumBytes);
    }

    PSXRegion[region].Usable = RegionUsable;
}

/**
 * Prepend a newly loaded environment region's item chain to EnviroList.
 *
 * The chain starts at word 3 of the region's PSX file. When EnviroList is not
 * empty, the chain's last item is linked to the previous head. The region's
 * texture-wibble packet is then recorded in pTexWibPacket for its environment
 * slot.
 *
 * @param region  PSX region index.
 */
void AttachNewEnviro(Sint32 region)
{
    Item *pStart;
    Item *pScan;

    if (EnviroList == 0)
    {
        EnviroList = PSXFile_Items(PSXRegion[region].pPSX);
    }
    else
    {
        pStart = PSXFile_Items(PSXRegion[region].pPSX);
        pScan = pStart;
        while (pScan->NextItem != 0)
            pScan = pScan->NextItem;
        pScan->NextItem = EnviroList;
        EnviroList = pStart;
    }
    pTexWibPacket[Spool_GetEnvIndex(region)] = pCurrentTexWibPacket;
}

/**
 * Upload a loaded PSX region's textures to VRAM.
 *
 * The texture list follows the file's palette data; each word is the file
 * offset of a texture record: flag, color count, palette checksum and
 * texture index words, then 16-bit width and height, then the pixels. For
 * each texture whose Texture entry is not yet in VRAM:
 *   1. Allocate a VRAM rectangle with Pack_Pack at 8 bpp (256 colors, width
 *      rounded up to even) or 4 bpp (16 colors, width rounded up to a
 *      multiple of 4). The reflection map and smoke-jet texture always use
 *      aligned placement. Other textures request it through flag bit 0.
 *   2. Swap pixel index 0 with the palette's RemapIndex (per nibble for
 *      16-color textures), then upload the pixels with LoadImage.
 *   3. Fill in the entry's palette, CLUT, texture page, UV corners, and
 *      texture-window command, and mark it in VRAM.
 *
 * @param Region  PSX region index.
 * @param defrag  Whether to defragment texture memory before loading.
 */
void Spool_LoadTexturesToVRAM(Sint32 Region, Sint32 defrag)
{
    Uint32 *pPSX;
    Uint32 *pStuff;
    Sint32 NumModels;
    Sint32 Temp;
    Texture **TextureLookup;
    Uint32 *pTextureInfo;
    Uint32 NumTextures;

    if (defrag) Pack_DefragmentFully();

    pPSX = PSXRegion[Region].pPSX;
    pStuff = Spool_SkipPackets(pPSX);
    NumModels = PSXFile_ModelCount(PSXRegion[Region].ppModels);
    pStuff += NumModels;
    Temp = *pStuff++;
    TextureLookup = (Texture **)pStuff;
    pStuff += Temp;
    Temp = *pStuff++;
    pStuff += Temp * Palette16Words;
    Temp = *pStuff++;
    pStuff += Temp * Palette256Words;
    pTextureInfo = pStuff;
    NumTextures = *pTextureInfo++;

    for (Sint32 i = 0; i < NumTextures; i++)
    {
        PSXTexture *pTexture = (PSXTexture *)((char *)pPSX + *pTextureInfo);
        Uint32 Flags = pTexture->Flags;
        Uint32 NumColours = pTexture->NumColors;
        Uint32 PaletteChecksum = pTexture->PaletteChecksum;
        Texture *pTextureEntry = TextureLookup[pTexture->TextureIndex];
        ++pTextureInfo;

        if (pTextureEntry != 0)
        {
            S_Pal *pPal = Pal_FindPaletteEntry(PaletteChecksum + GChecksumOffset);

            if (pTextureEntry->InVRAM == 0)
            {
                if (pTextureEntry->Checksum == ReflectionMapTextureChecksum) Flags |= PSXTexture_Aligned;
                if (pTextureEntry->Checksum == SmokeJetTextureChecksum) Flags |= PSXTexture_Aligned;

                Uint16 Width = pTexture->Width;
                Uint16 Height = pTexture->Height;
                Uint8 *pTextureData = pTexture->Pixels;
                Sint32 x;
                Sint32 y;

                if (NumColours == Palette256ColorCount)
                {
                    Sint32 AlignedWidth = (Width + 1) & ~1;
                    RECT rec;
                    Pack_Pack(PackInPage, AlignedWidth, Height, &x, &y, 8, (Flags & PSXTexture_Aligned) ? PackAligned : PackAnywhere, pTextureEntry->Checksum);
                    pTextureEntry->x = x;
                    pTextureEntry->y = y;
                    rec.x = x;
                    rec.y = y;
                    rec.w = AlignedWidth / 2;
                    rec.h = Height;

                    Uint8 remap = pPal->RemapIndex;
                    if (remap != 0)
                    {
                        Sint32 Size = Width * Height;
                        Uint8 *pRemap = pTextureData;
                        for (Sint32 i = 0; i < Size; i++, pRemap++)
                        {
                            Uint8 x = *pRemap;
                            if (x == 0)
                                *pRemap = remap;
                            else if (x == remap)
                                *pRemap = 0;
                        }
                    }
                    LoadImage(&rec, (unsigned long *)pTextureData);
                }

                if (NumColours == Palette16ColorCount)
                {
                    Sint32 AlignedWidth = (Width + 3) & ~3;
                    RECT rec;
                    Pack_Pack(PackInPage, AlignedWidth, Height, &x, &y, 4, (Flags & PSXTexture_Aligned) ? PackAligned : PackAnywhere, pTextureEntry->Checksum);
                    pTextureEntry->x = x;
                    pTextureEntry->y = y;

                    Uint8 remap = pPal->RemapIndex;
                    if (remap != 0)
                    {
                        Sint32 Size = Width * Height / 2;
                        Uint8 hi = remap << 4;
                        Uint8 lo = remap;
                        Uint8 *pRemap = pTextureData;
                        for (Sint32 i = 0; i < Size; i++, pRemap++)
                        {
                            Uint8 x = *pRemap;
                            Uint8 y = x;
                            if ((x & 0xF0) == 0)
                                x = hi | (x & 0x0F);
                            else if ((x & 0xF0) == hi)
                                x &= 0x0F;
                            if ((x & 0x0F) == 0)
                                x = lo | (x & 0xF0);
                            else if ((x & 0x0F) == lo)
                                x &= 0xF0;
                            if (x != y) *pRemap = x;
                        }
                    }

                    rec.x = x;
                    rec.y = y;
                    rec.w = AlignedWidth / 4;
                    rec.h = Height;
                    LoadImage(&rec, (unsigned long *)pTextureData);
                }

                ++pPal->Usage;
                pTextureEntry->pPalette = pPal;
                pTextureEntry->clut = pPal->Clut;
                pTextureEntry->tpage = GetTPage(NumColours == Palette256ColorCount, TransAverage, x, y);
                pTextureEntry->u0 = (x & (PageWidth - 1)) * (NumColours == Palette256ColorCount ? 2 : 4);
                pTextureEntry->v0 = y;
                pTextureEntry->u1 = pTextureEntry->u0 + Width - 1;
                pTextureEntry->v1 = pTextureEntry->v0;
                pTextureEntry->u2 = pTextureEntry->u0;
                pTextureEntry->v2 = pTextureEntry->v0 + Height - 1;
                pTextureEntry->u3 = pTextureEntry->u1;
                pTextureEntry->v3 = pTextureEntry->v2;
                pTextureEntry->TexWin =
                    TEXTURE_WINDOW_COMMAND | ((pTextureEntry->v0 & 0xF8) << 12) | ((pTextureEntry->u0 & 0xF8) << 7) | ((-Height & 0xF8) << 2) | ((-Width & 0xF8) >> 3);
                pTextureEntry->InVRAM = 1;
                pTextureEntry->IsTiling = Flags & PSXTexture_Aligned;
            }
        }
    }
}

/**
 * Remove an environment slot's item chain from EnviroList and clear its
 * texture-wibble packet.
 *
 * When the other environment slot has no chain, the list is emptied.
 * Otherwise, if this chain is at the head, the other chain becomes the head;
 * if not, the item in the other chain that links to this chain is terminated.
 *
 * @param index  Environment slot index.
 */
void DetachOldEnviro(Uint8 index)
{
    Item *pThisStart;
    Item *pOtherStart;
    Item *pScan;

    pTexWibPacket[index] = 0;
    pThisStart = PSXFile_Items(PSXRegion[EnvRegions[index]].pPSX);
    pOtherStart = 0;

    if (EnvRegions[index ^ 1] != NoRegion)
    {
        pOtherStart = PSXFile_Items(PSXRegion[EnvRegions[index ^ 1]].pPSX);
    }

    if (pOtherStart == 0)
    {
        EnviroList = 0;
    }
    else if (pThisStart == EnviroList)
    {
        EnviroList = pOtherStart;
    }
    else
    {
        pScan = pOtherStart;
        while (pScan->NextItem != pThisStart)
        {
            pScan = pScan->NextItem;
        }
        pScan->NextItem = 0;
    }
}

/**
 * Find a PSX region slot by name, comparing the whole name with
 * Utils_CompareStrings against each of the 20 slots' Filename.
 *
 * @param pName  Region name to find.
 * @return The matching region index, or NoRegion when no name matches.
 */
Sint32 Spool_FindRegion(char *pName)
{
    for (Sint32 i = 0; i < PSXRegionCapacity; i++)
    {
        if (Utils_CompareStrings(pName, PSXRegion[i].Filename, CompareWholeString)) return i;
    }
    return NoRegion;
}

/**
 * Unload a named PSX region if it is usable, freeing its memory and any
 * textures and palettes left unused. A name that is not loaded makes it read in
 * front of the table of regions, a mistake of the original.
 *
 * @param pName  Name of the region to unload.
 */
void Spool_ClearPSX(char *pName)
{
    Sint32 Region = Spool_FindRegion(pName);
    if (PSXRegion[Region].Usable != RegionEmpty) ClearRegion(Spool_FindRegion(pName), 1, 0);
}

/**
 * Clear every unprotected PSX region.
 *
 * Waits for pending spool I/O, clears the environment regions, clears each
 * region whose Protected flag is zero, then removes unused textures.
 */
void Spool_ClearAllPSXs(void)
{
    Spool_Sync();
    Spool_ClearEnvironmentRegions();
    for (Sint32 i = 0; i < PSXRegionCapacity; i++)
    {
        if (PSXRegion[i].Protected == 0)
        {
            ClearRegion(i, 1, 0);
        }
    }
    Spool_RemoveUnusedTextures();
    Spool_RemoveLibraryTextures();
}

/**
 * Release a PSX region slot.
 *
 * Does nothing for NoRegion or an empty slot. A reduced region
 * (RegionAnimationsOnly) only frees its file data and clears its name. Otherwise
 * the region's texture references are released and, unless KeepInMemory is set,
 * its fields are reset, an environment region frees its zone and leaves
 * EnviroList, and its file data is freed.
 *
 * @param Region  PSX region index, or NoRegion.
 * @param cleanuptextures Whether to free now-unused texture and palette data.
 * @param KeepInMemory Whether to keep the region's fields and file data.
 */
void ClearRegion(Sint32 Region, Sint32 cleanuptextures, Sint32 KeepInMemory)
{
    Sint32 EnvIndex;

    if (Region == NoRegion) return;
    if (PSXRegion[Region].Filename[0] == 0) return;

    if (PSXRegion[Region].Usable == RegionAnimationsOnly)
    {
        if (PSXRegion[Region].pPSX) Mem_Delete(PSXRegion[Region].pPSX);
        PSXRegion[Region].pPSX = 0;
        PSXRegion[Region].Filename[0] = 0;
        return;
    }

    DecrementTextureUsage(Region);
    if (KeepInMemory == 0)
    {
        PSXRegion[Region].pAnimFile = 0;
        PSXRegion[Region].pColourPulseData = 0;
        PSXRegion[Region].pTexWibData = 0;
        PSXRegion[Region].Protected = 0;
        PSXRegion[Region].Usable = RegionEmpty;
        PSXRegion[Region].pHooks = 0;
        PSXRegion[Region].ppModels = 0;
        PSXRegion[Region].Filename[0] = 0;
        PSXRegion[Region].TexturesInRAM = 0;
        PSXRegion[Region].KeepTexturesInRAM = 0;
        PSXRegion[Region].WhichHeap = BIGHEAP;

        EnvIndex = Spool_GetEnvIndex(Region);
        if (EnvIndex != NoEnvIndex)
        {
            M3dZone_FreePSX(EnvIndex);
            DetachOldEnviro(EnvIndex);
            EnvRegions[EnvIndex] = NoRegion;
        }

        if (PSXRegion[Region].pPSX) Mem_Delete(PSXRegion[Region].pPSX);
        PSXRegion[Region].pPSX = 0;
    }
    if (cleanuptextures != 0)
    {
        Spool_RemoveUnusedTextures();
        Pal_RemoveUnusedPalettes();
    }
}

/**
 * Clear both environment regions, reset EnvRegions to NoRegion, remove unused
 * textures, and reset OtherEnvIndex.
 */
void Spool_ClearEnvironmentRegions(void)
{
    ClearRegion(EnvRegions[0], 0, 0);
    ClearRegion(EnvRegions[1], 0, 0);
    EnvRegions[0] = NoRegion;
    EnvRegions[1] = NoRegion;
    Spool_RemoveUnusedTextures();
    OtherEnvIndex = 0;
}

/** A sprite animation starts with a fixed name and one frame-count word. */
enum {
    // The PSX name comparison clears the case bit on every input byte.
    AnimLetterMask = 0xDF,
    AnimNameBytes = SpriteAnimationHeader::NameSize,
    AnimNameWords = AnimNameBytes / sizeof(Uint32),
    AnimFrameWords = sizeof(SAnimFrame) / sizeof(Uint32)
};

/**
 * Register an animation packet in AnimPackets and resolve its texture indices.
 *
 * The texture table follows the last packet directly, because a file with
 * animation packets has no models. Resolve each frame's texture index in place,
 * let the texture add to what is behind it and extend its UV coordinates.
 *
 * @param pPSX  Loaded PSX file containing the packet.
 * @param pPacket  Animation packet data, following its tag and size words.
 */
void PreProcessAnimPacket(Uint32 *pPSX, Uint32 *pPacket)
{
    Texture **pTextures = (Texture **)(Spool_SkipPackets(pPSX) + 1);
    SAnimPacket *pNewAnimPacket = (SAnimPacket *)Mem_New(sizeof(SAnimPacket), SMALLHEAP, 1);
    pNewAnimPacket->pPacket = pPacket;
    pNewAnimPacket->pNext = AnimPackets;
    AnimPackets = pNewAnimPacket;

    Uint32 NumAnims = *pPacket++;
    for (Uint32 i = 0; i < NumAnims; ++i)
    {
        pPacket += AnimNameWords;
        Uint32 NumFrames = *pPacket++;
        for (Uint32 j = 0; j < NumFrames; ++j)
        {
            SAnimFrame *frame = (SAnimFrame *)pPacket;
            // The file stores the texture index in the pointer field.
            Uint32 index = (Uint32)frame->pTexture;
            frame->pTexture = pTextures[index];
            frame->pTexture->tpage |= getTPage(Texture4Bit, TransAdd, 0, 0);
            frame->pTexture->u1++;
            frame->pTexture->v2++;
            frame->pTexture->u3++;
            frame->pTexture->v3++;
            pPacket += AnimFrameWords;
        }
    }
}

/**
 * Find an animation by name in the loaded animation packets.
 *
 * Each packet starts with a count. The name and frame count of each
 * animation precede its SAnimFrame array. Skip that array on a mismatch.
 *
 * @param pName  Animation name; up to eight characters are compared, ignoring
 *               case.
 * @return Animation frame data, or null when no loaded packet contains the name.
 */
SAnimFrame *Spool_FindAnim(char *pName)
{
    SAnimFrame *pAnim = 0;
    SAnimPacket *pPacketInfo = AnimPackets;

    while (pPacketInfo != 0)
    {
        Uint32 NumAnims = *pPacketInfo->pPacket;
        char *pAnimName = (char *)(pPacketInfo->pPacket + 1);
        Sint32 found = 0;

        for (Sint32 i = 0; i < NumAnims; i++)
        {
            char lettera;
            char letterb;
            char *pA = pName;
            char *pB = pAnimName;
            Sint32 count;
            Uint32 NumFrames;

            lettera = *pA & AnimLetterMask;
            letterb = *pB & AnimLetterMask;
            count = 0;
            while (lettera == letterb && lettera && letterb && count < AnimNameBytes)
            {
                ++pA;
                ++pB;
                lettera = *pA & AnimLetterMask;
                letterb = *pB & AnimLetterMask;
                ++count;
            }

            if ((lettera == 0 && letterb == 0) || count == AnimNameBytes)
            {
                found = 1;
                break;
            }

            // The next one follows the frames.
            NumFrames = ((const SpriteAnimationHeader *)pAnimName)->NumFrames;
            pAnimName += sizeof(SpriteAnimationHeader) + NumFrames * sizeof(SAnimFrame);
        }

        if (found != 0)
        {
            pAnim = (SAnimFrame *)(pAnimName + sizeof(SpriteAnimationHeader));
            break;
        }

        pPacketInfo = pPacketInfo->pNext;
    }

    return pAnim;
}

/**
 * Write a name followed by an extension into the name of SpoolQ[FreePos].
 *
 * Used by Spool_PSX to build filenames like "boston.psx" in the spool queue.
 *
 * @param Name Base filename to copy into the active queue entry.
 * @param Ext Extension to append to the base filename.
 */
void LoadNameExt(char *Name, char *Ext)
{
    char *from = Name;
    char *to = SpoolQ[FreePos].Name;
    char *p = Ext;

    while (*from != '\0')
        *to++ = *from++;
    while (*p != '\0')
        *to++ = *p++;
    *to = '\0';
}

/**
 * Request a PSX file load and return the region slot it will occupy.
 *
 * Returns the existing region when one with this name is already loaded, or
 * when a queued request's filename matches the name up to its '.'. Otherwise
 * a free region is claimed and "<Name>.psx" is queued at SpoolQ[FreePos], a
 * circular queue of 20 requests that Spool_Continue loads in order. The end of a
 * name of PSXRegionNameSize letters or more would go behind the region's
 * Filename, a mistake of the original.
 *
 * @param Name Base filename without the PSX extension.
 * @param IsEnviro Request type: FILE_PSX for a regular region,
 *        FILE_ENVPSX for a part of the level (named when its load
 *        starts), or FILE_PSX_NOPROCESS to load the file without
 *        processing it.
 * @param KeepTextures Whether the region keeps its texture data in RAM after
 *        the textures are uploaded.
 * @param WhichHeap Heap selector stored on the allocated region.
 * @return The existing or newly allocated PSX region index.
 */
Sint32 Spool_PSX(char *Name, Sint32 IsEnviro, Sint32 KeepTextures, Sint32 WhichHeap)
{
    Sint32 freeregion;

    for (Sint32 i = 0; i < PSXRegionCapacity; i++)
    {
        if ((PSXRegion[i].Filename[0] != '\0') && (Utils_CompareStrings(Name, PSXRegion[i].Filename, CompareWholeString) != 0))
        {
            return i;
        }
    }

    for (Sint32 i = 0; i < QUEUESIZE; i++)
    {
        if (SpoolQ[i].Occupied != 0)
        {
            char *pQName = SpoolQ[i].Name;
            char *pPSXName = Name;
            Sint32 Identical = 1;
            while (*pPSXName != '\0')
            {
                if (*pPSXName != *pQName)
                {
                    Identical = 0;
                    break;
                }
                ++pPSXName;
                ++pQName;
            }
            // A matching prefix must extend to the start of the file extension.
            if (Identical && *pQName != '.') Identical = 0;
            if (Identical)
            {
                return SpoolQ[i].Region;
            }
        }
    }

    freeregion = Spool_FreeRegion();

    if ((IsEnviro == FILE_PSX) || (IsEnviro == FILE_PSX_NOPROCESS))
    {
        char *pNew = Name;
        char *pDest = PSXRegion[freeregion].Filename;
        Sint32 c;
        for (c = 0; (*pNew != '\0') && (c < PSXRegionNameSize); c++)
        {
            *pDest++ = *pNew++;
        }
        *pDest = '\0';
    }

    PSXRegion[freeregion].WhichHeap = WhichHeap;
    LoadNameExt(Name, ".psx");

    if (IsEnviro != FILE_PSX_NOPROCESS)
        SpoolQ[FreePos].FileType = IsEnviro != FILE_PSX ? FILE_ENVPSX : FILE_PSX;
    else
        SpoolQ[FreePos].FileType = FILE_PSX_NOPROCESS;
    SpoolQ[FreePos].Region = freeregion;
    SpoolQ[FreePos].Occupied = 1;
    SpoolQ[FreePos].KeepTextures = KeepTextures;
    FreePos = (FreePos + 1) % QUEUESIZE;

    return freeregion;
}

/**
 * Look up which environment slot (EnvRegions) holds a region.
 *
 * @param region  PSX region index.
 * @return Zero for environment slot 0, one for slot 1, or NoEnvIndex otherwise.
 */
Sint32 Spool_GetEnvIndex(Sint32 region)
{
    if (region == EnvRegions[0]) return 0;
    if (region == EnvRegions[1]) return 1;
    return NoEnvIndex;
}

/** What the next call of Spool_Continue does with a file: open it, wait until it is read, or process it. */
enum { SPOOL_STARTLOAD, SPOOL_LOADING, SPOOL_PROCESSING };

/**
 * Advance the queued PSX load through open, asynchronous transfer, and
 * post-processing. Environment requests rotate through the two live region
 * slots; model and animation requests use their assigned region directly.
 */
void Spool_Continue(void)
{
    /** What is done next with the file at the front of the queue. */
    static Sint32 SpoolMode = SPOOL_STARTLOAD;
    SQueue *Q = &SpoolQ[SpoolPos];

    if (Q->Occupied == 0) return;

    switch (SpoolMode)
    {
    case SPOOL_STARTLOAD:
    {
        Sint32 FileSize = FileIO_Open(Q->Name);
        switch (Q->FileType)
        {
        case FILE_ENVPSX:
        {
            if (EnvRegions[0] != NoRegion && EnvRegions[1] != NoRegion)
            {
                Q->Region = EnvRegions[OtherEnvIndex];
                ClearRegion(Q->Region, 0, 0);
                EnvRegions[OtherEnvIndex] = Q->Region;
            }
            else if (EnvRegions[0] == NoRegion)
            {
                EnvRegions[0] = Q->Region;
            }
            else
            {
                EnvRegions[1] = Q->Region;
            }

            char *pNew = Q->Name;
            char *pDest = PSXRegion[Q->Region].Filename;
            Sint32 c;
            for (c = 0; *pNew != '.' && c < PSXRegionNameSize; ++c)
                *pDest++ = *pNew++;
            *pDest = '\0';

            PSXRegion[Q->Region].pPSX = (Uint32 *)Mem_New(FileSize, PSXRegion[Q->Region].WhichHeap, 1);
            PSXRegion[Q->Region].Size = FileSize;
            FileIO_Load(PSXRegion[Q->Region].pPSX);
            break;
        }

        case FILE_PSX:
        case FILE_PSX_NOPROCESS:
            PSXRegion[Q->Region].pPSX = (Uint32 *)Mem_New(FileSize, PSXRegion[Q->Region].WhichHeap, 1);
            PSXRegion[Q->Region].Size = FileSize;
            FileIO_Load(PSXRegion[Q->Region].pPSX);
            break;
        }

        SpoolMode = SPOOL_LOADING;
        PSXRegion[Q->Region].KeepTexturesInRAM = Q->KeepTextures;
        break;
    }

    case SPOOL_LOADING:
        if (Loading == 0) SpoolMode = SPOOL_PROCESSING;
        break;

    case SPOOL_PROCESSING:
        switch (Q->FileType)
        {
        case FILE_ENVPSX:
            ProcessNewPSX(Q->Region);
            AttachNewEnviro(Q->Region);
            EnvModelChecksums[Spool_GetEnvIndex(Q->Region)] = Spool_SkipPackets(PSXRegion[Q->Region].pPSX);
            break;
        case FILE_PSX: ProcessNewPSX(Q->Region); break;
        case FILE_PSX_NOPROCESS: break;
        }

        Q->Occupied = 0;
        SpoolMode = SPOOL_STARTLOAD;
        SpoolPos = (SpoolPos + 1) % QUEUESIZE;
        break;
    }
}

/**
 * Block until all pending spool I/O completes, polling Spool_Continue and
 * FileIO_Continue while Loading is set or the current queue entry is occupied.
 */
void Spool_Sync(void)
{
    while (Loading != 0 || SpoolQ[SpoolPos].Occupied != 0)
    {
        Spool_Continue();
        FileIO_Continue();
    }
}

/**
 * Remove the animations and other packets from a region that only needs its models.
 *
 * Keeps only the color table packet, ends the packet chain after it, copies the
 * first NumParts model checksums and the texture table down behind the chain's
 * end, points pModelChecksums at the copy, and shrinks the allocation to fit.
 *
 * @param Region  PSX region index.
 */
void Spool_StripAnim(Sint32 Region)
{
    Uint32 *pPSX = PSXRegion[Region].pPSX;
    Uint32 *pDest = PSXFile_Packets(pPSX);
    Uint32 *pStuff = Spool_SkipPackets(pPSX);

    Uint32 *pColourTable = PSXRegion[Region].pColourTable;
    if (pColourTable)
    {
        Sint32 NumWords = pColourTable[-1] / sizeof(Uint32);
        *pDest++ = pColourTable[-2];
        *pDest++ = pColourTable[-1];
        PSXRegion[Region].pColourTable = pDest;
        for (Sint32 i = 0; i < NumWords; i++)
            *pDest++ = *pColourTable++;
    }

    // The model checksums follow the new end of the packet chain.
    *pDest++ = PK_END;
    Sint32 NumModels = PSXRegion[Region].NumParts;
    PSXRegion[Region].pModelChecksums = pDest;
    for (Sint32 i = 0; i < NumModels; i++)
        *pDest++ = *pStuff++;

    // The texture table starts with its entry count.
    Sint32 NumTextures = *pStuff++;
    *pDest++ = NumTextures;
    for (Sint32 i = 0; i < NumTextures; i++)
        *pDest++ = *pStuff++;

    Sint32 NewModelLen = (char *)pDest - (char *)pPSX;
    Mem_Shrink(pPSX, NewModelLen);
    PSXRegion[Region].Size = NewModelLen;
}

/**
 * Remove the models from an animation region, keeping only the listed animations.
 *
 * Release the region's textures and move the animation packet after the PSX
 * file header. Update offsets for retained clips and clear the other directory
 * entries. Append the hierarchy, shrink the allocation and record its size.
 * Regions already marked as reduced (RegionAnimationsOnly) are left alone.
 *
 * @param AnimRegion Region whose animation file is compacted.
 * @param pAnimationList  Two lists of animation indices to keep, one after
 *        the other, each closed by EndOfAnimations.
 */
void Spool_StripModel(Sint32 AnimRegion, Sint16 *pAnimationList)
{
    Uint32 *pAnimPSX;
    Uint32 *pAnimAnim;
    Uint32 *pAnimHierarchy;
    Sint32 HierarchyLen;
    Sint32 NumAnims;
    char *pSourceBytes;
    char *pDestBytes;
    Sint16 *pDA;
    enum { MAXDEFAULTANIM = 512 };
    char AnimUsed[MAXDEFAULTANIM];
    Sint32 NewLen;

    if (PSXRegion[AnimRegion].Usable == RegionAnimationsOnly) return;

    DecrementTextureUsage(AnimRegion);
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();

    pAnimPSX = PSXRegion[AnimRegion].pPSX;
    pAnimAnim = PSXRegion[AnimRegion].pAnimFile;
    pAnimHierarchy = (Uint32 *)PSXRegion[AnimRegion].pHierarchy;

    HierarchyLen = pAnimHierarchy[PSXPacket_NumBytes - PSXPacket_HeaderWords];

    // Keep the PSX file header and move the animation packet immediately after it.
    pAnimPSX += CFILE_ITEMS;
    *pAnimPSX++ = pAnimAnim[PSXPacket_Type - PSXPacket_HeaderWords];
    *pAnimPSX++ = pAnimAnim[PSXPacket_NumBytes - PSXPacket_HeaderWords];
    PSXRegion[AnimRegion].pAnimFile = pAnimPSX;

    NumAnims = *pAnimAnim++;
    *pAnimPSX++ = NumAnims;

    // Both cursors now point at the directory, just past the animation count.
    pSourceBytes = (char *)(pAnimAnim + NumAnims * AnimEntry_Words);
    pDestBytes = (char *)(pAnimPSX + NumAnims * AnimEntry_Words);
    for (Sint32 i = 0; i < NumAnims; i++)
    {
        pAnimPSX[i * AnimEntry_Words + AnimEntry_DataOffset] = pAnimAnim[i * AnimEntry_Words + AnimEntry_DataOffset];
        pAnimPSX[i * AnimEntry_Words + AnimEntry_FrameInfo] = pAnimAnim[i * AnimEntry_Words + AnimEntry_FrameInfo];
    }

    // The two lists are terminated separately.
    pDA = pAnimationList;
    for (Sint32 i = 0; i < MAXDEFAULTANIM; i++)
    {
        AnimUsed[i] = 0;
    }
    while (*pDA != EndOfAnimations)
    {
        AnimUsed[*pDA] = 1;
        pDA++;
    }
    pDA++;
    while (*pDA != EndOfAnimations)
    {
        AnimUsed[*pDA] = 1;
        pDA++;
    }

    // Offsets are relative to the animation count, one word before each directory.
    for (Sint32 i = 0; i < NumAnims; i++)
    {
        char *pNextSource;
        Sint32 entry = i * AnimEntry_Words;

        if (i == NumAnims - 1)
        {
            // This end pointer includes the hierarchy header in the last clip.
            pNextSource = (char *)pAnimHierarchy;
        }
        else
        {
            pNextSource = (char *)(pAnimAnim - AnimFile_HeaderWords) + pAnimPSX[entry + AnimEntry_Words + AnimEntry_DataOffset];
        }

        if (AnimUsed[i] == 0)
        {
            pSourceBytes = pNextSource;
            pAnimPSX[entry + AnimEntry_DataOffset] = 0;
            pAnimPSX[entry + AnimEntry_FrameInfo] = 0;
        }
        else
        {
            pAnimPSX[entry + AnimEntry_DataOffset] = pDestBytes - (char *)pAnimPSX + AnimFile_HeaderWords * sizeof(Uint32);
            while (pSourceBytes < pNextSource)
            {
                *pDestBytes++ = *pSourceBytes++;
            }
        }
    }

    // The hierarchy begins on the next word boundary.
    pAnimPSX = (Uint32 *)(((Uint32)pDestBytes + 3) & ~3);
    PSXRegion[AnimRegion].pHierarchy = (Uint16 *)pAnimPSX;

    for (Sint32 i = 0; i < HierarchyLen / 4; i++)
    {
        *pAnimPSX++ = *pAnimHierarchy++;
    }

    NewLen = (char *)pAnimPSX - (char *)PSXRegion[AnimRegion].pPSX;
    Mem_Shrink(PSXRegion[AnimRegion].pPSX, NewLen);
    PSXRegion[AnimRegion].Size = NewLen;
}

/**
 * Load one skater for a player and give it textures of its own.
 *
 * A region that has the skater's name is returned as it is. The regions made
 * here are never found that way, for they are named with the player's number in
 * place of the first letter. The texture and palette checksums are changed by
 * the player's offset.
 *
 * @param name  Skater file name, without extension.
 * @param player  Player number.
 * @return The region that holds the skater.
 */
Sint32 Spool_GetReducedSkater(char *name, Sint32 player)
{
    char FileName[32];
    Uint32 *pPSX;

    Sint32 Region = Spool_FindRegion(name);
    if (Region != NoRegion) return Region;

    sprintf(FileName, "%s.psx", name);
    pPSX = (Uint32 *)FileIO_OpenLoad(FileName, BIGHEAP);
    Spool_ModifyChecksums(pPSX, Spool_GetChecksumOffset(player, 0));

    Region = Spool_InitRegion();
    PSXRegion[Region].pPSX = pPSX;
    ProcessNewPSX(Region);
    strcpy(PSXRegion[Region].Filename, name);
    PSXRegion[Region].Filename[0] = '0' + player;
    Spool_StripAnim(Region);
    PSXRegion[Region].pHierarchy = 0;
    PSXRegion[Region].pAnimFile = 0;
    return Region;
}

/**
 * Claim an unused PSX region and clear its fields.
 *
 * @return The region.
 */
Sint32 Spool_InitRegion(void)
{
    Sint32 Region = Spool_FreeRegion();

    PSXRegion[Region].pAnimFile = 0;
    PSXRegion[Region].pColourPulseData = 0;
    PSXRegion[Region].pTexWibData = 0;
    PSXRegion[Region].Protected = 0;
    PSXRegion[Region].Usable = RegionEmpty;
    PSXRegion[Region].pHooks = 0;
    PSXRegion[Region].ppModels = 0;
    PSXRegion[Region].Filename[0] = 0;
    PSXRegion[Region].TexturesInRAM = 0;
    PSXRegion[Region].KeepTexturesInRAM = 0;
    PSXRegion[Region].WhichHeap = BIGHEAP;
    PSXRegion[Region].pPSX = 0;

    return Region;
}

/**
 * Load an animation file and keep only the animations that are used.
 *
 * The file is loaded only when it is not in memory yet. For play, the extra skater
 * animations are added unless a replay follows, and DefaultAnimations is kept;
 * otherwise only the front end's animations are.
 *
 * @param pAnimPSXName  Animation file name, without extension.
 * @param forGame  Whether the animations are for play.
 * @return The region that holds the animations.
 */
Sint32 Spool_GetReducedAnim(char *pAnimPSXName, Sint32 forGame)
{
    Sint32 Region = Spool_FindRegion(pAnimPSXName);

    if (Region == NoRegion)
    {
        char FileName[32];

        Region = Spool_InitRegion();
        sprintf(PSXRegion[Region].Filename, "%s", pAnimPSXName);
        sprintf(FileName, "%s.psx", pAnimPSXName);
        PSXRegion[Region].pPSX = (Uint32 *)FileIO_OpenLoad(FileName, BIGHEAP);
        ProcessNewPSX(Region);
    }

    if (forGame)
    {
        if (!GVideoRestart.NumSkaters) ExtraAnims_AddSkatersAnims();
        Spool_StripModel(Region, DefaultAnimations);
    }
    else
    {
        Spool_StripModel(Region, FrontEndAnimations);
    }

    PSXRegion[Region].Usable = RegionAnimationsOnly;
    return Region;
}

/**
 * Load a PSH file and collect the part names it lists.
 *
 * @param pPSHName  Base name of the PSH file, e.g. "boston".
 * @param pHierarchyArray  Receives a pointer to each part name found.
 * @param pGroupArray  Receives a pointer to the name of each part's parent.
 * @param pPartCount  Receives the number of part names found.
 * @param maxPartNames  Maximum number of part names (unused).
 * @return The loaded PSH buffer, which the names point into; the caller owns it.
 */
char *Spool_LoadPSH(char *pPSHName, char **pHierarchyArray, char **pGroupArray, Sint32 *pPartCount, Sint32 maxPartNames)
{
    char filename[16];

    sprintf(filename, "%s.psh", pPSHName);
    return Spool_LoadPSHBuffer(FileIO_OpenLoad(filename, BIGHEAP), pPSHName, pHierarchyArray, pGroupArray, pPartCount, maxPartNames);
}

/**
 * Collect the part names listed in a loaded PSH file.
 *
 * Each line that names a part reads "<name>part_<parent>_<part> ...". The parser
 * lower-cases the file, finds every "<name>part_", stores where the text up to the
 * next '_' and the text after it start, ends the second at the next white space and
 * goes on with the next line.
 *
 * @param pPSHBuffer  Loaded PSH file.
 * @param pPSHName  Base name of the PSH file, e.g. "boston".
 * @param pHierarchyArray  Receives a pointer to each part name found.
 * @param pGroupArray  Receives a pointer to the name of each part's parent; may be null.
 * @param pPartCount  Receives the number of part names found.
 * @param maxPartNames  Maximum number of part names (unused).
 * @return pPSHBuffer.
 */
char *Spool_LoadPSHBuffer(char *pPSHBuffer, char *pPSHName, char **pHierarchyArray, char **pGroupArray, Sint32 *pPartCount, Sint32 maxPartNames)
{
    char prefixString[16];
    Sint32 prefixStringLength;
    char *p;

    sprintf(prefixString, "%spart_", pPSHName);
    LowerCase(prefixString);

    pPSHBuffer[Mem_GetBlockSize(pPSHBuffer) - 1] = 0;
    LowerCase(pPSHBuffer);

    *pPartCount = 0;
    prefixStringLength = strlen(prefixString);

    p = pPSHBuffer;
    while (*p != 0)
    {
        p = strstr(p, prefixString);
        if (p == 0) break;
        p += prefixStringLength;

        if (pGroupArray) pGroupArray[*pPartCount] = p;
        while (*p != '_')
            p++;
        *p++ = 0;
        pHierarchyArray[*pPartCount] = p;

        while (!WhiteSpace(p))
            p++;
        *p++ = 0;

        // Go on to the end of the line.
        while (*p != '\n')
            p++;

        (*pPartCount)++;
    }
    return pPSHBuffer;
}

/**
 * List the textures that a model's faces use.
 *
 * A tiling face uses the first texture of the region with the same texture page and
 * texture window. Another face uses the first one with the same page whose rectangle
 * holds the face's first corner. Each texture's checksum is listed once.
 *
 * @param pRegion  Region that holds the model.
 * @param pModel  Model to look through.
 * @param pChecksumList  List to add the checksums to.
 * @param pChecksumCount  Number of checksums in the list; goes up with each one added.
 */
void Spool_BuildChecksumList(SPSXRegion *pRegion, SModel *pModel, Uint32 *pChecksumList, Sint32 *pChecksumCount)
{
    Uint32 *pPSX = pRegion->pPSX;
    Uint32 NumModels = PSXFile_ModelCount(pRegion->ppModels);
    Uint32 *pTable = Spool_SkipPackets(pPSX);
    SVECTOR *pNormals = pModel->Vertices + pModel->NumVertices;
    Uint32 *pFace = M3dFace_First(pNormals, pModel->NumNormals);
    pTable += NumModels + 1;
    Uint32 NumTextures = pTable[-1];
    Texture *const *ppTextures = (Texture *const *)pTable;

    for (Sint32 i = 0; i < pModel->NumFaces; i++, pFace += FACELEN(*pFace))
    {
        const M3dTexturedFace &face = M3dFace_TexturedPacket(pFace);
        Uint16 tpage = face.texture.Abs.tpage;
        Uint8 v0 = face.texture.Abs.v0;
        Uint8 u0 = face.texture.Abs.u0;

        for (Sint32 j = 0; j < NumTextures; j++)
        {
            bool Match;
            if (*pFace & FACEFLAGS_TILED)
            {
                Match = tpage == ppTextures[j]->tpage && ppTextures[j]->TexWin == pFace[CFACE_TEXWIN];
            }
            else
            {
                Texture *pTexture = ppTextures[j];
                Uint16 minU = pTexture->u0;
                Uint16 maxU = pTexture->u3;
                Uint16 minV = pTexture->v0;
                Uint16 maxV = pTexture->v3;

                Match = tpage == pTexture->tpage && u0 >= minU && u0 <= maxU && v0 >= minV && v0 <= maxV;
            }

            if (Match)
            {
                bool Listed = false;
                for (Sint32 k = 0; k < *pChecksumCount; k++)
                {
                    if (pChecksumList[k] == ppTextures[j]->Checksum) Listed = true;
                }
                if (!Listed)
                {
                    pChecksumList[*pChecksumCount] = ppTextures[j]->Checksum;
                    (*pChecksumCount)++;
                }
                break;
            }
        }
    }
}

/**
 * Count the palette entries that a texture's pixels use.
 *
 * Reads the texture back from video memory. A texture of 16 colors fills only
 * half of the memory that is counted, a mistake of the original: the rest is
 * whatever was there before.
 *
 * @param checksum  Texture to look at.
 * @return The number of different palette indices, or zero when there is no such texture.
 */
Sint32 Spool_CountColors(Uint32 checksum)
{
    RECT Rect;
    char Used[Palette256ColorCount];

    Texture *pTexture = Spool_FindTextureEntry(checksum);
    if (!pTexture) return 0;

    Sint32 Width = (Uint8)(pTexture->u3 - pTexture->u0 + 1);
    Sint32 Height = (Uint8)(pTexture->v3 - pTexture->v0 + 1);
    Sint32 x = pTexture->x;
    Sint32 y = pTexture->y;
    bool Is256Colors = (pTexture->pPalette->flags & PALETTE_256_ENTRY) != 0;

    Rect.x = x;
    Rect.y = y;
    // Video memory is addressed in units of 16 bits.
    Sint32 VRAMWidth = Is256Colors ? Width >> 1 : Width >> 2;
    Rect.w = VRAMWidth;
    Rect.h = Height;

    Uint8 *pPixels = (Uint8 *)Mem_New(Width * Height, SMALLHEAP, 1);
    for (Sint32 i = 0; i < Palette256ColorCount; i++)
        Used[i] = 0;

    StoreImage(&Rect, (unsigned long *)pPixels);
    DrawSync(0);

    if (Is256Colors)
    {
        for (Sint32 i = 0; i < Width * Height; i++)
            Used[pPixels[i]] = 1;
    }
    else
    {
        for (Sint32 i = 0; i < Width * Height; i++)
        {
            Uint8 Pixels = pPixels[i];
            Used[Pixels & 0xF] = 1;
            Used[Pixels >> 4] = 1;
        }
    }

    Sint32 NumColors = 0;
    for (Sint32 i = 0; i < Palette256ColorCount; i++)
    {
        if (Used[i]) NumColors++;
    }

    Mem_Delete(pPixels);
    return NumColors;
}

/**
 * Return the checksum of the texture on a skater's board that uses the most colors.
 *
 * A skater built by the player has the checksum of its board stored already.
 *
 * @param pBruce  Skater whose board to look at.
 * @return The texture's checksum, or zero.
 */
Uint32 Spool_GetBoardChecksum(CBruce *pBruce)
{
    if (Stats[pBruce->mSkaterType].Flags & SKATER_CUSTOM)
    {
        if (pBruce == GSkater[0]) return GCustomSkater[0]->mBoardChecksum;
        if (pBruce == GSkater[1]) return GCustomSkater[1]->mBoardChecksum;
        return 0;
    }

    Uint32 Checksums[32];
    Sint32 Region = pBruce->mRegion;
    SModel *pBoard = PSXFile_Model(PSXRegion[Region].ppModels, pBruce->TranslatedPartNumber(BOARD_ANIM_ORDER));

    Sint32 NumChecksums = 0;
    Spool_BuildChecksumList(&PSXRegion[Region], pBoard, Checksums, &NumChecksums);

    Sint32 MostColors = 0;
    Uint32 Best = 0;
    for (Sint32 i = 0; i < NumChecksums; i++)
    {
        Sint32 NumColors = Spool_CountColors(Checksums[i]);
        if (NumColors > MostColors)
        {
            MostColors = NumColors;
            Best = Checksums[i];
        }
    }
    return Best;
}

/**
 * Add an offset to every texture and palette checksum of a PSX file.
 *
 * @param pPSX  Loaded PSX file that has not been processed yet.
 * @param offset  Amount to add.
 */
void Spool_ModifyChecksums(Uint32 *pPSX, Sint32 offset)
{
    Uint32 NumModels = *PSXFile_ModelCountWord(pPSX, PSXFile_ItemCount(pPSX));
    Uint32 *p = Spool_SkipPackets(pPSX) + NumModels + 1;

    Uint32 Count = p[-1];
    for (Sint32 i = 0; i < Count; i++)
        p[i] += offset;
    p += Count;

    Count = *p++;
    for (Sint32 i = 0; i < Count; i++)
    {
        *p += offset;
        p += Palette16Words;
    }

    Count = *p++;
    for (Sint32 i = 0; i < Count; i++)
    {
        *p += offset;
        p += Palette256Words;
    }

    Uint32 NumTextures = *p++;
    for (Sint32 i = 0; i < NumTextures; i++)
    {
        PSXTexture *pTexture = (PSXTexture *)((char *)pPSX + *p++);
        pTexture->PaletteChecksum += offset;
    }
}

/**
 * Return what is added to the checksums of a player's skater, so that two players
 * with the same skater have textures of their own.
 *
 * @param player  Player number.
 * @param skater  Skater the player has.
 */
Sint32 Spool_GetChecksumOffset(Sint32 player, Sint32 skater)
{
    Sint32 Offset = player * (1 + CustomSkaterCount);

    if (Stats[skater].Flags & SKATER_CUSTOM) Offset += 1 + GetCustomSkaterSlotIndex(skater);
    return Offset;
}

/** Model checksums of the two parts of the level. */
Uint32 *EnvModelChecksums[2] = {};
