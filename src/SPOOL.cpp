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
#include "PSXFILE.h"
#include <STDDEF.H>
#include <STDIO.H>
#include <LIBGTE.H>
#include "M3DFACE.h"
#include "TEXTURE.h"
#include "SPOOLANIM.h"
#include "MEM.h"
#include "CREATE.h"
#include "PAL.h"
#include "UTILS.h"
#include "STRLIB.h"
#include <LIBGPU.H>

#include "SPOOLQUEUE.h"
#include "ENVREGIONS.h"
#include "ENVIROLIST.h"
#include "SPOOLSTATE.h"
#include "DEFAULTANIMATIONS.h"
#include "SPOOLENV.h"
#include "GPUCODES.h"
#include "IMAGEBASE.h"

/** The files that wait to be loaded: a circular queue from SpoolPos to FreePos. */
SQueue SpoolQ[QUEUESIZE] = {};
/** The PSX files in memory. An empty name marks a free slot. */
SPSXRegion PSXRegion[PSXRegionCapacity] = {};

/** Lists in the hash table of the textures, and the bits of a checksum that choose one. */
enum { TEXTUREHASHTABSIZE = 512, TEXTUREHASHTABMASK = TEXTUREHASHTABSIZE - 1 };
/** Texture entries by the low bits of their checksums, each bucket a linked list. */
Texture *TextureChecksumHashTable[TEXTUREHASHTABSIZE] = {};

/** Copies that Spool_SavePreview made of the start of each region's file. */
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
 * data pointers of the 40 PSX region slots (an empty Filename marks a free
 * slot; WhichHeap returns to the big heap), empties the 512-bucket texture checksum
 * hash table, and resets the queue positions, animation packet list, and
 * environment regions.
 */
void Spool_Init(void) {
    Sint32 i;

    for (i = 0; i < QUEUESIZE; i++)
        SpoolQ[i].Occupied = 0;

    SpoolPos = 0;
    FreePos = 0;
    for (i = 0; i < PSXRegionCapacity; i++) {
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
 * Find an unused PSX region slot: the first of the 40 slots whose Filename is
 * empty.
 *
 * @return The free slot index (0-39), or NoRegion when every slot is in use.
 */
Sint32 Spool_FreeRegion(void) {
    Sint32 freeregion = NoRegion;

    for (Sint32 i = 0; i < PSXRegionCapacity; i++) {
        if (PSXRegion[i].Filename[0] == 0) {
            freeregion = i;
            break;
        }
    }

    return freeregion;
}

/**
 * How much of a file Spool_SavePreview keeps. The names of the two functions and
 * the size are a best guess.
 */
static const Sint32 PreviewBytes = 30000;
static const Sint32 PreviewWords = PreviewBytes / sizeof(Uint32);

/**
 * Keep a copy of the start of a region's file, as it is before ProcessNewPSX
 * changes it.
 *
 * @param region  PSX region index. Its file must be at least as long as the copy.
 */
void Spool_SavePreview(Sint32 region)
{
    Uint32 *source = PSXRegion[region].pPSX;
    Uint32 *copy = (Uint32 *)Mem_New(PreviewBytes, BIGHEAP, 1);
    Memories[region] = copy;
    for (Sint32 i = 0; i < PreviewWords; i++)
        *copy++ = *source++;
}

/**
 * Put the start of a region's file back as it was, and free the copy.
 *
 * @param region  PSX region index.
 */
void Spool_RestorePreview(Sint32 region)
{
    Uint32 *dest = PSXRegion[region].pPSX;
    Uint32 *source = Memories[region];
    for (Sint32 i = 0; i < PreviewWords; i++)
        *dest++ = *source++;
    Mem_Delete(Memories[region]);
    Memories[region] = 0;
}

/**
 * Look up a model by checksum in a PSX region's model checksum table.
 *
 * @param Checksum  Model checksum to find.
 * @param Region  PSX region index.
 * @return Index of the model. Nothing is returned for a model that is missing.
 */
Uint32 Spool_GetModel(Uint32 Checksum, Sint32 Region) {
    Uint32 NumModels = PSXFile_ModelCount(PSXRegion[Region].ppModels);
    Uint32 *pChecksums = PSXRegion[Region].pModelChecksums;

    for (Uint32 i = 0; i < NumModels; i++, pChecksums++) {
        if (*pChecksums == Checksum)
            return i;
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
Item *Spool_FindEnviroItem(Uint32 Checksum) {
    Item *pItem = EnviroList;
    Sint32 Region = NoRegion;
    Uint32 *pChecksums;

    while (pItem != 0) {
        if (pItem->Region != Region) {
            Region = pItem->Region;
            pChecksums = PSXRegion[Region].pModelChecksums;
        }

        if (pChecksums[pItem->Model] == Checksum) {
            return pItem;
        }

        pItem = pItem->NextItem;
    }

    return 0;
}

/**
 * Allocate a texture entry and link it at the head of its hash bucket.
 *
 * TotalTextureUsage grows by the entry size plus 4 bytes of Mem_New overhead.
 *
 * @param checksum  Texture checksum.
 * @return The new entry, with zero usage and not yet in VRAM.
 */
Texture *NewTextureEntry(Uint32 checksum) {
    Texture *pNew = (Texture *)Mem_New(sizeof(Texture), SMALLHEAP, 1);
    TotalTextureUsage += sizeof(Texture) + MemAllocationOverhead;

    Uint32 Lower = checksum & TEXTUREHASHTABMASK;
    pNew->pNext = TextureChecksumHashTable[Lower];
    pNew->pPrevious = 0;
    TextureChecksumHashTable[Lower] = pNew;
    if (pNew->pNext)
        pNew->pNext->pPrevious = pNew;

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
void RemoveTextureEntry(Texture *pEntry) {
    Uint32 Lower;

    if (pEntry->pNext != 0) {
        pEntry->pNext->pPrevious = pEntry->pPrevious;
    }
    if (pEntry->pPrevious != 0) {
        pEntry->pPrevious->pNext = pEntry->pNext;
    }
    Lower = pEntry->Checksum & TEXTUREHASHTABMASK;
    if (pEntry == TextureChecksumHashTable[Lower]) {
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
Texture *Spool_FindTextureEntry(Uint32 checksum) {
    Texture *pSearch;

    for (pSearch = TextureChecksumHashTable[checksum & TEXTUREHASHTABMASK];
         pSearch != 0 && pSearch->Checksum != checksum;
         pSearch = pSearch->pNext) {
    }
    return pSearch;
}

/**
 * Reset the texture iterator to the first entry of hash bucket 0.
 *
 * Used with NextTexture to visit every texture entry across all 512 buckets.
 */
void GotoStartOfTextureList(void) {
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
Texture *NextTexture(void) {
    Texture *pReturnedTex;

    if (HashIndex >= TEXTUREHASHTABSIZE)
        return 0;

    pReturnedTex = pCurrentTex;
    if (pReturnedTex != 0) {
        pCurrentTex = pReturnedTex->pNext;
        return pReturnedTex;
    }

    // The bucket is used up: go on to the next one that holds a texture.
    do {
        HashIndex++;
        pCurrentTex = TextureChecksumHashTable[HashIndex];
        if (HashIndex >= TEXTUREHASHTABSIZE)
            return 0;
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
Uint32 *Spool_SkipPackets(Uint32 *pPSX) {
    Uint32 *pPacket = PSXFile_Packets(pPSX);
    while (pPacket[PSXPacket_Type] != PK_END) {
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
void DecrementTextureUsage(Sint32 region) {
    Uint32 *pPSX = PSXRegion[region].pPSX;

    // Animation-only regions have no texture references to release.
    if (PSXRegion[region].Usable == RegionAnimationsOnly) return;

    Uint32 *pNumModels =
        PSXFile_ModelCountWord(pPSX, PSXFile_ItemCount(pPSX));
    Uint32 NumModels = *pNumModels;
    pPSX = Spool_SkipPackets(pPSX);
    Uint32 *ChecksumTable = pPSX + (NumModels + 1);
    Uint32 NumChecksums = ChecksumTable[-1];
    for (Sint32 i = 0; i < NumChecksums; i++)
        ((Texture *)ChecksumTable[i])->Usage--;
}

/**
 * Free every texture that is in VRAM but no longer used by any PSX region.
 *
 * For each such texture: release its palette reference, return its VRAM
 * rectangle to the packer, and remove its entry from the hash table.
 */
void Spool_RemoveUnusedTextures(void) {
    Texture *pTex;

    GotoStartOfTextureList();
    while ((pTex = NextTexture()) != 0) {
        if (pTex->InVRAM != 0 && pTex->Usage == 0) {
            pTex->pPalette->Usage--;
            Pack_Unpack(pTex->x, pTex->y);
            RemoveTextureEntry(pTex);
        }
    }
}

/** Request aligned placement when packing this texture into VRAM. */
enum { PSXTexture_Aligned = 1 };

/**
 * Prepare a PSX file that has just been loaded into a region slot.
 *
 *  1. Convert the model table's file-relative offsets into pointers.
 *  2. Replace each texture checksum in the file's texture table with its
 *     Texture entry, creating entries as needed, and count the reference.
 *  3. In every textured face (flag bit 0), replace the texture index in face
 *     word 4 with the resolved Texture entry.
 *  4. Remove textures and palettes no longer used by any region.
 *  5. Load the file's 16-color palettes (9 words each: checksum and 8 color
 *     words) and 256-color palettes (129 words each: checksum and 128 color
 *     words) that are not already loaded.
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
 *  9. If an animation packet was found, shrink the allocation to end just after
 *     the packet chain. Mark the region usable.
 *
 * @param region  PSX region index.
 */
void ProcessNewPSX(Sint32 region) {
    Uint32 *pPSX;
    Sint32 NumItems;
    SModel **ppModels;
    Uint32 NumModels;
    Uint32 *ChecksumTable;
    Uint32 NumChecksums;
    Uint32 GeometryAndTableSize;
    Uint32 *pPaletteInfo;
    Uint32 Num16CPalettes;
    Uint32 Num256CPalettes;
    Uint32 *pPacket;
    Sint32 AnimPacketFound;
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

    PSXRegion[region].pModelChecksums = Spool_SkipPackets(pPSX);
    ChecksumTable = PSXRegion[region].pModelChecksums + NumModels + 1;
    NumChecksums = ChecksumTable[-1];
    for (Sint32 i = 0; i < NumChecksums; i++) {
        Texture *pTextureEntry = Spool_FindTextureEntry(ChecksumTable[i]);
        if (pTextureEntry == 0)
            pTextureEntry = NewTextureEntry(ChecksumTable[i]);
        pTextureEntry->Usage++;
        ChecksumTable[i] = (Uint32)pTextureEntry;
    }

    for (Sint32 m = 0; m < NumModels; m++) {
        SModel *pModel = ppModels[m];
        Uint32 NumVertices = pModel->NumVertices;
        Uint32 NumNormals = pModel->NumNormals;
        Uint32 NumFaces = pModel->NumFaces;
        Uint32 *pFace = M3dFace_First(pModel->Vertices + NumVertices, NumNormals);

        for (Sint32 j = 0; j < NumFaces; j++) {
            if (*pFace & FACEFLAGS_TEXTURED) {
                M3dFace_TexturedPacket(pFace).texture.Rel.Checksum =
                    ChecksumTable[M3dFace_TexturedPacket(pFace).texture.Rel.Checksum];
            }
            pFace += FACELEN(*pFace);
        }
    }

    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();

    // The checksums of the models follow the packets, then the number of textures
    // and their checksums.
    GeometryAndTableSize = (char *)Spool_SkipPackets(pPSX) - (char *)pPSX +
        NumModels * sizeof(Uint32) + sizeof(Uint32) + NumChecksums * sizeof(Uint32);
    pPaletteInfo = (Uint32 *)((char *)pPSX + GeometryAndTableSize);

    Num16CPalettes = *pPaletteInfo++;
    for (Sint32 i = 0; i < Num16CPalettes; i++) {
        if (Pal_FindPaletteEntry(*pPaletteInfo) == 0)
            Pal_LoadPalette(*pPaletteInfo, pPaletteInfo + 1, PALETTE_16_ENTRY, 1);
        pPaletteInfo += Palette16Words;
    }

    Num256CPalettes = *pPaletteInfo++;
    for (Sint32 i = 0; i < Num256CPalettes; i++) {
        if (Pal_FindPaletteEntry(*pPaletteInfo) == 0)
            Pal_LoadPalette(*pPaletteInfo, pPaletteInfo + 1, PALETTE_256_ENTRY, 1);
        pPaletteInfo += Palette256Words;
    }

    Pack_NoBottom = 0;
    Pack_NoRight = 0;
    if (PSXRegion[region].Filename[0] == 'b' &&
        PSXRegion[region].Filename[1] == 'i' &&
        PSXRegion[region].Filename[2] == 't' &&
        PSXRegion[region].Filename[3] == 's' &&
        PSXRegion[region].Filename[4] == 0) {
        Pack_NoBottom = 1;
        Pack_NoRight = 1;
    }

    PSXRegion[region].TexturesInRAM = 1;
    Spool_LoadTexturesToVRAM(region, 0);
    Pack_NoBottom = 0;
    Pack_NoRight = 0;

    if (PSXRegion[region].KeepTexturesInRAM == 0) {
        Mem_Shrink(pPSX, GeometryAndTableSize);
        PSXRegion[region].TexturesInRAM = 0;
        PSXRegion[region].Size = GeometryAndTableSize;
    }

    AnimPacketFound = 0;
    M3dInit_ParsePSX(region);
    PSXRegion[region].IsSuper = 0;
    PSXRegion[region].pTexWibData = 0;
    PSXRegion[region].pColourPulseData = 0;

    pPacket = PSXFile_Packets(pPSX);
    while ((PacketType = *pPacket) != PK_END) {
        pPacket++;
        Sint32 NumBytes = *pPacket++;

        switch (PacketType) {
            Sint32 EnvIndex;
        case PK_ZONE:
            EnvIndex = Spool_GetEnvIndex(region);
            M3dZone_SetZone(EnvIndex, pPacket);
            break;
        case PK_ANIMATIONINFO:
            PreProcessAnimPacket(pPSX, pPacket);
            AnimPacketFound = 1;
            break;
        case PK_3DANIM:
        case PK_COMPRESSED3DANIM:
            PSXRegion[region].pAnimFile = pPacket;
            PSXRegion[region].IsSuper = 1;
            break;
        case PK_VERTEXCOLOURS:
            PSXRegion[region].pColourTable = pPacket;
            break;
        case PK_TEXTUREWIBBLE:
            PSXRegion[region].pTexWibData = pPacket;
            M3dInit_FlagZeroWibbles((STexWibItemInfo *)pPacket);
            pCurrentTexWibPacket = pPacket - PSXPacket_HeaderWords;
            break;
        case PK_COLOURPULSE:
            PSXRegion[region].pColourPulseData = pPacket;
            break;
        case PK_HIERARCHY:
            PSXRegion[region].pHierarchy = (Uint16 *)pPacket;
            break;
        }
        pPacket = (Uint32 *)((char *)pPacket + NumBytes);
    }

    if (AnimPacketFound) {
        pPacket++;
        Mem_Shrink(pPSX, (char *)pPacket - (char *)pPSX);
        PSXRegion[region].Size = (char *)pPacket - (char *)pPSX;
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
void AttachNewEnviro(Sint32 region) {
    if (EnviroList == 0) {
        EnviroList = PSXFile_Items(PSXRegion[region].pPSX);
    } else {
        Item *pScan;
        Item *pStart = PSXFile_Items(PSXRegion[region].pPSX);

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
 * When Create_ProcessingSourcePSX reports a source PSX in progress,
 * Create_SaveTextures runs first.
 *
 * @param Region  PSX region index.
 * @param defrag  Whether to defragment texture memory before loading.
 */
void Spool_LoadTexturesToVRAM(Sint32 Region, Sint32 defrag) {
    Uint32 *pPSX;
    Uint32 *pStuff;
    Sint32 NumModels;
    Sint32 Temp;
    Texture **TextureLookup;
    Uint32 *pTextureInfo;
    Uint32 NumTextures;

    if (defrag)
        Pack_DefragmentFully();
    if (Create_ProcessingSourcePSX())
        Create_SaveTextures();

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

    for (Sint32 i = 0; i < NumTextures; i++) {
        Uint32 *pTexture = (Uint32 *)((char *)pPSX + *pTextureInfo);
        Uint32 Flags = pTexture[PSXTexture_Flags];
        Uint32 NumColours = pTexture[PSXTexture_NumColors];
        Uint32 PaletteChecksum = pTexture[PSXTexture_PaletteChecksum];
        Uint32 TextureIndex = pTexture[PSXTexture_TextureIndex];
        Texture *pTextureEntry = TextureLookup[TextureIndex];
        pTextureInfo++;

        if (pTextureEntry != 0) {
            S_Pal *pPal = Pal_FindPaletteEntry(PaletteChecksum);

            if (pTextureEntry->InVRAM == 0) {
                if (pTextureEntry->Checksum == ReflectionMapTextureChecksum)
                    Flags |= PSXTexture_Aligned;
                if (pTextureEntry->Checksum == SmokeJetTextureChecksum)
                    Flags |= PSXTexture_Aligned;

                Uint16 Width = pTexture[PSXTexture_Dimensions];
                Uint16 Height = pTexture[PSXTexture_Dimensions] >> 16;
                Uint32 *pTextureData = pTexture + PSXTexture_HeaderWords;
                Sint32 x;
                Sint32 y;

                if (NumColours == Palette256ColorCount) {
                    Sint32 AlignedWidth = (Width + 1) & ~1;
                    RECT rec;
                    Pack_Pack(
                        PackInPage, AlignedWidth, Height, &x, &y, 8,
                        (Flags & PSXTexture_Aligned) ? PackAligned : PackAnywhere,
                        pTextureEntry->Checksum);
                    pTextureEntry->x = x;
                    pTextureEntry->y = y;
                    rec.x = x;
                    rec.y = y;
                    rec.w = AlignedWidth / 2;
                    rec.h = Height;

                    Uint8 remap = pPal->RemapIndex;
                    if (remap != 0) {
                        Sint32 Size = Width * Height;
                        Uint8 *pRemap = (Uint8 *)pTextureData;
                        for (Sint32 i = 0; i < Size; i++, pRemap++) {
                            Uint8 x = *pRemap;
                            if (x == 0)
                                *pRemap = remap;
                            else if (x == remap)
                                *pRemap = 0;
                        }
                    }
                    LoadImage(&rec, (unsigned long *)pTextureData);
                }

                if (NumColours == Palette16ColorCount) {
                    Sint32 AlignedWidth = (Width + 3) & ~3;
                    RECT rec;
                    Pack_Pack(
                        PackInPage, AlignedWidth, Height, &x, &y, 4,
                        (Flags & PSXTexture_Aligned) ? PackAligned : PackAnywhere,
                        pTextureEntry->Checksum);
                    pTextureEntry->x = x;
                    pTextureEntry->y = y;

                    Uint8 remap = pPal->RemapIndex;
                    if (remap != 0) {
                        Sint32 Size = Width * Height / 2;
                        Uint8 hi = remap << 4;
                        Uint8 lo = remap;
                        Uint8 *pRemap = (Uint8 *)pTextureData;
                        for (Sint32 i = 0; i < Size; i++, pRemap++) {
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
                            if (x != y)
                                *pRemap = x;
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
                pTextureEntry->TexWin = TEXTURE_WINDOW_COMMAND |
                    ((pTextureEntry->v0 & 0xF8) << 12) |
                    ((pTextureEntry->u0 & 0xF8) << 7) |
                    ((-Height & 0xF8) << 2) |
                    ((-Width & 0xF8) >> 3);
                pTextureEntry->InVRAM = 1;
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
void DetachOldEnviro(Uint8 index) {
    Item *pThisStart;
    Item *pOtherStart;
    Item *pScan;

    pTexWibPacket[index] = 0;
    pThisStart = PSXFile_Items(PSXRegion[EnvRegions[index]].pPSX);
    pOtherStart = 0;

    if (EnvRegions[index ^ 1] != NoRegion) {
        pOtherStart = PSXFile_Items(PSXRegion[EnvRegions[index ^ 1]].pPSX);
    }

    if (pOtherStart == 0) {
        EnviroList = 0;
    } else if (pThisStart == EnviroList) {
        EnviroList = pOtherStart;
    } else {
        pScan = pOtherStart;
        while (pScan->NextItem != pThisStart) {
            pScan = pScan->NextItem;
        }
        pScan->NextItem = 0;
    }
}

/**
 * Find a PSX region slot by name, comparing the whole name with
 * Utils_CompareStrings against each of the 40 slots' Filename.
 *
 * @param pName  Region name to find.
 * @return The matching region index, or NoRegion when no name matches.
 */
Sint32 Spool_FindRegion(char *pName) {
    for (Sint32 i = 0; i < PSXRegionCapacity; i++) {
        if (Utils_CompareStrings(pName, PSXRegion[i].Filename, CompareWholeString))
            return i;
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
void Spool_ClearPSX(char *pName) {
    Sint32 Region = Spool_FindRegion(pName);
    if (PSXRegion[Region].Usable != RegionEmpty)
        ClearRegion(Spool_FindRegion(pName), 1, 0);
}

/**
 * Clear every unprotected PSX region.
 *
 * Waits for pending spool I/O, clears the environment regions, clears each
 * region whose Protected flag is zero, then removes unused textures.
 */
void Spool_ClearAllPSXs(void) {
    Spool_Sync();
    Spool_ClearEnvironmentRegions();
    for (Sint32 i = 0; i < PSXRegionCapacity; i++) {
        if (PSXRegion[i].Protected == 0) {
            ClearRegion(i, 1, 0);
        }
    }
    Spool_RemoveUnusedTextures();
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
void ClearRegion(Sint32 Region, Sint32 cleanuptextures, Sint32 KeepInMemory) {
    if (Region == NoRegion) return;
    if (PSXRegion[Region].Filename[0] == 0) return;

    if (PSXRegion[Region].Usable == RegionAnimationsOnly) {
        Mem_Delete(PSXRegion[Region].pPSX);
        PSXRegion[Region].pPSX = 0;
        PSXRegion[Region].Filename[0] = 0;
        return;
    }

    DecrementTextureUsage(Region);
    if (KeepInMemory == 0) {
        Sint32 EnvIndex;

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
        if (EnvIndex != NoEnvIndex) {
            M3dZone_FreePSX(EnvIndex);
            DetachOldEnviro(EnvIndex);
            EnvRegions[EnvIndex] = NoRegion;
        }

        Mem_Delete(PSXRegion[Region].pPSX);
        PSXRegion[Region].pPSX = 0;
    }
    if (cleanuptextures != 0) {
        Spool_RemoveUnusedTextures();
        Pal_RemoveUnusedPalettes();
    }
}

/**
 * Clear both environment regions, reset EnvRegions to NoRegion, remove unused
 * textures, and reset OtherEnvIndex.
 */
void Spool_ClearEnvironmentRegions(void) {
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
 * The texture table follows the last packet. Resolve each frame's texture
 * index in place, let the texture add to what is behind it and extend its UV
 * coordinates.
 *
 * @param pPSX  Loaded PSX file containing the packet.
 * @param pPacket  Animation packet data, following its tag and size words.
 */
void PreProcessAnimPacket(Uint32 *pPSX, Uint32 *pPacket) {
    Texture **pTextures = (Texture **)(Spool_SkipPackets(pPSX) + 1);
    SAnimPacket *pNewAnimPacket = (SAnimPacket *)Mem_New(sizeof(SAnimPacket), SMALLHEAP, 1);
    pNewAnimPacket->pPacket = pPacket;
    pNewAnimPacket->pNext = AnimPackets;
    AnimPackets = pNewAnimPacket;

    Uint32 NumAnims = *pPacket++;
    for (Uint32 i = 0; i < NumAnims; ++i) {
        pPacket += AnimNameWords;
        Uint32 NumFrames = *pPacket++;
        for (Uint32 j = 0; j < NumFrames; ++j) {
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
SAnimFrame *Spool_FindAnim(char *pName) {
    SAnimFrame *pAnim = 0;
    SAnimPacket *pPacketInfo = AnimPackets;

    while (pPacketInfo != 0) {
        Uint32 NumAnims = *pPacketInfo->pPacket;
        char *pAnimName = (char *)(pPacketInfo->pPacket + 1);
        Sint32 found = 0;

        for (Sint32 i = 0; i < NumAnims; i++) {
            char lettera;
            char letterb;
            char *pA = pName;
            char *pB = pAnimName;
            Sint32 count;
            Uint32 NumFrames;

            lettera = *pA & AnimLetterMask;
            letterb = *pB & AnimLetterMask;
            count = 0;
            while (lettera == letterb && lettera && letterb && count < AnimNameBytes) {
                ++pA;
                ++pB;
                lettera = *pA & AnimLetterMask;
                letterb = *pB & AnimLetterMask;
                ++count;
            }

            if ((lettera == 0 && letterb == 0) || count == AnimNameBytes) {
                found = 1;
                break;
            }

            NumFrames =
                ((const SpriteAnimationHeader *)pAnimName)->NumFrames;
            pAnimName += sizeof(SpriteAnimationHeader) + NumFrames * sizeof(SAnimFrame);
        }

        if (found != 0) {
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
void LoadNameExt(char *Name, char *Ext) {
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
 *        FILE_ENVPSX for a part of the level, or FILE_PSX_NOPROCESS to load the
 *        file without processing it.
 * @param KeepTextures Whether the region keeps its texture data in RAM after
 *        the textures are uploaded.
 * @param WhichHeap Heap selector stored on the allocated region.
 * @return The existing or newly allocated PSX region index.
 */
Sint32 Spool_PSX(char *Name, Sint32 IsEnviro, Sint32 KeepTextures, Sint32 WhichHeap) {
    Sint32 freeregion;

    for (Sint32 i = 0; i < PSXRegionCapacity; i++) {
        if ((PSXRegion[i].Filename[0] != '\0') &&
            (Utils_CompareStrings(Name, PSXRegion[i].Filename, CompareWholeString) != 0)) {
            return i;
        }
    }

    for (Sint32 i = 0; i < QUEUESIZE; i++) {
        if (SpoolQ[i].Occupied != 0) {
            char *pQName = SpoolQ[i].Name;
            char *pPSXName = Name;
            Sint32 Identical = 1;
            while (*pPSXName != '\0') {
                if (*pPSXName != *pQName) {
                    Identical = 0;
                    break;
                }
                ++pPSXName;
                ++pQName;
            }
            // A matching prefix must extend to the start of the file extension.
            if (Identical && *pQName != '.')
                Identical = 0;
            if (Identical) {
                return SpoolQ[i].Region;
            }
        }
    }

    freeregion = Spool_FreeRegion();

    if ((IsEnviro == FILE_PSX) || (IsEnviro == FILE_PSX_NOPROCESS)) {
        char *pNew = Name;
        char *pDest = PSXRegion[freeregion].Filename;
        Sint32 c;
        for (c = 0; (*pNew != '\0') && (c < PSXRegionNameSize); c++) {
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
Sint32 Spool_GetEnvIndex(Sint32 region) {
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
void Spool_Continue(void) {
    /** What is done next with the file at the front of the queue. */
    static Sint32 SpoolMode = SPOOL_STARTLOAD;
    SQueue *Q = &SpoolQ[SpoolPos];

    if (Q->Occupied != 0) {
        switch (SpoolMode) {
        case SPOOL_STARTLOAD:
            Sint32 FileSize;
            FileSize = FileIO_Open(Q->Name);
            switch (Q->FileType) {
            case FILE_ENVPSX:
                if (EnvRegions[0] != NoRegion && EnvRegions[1] != NoRegion) {
                    Q->Region = EnvRegions[OtherEnvIndex];
                    ClearRegion(Q->Region, 0, 0);
                    EnvRegions[OtherEnvIndex] = Q->Region;
                } else if (EnvRegions[0] == NoRegion) {
                    EnvRegions[0] = Q->Region;
                } else {
                    EnvRegions[1] = Q->Region;
                }

                char *pNew;
                char *pDest;
                Sint32 c;
                pNew = Q->Name;
                pDest = PSXRegion[Q->Region].Filename;
                for (c = 0; *pNew != '.' && c < PSXRegionNameSize; ++c)
                    *pDest++ = *pNew++;
                *pDest = '\0';

                PSXRegion[Q->Region].pPSX =
                    (Uint32 *)Mem_New(
                        FileSize, PSXRegion[Q->Region].WhichHeap, 1);
                PSXRegion[Q->Region].Size = FileSize;
                FileIO_Load(PSXRegion[Q->Region].pPSX);
                break;

            case FILE_PSX:
            case FILE_PSX_NOPROCESS:
                if (Create_ProcessingBuildPSX() ||
                    Create_ProcessingSourcePSX()) {
                    // Keep 30 KB of the small heap free from the file.
                    Uint32 *Temp = (Uint32 *)Mem_New(30 * 1024, SMALLHEAP, 1);
                    PSXRegion[Q->Region].pPSX =
                        (Uint32 *)Mem_New(
                            FileSize, PSXRegion[Q->Region].WhichHeap, 1);
                    PSXRegion[Q->Region].Size = FileSize;
                    Mem_Delete(Temp);
                } else {
                    PSXRegion[Q->Region].pPSX =
                        (Uint32 *)Mem_New(
                            FileSize, PSXRegion[Q->Region].WhichHeap, 1);
                    PSXRegion[Q->Region].Size = FileSize;
                }
                FileIO_Load(PSXRegion[Q->Region].pPSX);
                break;
            }

            SpoolMode = SPOOL_LOADING;
            PSXRegion[Q->Region].KeepTexturesInRAM = Q->KeepTextures;
            break;

        case SPOOL_LOADING:
            if (Loading == 0)
                SpoolMode = SPOOL_PROCESSING;
            break;

        case SPOOL_PROCESSING:
            switch (Q->FileType) {
            case FILE_ENVPSX:
                ProcessNewPSX(Q->Region);
                AttachNewEnviro(Q->Region);
                EnvModelChecksums[Spool_GetEnvIndex(Q->Region)] =
                    Spool_SkipPackets(PSXRegion[Q->Region].pPSX);
                break;
            case FILE_PSX:
                ProcessNewPSX(Q->Region);
                break;
            case FILE_PSX_NOPROCESS:
                break;
            }

            Q->Occupied = 0;
            SpoolMode = SPOOL_STARTLOAD;
            SpoolPos = (SpoolPos + 1) % QUEUESIZE;
            break;
        }
    }
}

/**
 * Block until all pending spool I/O completes, polling Spool_Continue and
 * FileIO_Continue while Loading is set or the current queue entry is occupied.
 */
void Spool_Sync(void) {
    while (Loading != 0 || SpoolQ[SpoolPos].Occupied != 0) {
        Spool_Continue();
        FileIO_Continue();
    }
}

/**
 * Check the same two conditions as Spool_Sync without advancing either queue.
 * Only the credits' skaters use it, and the demo has neither. It is a best
 * guess, with its name.
 */
bool Spool_Busy(void)
{
    return Loading != 0 || SpoolQ[SpoolPos].Occupied != 0;
}

/**
 * Strip a loaded model region's packet data.
 *
 * Terminates the packet chain at its first packet, copies the first NumParts
 * model checksums and the texture table down directly after the terminator,
 * points pModelChecksums at the copy, and shrinks the allocation to fit.
 *
 * @param Region  PSX region index.
 */
void Spool_StripAnim(Sint32 Region) {
    char *pPSX = (char *)PSXRegion[Region].pPSX;
    char *pAnim = (char *)PSXFile_Packets((Uint32 *)pPSX);
    Uint32 *pStuff = Spool_SkipPackets((Uint32 *)pPSX);
    Sint32 NumModels = PSXRegion[Region].NumParts;

    // The model checksums follow the new end of the packet chain.
    Uint32 *pDest = (Uint32 *)pAnim;
    *pDest++ = PK_END;
    PSXRegion[Region].pModelChecksums = pDest;
    for (Sint32 i = 0; i < NumModels; i++)
        *pDest++ = *pStuff++;

    // The texture table starts with its entry count.
    Sint32 NumTextures = *pStuff++;
    *pDest++ = NumTextures;
    for (Sint32 i = 0; i < NumTextures; i++)
        *pDest++ = *pStuff++;

    Sint32 NewModelLen = (char *)pDest - pPSX;
    Mem_Shrink(pPSX, NewModelLen);
    PSXRegion[Region].Size = NewModelLen;
}

/**
 * Compact an animation region, keeping only the listed animations.
 *
 * Release the region's textures and move the animation packet after the PSX
 * file header. Update offsets for retained clips and clear the other directory
 * entries. Append the hierarchy, shrink the allocation and report its size.
 * Regions already marked as reduced (RegionAnimationsOnly) are left alone.
 *
 * @param AnimRegion Region whose animation file is compacted.
 * @param pAnimationList  Two lists of animation indices to keep, one after
 *        the other, each closed by EndOfAnimations.
 */
void Spool_StripModel(Sint32 AnimRegion, Sint16 *pAnimationList) {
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

    if (PSXRegion[AnimRegion].Usable == RegionAnimationsOnly)
        return;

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
    for (Sint32 i = 0; i < NumAnims; i++) {
        pAnimPSX[i * AnimEntry_Words + AnimEntry_DataOffset] =
            pAnimAnim[i * AnimEntry_Words + AnimEntry_DataOffset];
        pAnimPSX[i * AnimEntry_Words + AnimEntry_FrameInfo] =
            pAnimAnim[i * AnimEntry_Words + AnimEntry_FrameInfo];
    }

    // The two lists are terminated separately.
    pDA = pAnimationList;
    for (Sint32 i = 0; i < MAXDEFAULTANIM; i++) {
        AnimUsed[i] = 0;
    }
    while (*pDA != EndOfAnimations) {
        AnimUsed[*pDA] = 1;
        pDA++;
    }
    pDA++;
    while (*pDA != EndOfAnimations) {
        AnimUsed[*pDA] = 1;
        pDA++;
    }

    // Offsets are relative to the animation count, one word before each directory.
    for (Sint32 i = 0; i < NumAnims; i++) {
        char *pNextSource;
        Sint32 entry = i * AnimEntry_Words;

        if (i == NumAnims - 1) {
            // This end pointer includes the hierarchy header in the last clip.
            pNextSource = (char *)pAnimHierarchy;
        } else {
            pNextSource = (char *)(pAnimAnim - AnimFile_HeaderWords) +
                pAnimPSX[entry + AnimEntry_Words + AnimEntry_DataOffset];
        }

        if (AnimUsed[i] == 0) {
            pSourceBytes = pNextSource;
            pAnimPSX[entry + AnimEntry_DataOffset] = 0;
            pAnimPSX[entry + AnimEntry_FrameInfo] = 0;
        } else {
            pAnimPSX[entry + AnimEntry_DataOffset] =
                pDestBytes - (char *)pAnimPSX +
                AnimFile_HeaderWords * sizeof(Uint32);
            while (pSourceBytes < pNextSource) {
                *pDestBytes++ = *pSourceBytes++;
            }
        }
    }

    // The hierarchy begins on the next word boundary.
    pAnimPSX = (Uint32 *)(((Uint32)pDestBytes + 3) & ~3);
    PSXRegion[AnimRegion].pHierarchy = (Uint16 *)pAnimPSX;

    for (Sint32 i = 0; i < HierarchyLen / 4; i++) {
        *pAnimPSX++ = *pAnimHierarchy++;
    }

    NewLen = (char *)pAnimPSX - (char *)PSXRegion[AnimRegion].pPSX;
    Mem_Shrink(PSXRegion[AnimRegion].pPSX, NewLen);
    PSXRegion[AnimRegion].Size = NewLen;
    printf("Shrinking animation %s.psx to %d\n",
        PSXRegion[AnimRegion].Filename, NewLen);
}

/**
 * Load a skater from a model file and a separate animation file, reducing
 * both.
 *
 * The model file is loaded and stripped with Spool_StripAnim. The animation
 * file is loaded, the extra skater animations are added, and it is compacted
 * to DefaultAnimations with Spool_StripModel. The model region then takes the
 * animation region's hierarchy and animation file; the animation region
 * shares the model table and is marked reduced (Usable == RegionAnimationsOnly).
 *
 * @param modelFile Skater model filename, without extension.
 * @param animFile Skater animation filename, without extension.
 * @return The model region index.
 */
Sint32 Spool_GetReducedSkater(char *modelFile, char *animFile) {
    Sint32 ModelRegion;
    Sint32 AnimRegion;

    ModelRegion = Spool_PSX(modelFile, FILE_PSX, 0, BIGHEAP);
    Spool_Sync();
    Spool_StripAnim(ModelRegion);

    AnimRegion = Spool_PSX(animFile, FILE_PSX, 0, BIGHEAP);
    Spool_Sync();
    ExtraAnims_AddSkatersAnims();
    Spool_StripModel(AnimRegion, DefaultAnimations);

    PSXRegion[ModelRegion].pHierarchy = PSXRegion[AnimRegion].pHierarchy;
    PSXRegion[ModelRegion].pAnimFile = PSXRegion[AnimRegion].pAnimFile;
    PSXRegion[AnimRegion].ppModels = PSXRegion[ModelRegion].ppModels;
    PSXRegion[AnimRegion].Usable = RegionAnimationsOnly;
    return ModelRegion;
}

/**
 * Load a PSH file and collect the part names it lists.
 *
 * Each line that names a part reads "<pPSHName>part_<partName> ...". The parser
 * lower-cases the file, finds every "<pPSHName>part_", stores where the text from
 * the next '_' starts, ends it at the next white space and goes on with the next
 * line.
 *
 * @param pPSHName  Base name of the PSH file, e.g. "boston".
 * @param pHierarchyArray  Receives a pointer to each part name found.
 * @param pPartCount  Receives the number of part names found.
 * @param maxPartNames  Maximum number of part names (unused).
 * @return The loaded PSH buffer, which the part names point into; the caller
 *         owns it.
 */
char *Spool_LoadPSH(
    char *pPSHName, char **pHierarchyArray, Sint32 *pPartCount,
    Sint32 maxPartNames)
{
    char filename[16];
    char prefixString[16];
    char *pData;
    Sint32 prefixStringLength;
    char *p;

    sprintf(filename, "%s.psh", pPSHName);
    sprintf(prefixString, "%spart_", pPSHName);
    LowerCase(prefixString);

    pData = FileIO_OpenLoad(filename);
    pData[FileIO_Size - 1] = 0;
    LowerCase(pData);

    *pPartCount = 0;
    prefixStringLength = strlen(prefixString);

    p = pData;
    while (*p != 0) {
        p = strstr(p, prefixString);
        if (p == 0)
            break;
        p += prefixStringLength;

        while (*p != '_')
            p++;
        pHierarchyArray[*pPartCount] = p;

        while (!WhiteSpace(p))
            p++;
        *p++ = 0;

        // Go on to the end of the line.
        while (*p != '\n')
            p++;

        (*pPartCount)++;
    }
    return pData;
}

/** Model checksums of the two parts of the level. */
Uint32 *EnvModelChecksums[2] = {};
