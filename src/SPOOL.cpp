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
#include "SMODEL.h"
#include "M3DFACE.h"
#include "TEXTURE.h"
#include "SPOOLANIM.h"
#include "MEM.h"
#include "CREATE.h"
#include "PAL.h"
#include "UTILS.h"
#include "STRLIB.h"
#include <LIBGPU.H>

/**
 * Spool queue, PSX region slots, texture checksum hash table, per-region
 * memory records, and the environment and queue position.
 */
#include "SPOOLQUEUE.h"
#include "ENVREGIONS.h"
#include "ENVIROLIST.h"
#include "SPOOLSTATE.h"

// Default skater animation index lists used by Spool_GetReducedSkater.
#include "DEFAULTANIMATIONS.h"
#include "SPOOLENV.h"

SQueue SpoolQ[SpoolQueueCapacity] = {};
SPSXRegion PSXRegion[PSXRegionCapacity] = {};
enum { TextureBucketCount = 512, TextureBucketMask = TextureBucketCount - 1 };
Texture *TextureChecksumHashTable[TextureBucketCount] = {};
Uint32 *Memories[PSXRegionCapacity] = {};

Sint32 EnvRegions[2] = {-1, -1};
static Uint32 *pCurrentTexWibPacket = 0;
Uint32 *pTexWibPacket[2] = {};
Item *EnviroList = 0;
Sint32 OtherEnvIndex = 0;
Sint32 SpoolPos = 0;
static Sint32 FreePos = 0;
SAnimPacket *AnimPackets = 0;
Sint32 TotalTextureUsage = 0;

static Sint32 HashIndex;
static Texture *pCurrentTex;

// Prototypes
Texture *NewTextureEntry(Uint32 checksum);
void RemoveTextureEntry(Texture *texEntry);
void GotoStartOfTextureList(void);
Texture *NextTexture(void);
void AttachNewEnviro(Sint32 region);
void Spool_LoadTexturesToVRAM(Sint32 Region, Sint32 defrag);
void DetachOldEnviro(Uint8 index);
void PreProcessAnimPacket(Uint32 * pPSX, Uint32 * pPacket);
void LoadNameExt(char *Name, char *Ext);

// Functions

/**
 * Reset the spool system at startup or on a level change.
 *
 * Marks all 20 spool queue entries unoccupied, resets the names, flags and
 * data pointers of the 40 PSX region slots (an empty Filename marks a free
 * slot; WhichHeap returns to heap 1), empties the 512-bucket texture checksum hash table, and resets the
 * queue positions, animation packet list, and environment regions.
 */
void Spool_Init(void) {
    Sint32 i;

    for (i = 0; i < SpoolQueueCapacity; i++)
        SpoolQ[i].Occupied = 0;

    SpoolPos = 0;
    FreePos = 0;
    for (i = 0; i < PSXRegionCapacity; i++) {
        PSXRegion[i].Filename[0] = 0;
        PSXRegion[i].Protected = 0;
        PSXRegion[i].Usable = 0;
        PSXRegion[i].ppModels = 0;
        PSXRegion[i].pPSX = 0;
        PSXRegion[i].pAnimFile = 0;
        PSXRegion[i].pHierarchy = 0;
        PSXRegion[i].pColourPulseData = 0;
        PSXRegion[i].pTexWibData = 0;
        PSXRegion[i].pHooks = 0;
        PSXRegion[i].TexturesInRAM = 0;
        PSXRegion[i].KeepTexturesInRAM = 0;
        PSXRegion[i].WhichHeap = 1;
    }

    for (i = 0; i < TextureBucketCount; i++)
        TextureChecksumHashTable[i] = 0;

    AnimPackets = 0;
    EnvRegions[0] = -1;
    EnvRegions[1] = -1;
    EnviroList = 0;
    OtherEnvIndex = 0;
}

/**
 * Find an unused PSX region slot: the first of the 40 slots whose Filename is
 * empty.
 *
 * @return The free slot index (0-39), or -1 when every slot is in use.
 */
Sint32 Spool_FreeRegion(void) {
    Sint32 freeregion = -1;

    for (Sint32 i = 0; i < PSXRegionCapacity; i++) {
        if (PSXRegion[i].Filename[0] == 0) {
            freeregion = i;
            break;
        }
    }

    return freeregion;
}

/**
 * The first game's skater preview saves the first 30,000 bytes of each
 * raw model before processing it. Both helper names and the retained
 * size are inferred for March. The caller owns a full-sized model.
 */
static const Sint32 PreviewBytes = 30000;
static const Sint32 PreviewWords = PreviewBytes / sizeof(Uint32);

/** Save a region's original model data before applying runtime fixups. */
void Spool_SavePreview(Sint32 region)
{
    const Uint32 *source = PSXRegion[region].pPSX;
    Uint32 *copy = (Uint32 *)Mem_New(PreviewBytes, BigHeap, 1);
    Memories[region] = copy;
    for (Sint32 i = 0; i < PreviewWords; ++i)
        *copy++ = *source++;
}

/** Undo the preview's fixups and release the saved copy. */
void Spool_RestorePreview(Sint32 region)
{
    Uint32 *dest = PSXRegion[region].pPSX;
    const Uint32 *source = Memories[region];
    for (Sint32 i = 0; i < PreviewWords; ++i)
        *dest++ = *source++;
    Mem_Delete(Memories[region]);
    Memories[region] = 0;
}

/**
 * Look up a model by checksum in a PSX region's model checksum table.
 *
 * @param Checksum  Model checksum to find.
 * @param Region  PSX region index.
 * @return Index of the matching model. The function has no return statement
 *         for an absent checksum, so callers must pass a model the region has.
 */
Uint32 Spool_GetModel(Uint32 Checksum, Sint32 Region) {
    Uint32 NumModels;
    Uint32 *pChecksums;
    Uint32 i;

    NumModels = PSXFile_ModelCount(PSXRegion[Region].ppModels);
    pChecksums = PSXRegion[Region].pModelChecksums;
    for (i = 0; i < NumModels; ++i, ++pChecksums) {
        if (*pChecksums == Checksum) {
            return i;
        }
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
    Sint32 Region = -1;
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
    Texture *pNew = (Texture *)Mem_New(sizeof(Texture), 0, 1);
    TotalTextureUsage += sizeof(Texture) + MemAllocationOverhead;

    Uint32 Lower = checksum & TextureBucketMask;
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
    Lower = pEntry->Checksum & TextureBucketMask;
    if (pEntry == TextureChecksumHashTable[Lower]) {
        TextureChecksumHashTable[Lower] = pEntry->pNext;
    }
    Mem_Delete(pEntry);
    TotalTextureUsage -= sizeof(Texture) + MemAllocationOverhead;
}

/**
 * Use the low bits of the checksum to find the texture bucket to search.
 *
 * @param checksum  Texture checksum.
 * @return The matching entry, or null when none exists.
 */
Texture *Spool_FindTextureEntry(Uint32 checksum) {
    Texture *pSearch;

    for (pSearch = TextureChecksumHashTable[checksum & TextureBucketMask];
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
 * next non-empty bucket. The original reads the next word before checking
 * the limit. At the end this reads Memories[0], but the iterator returns null.
 *
 * @return The next texture entry, or null after the final hash bucket.
 */
Texture *NextTexture(void) {
    Texture *pReturnedTex;

    if (HashIndex >= TextureBucketCount)
        return 0;

    pReturnedTex = pCurrentTex;
    if (pReturnedTex != 0) {
        pCurrentTex = pReturnedTex->pNext;
        return pReturnedTex;
    }

    // The bucket is used up: go on to the next one that holds a texture.
    do {
        HashIndex++;
        pReturnedTex = TextureChecksumHashTable[HashIndex];
        pCurrentTex = pReturnedTex;
        if (HashIndex >= TextureBucketCount) {
            return 0;
        }
    } while (pReturnedTex == 0);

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
    while (pPacket[PSXPacket_Type] != PSXPacket_End) {
        pPacket++;
        Sint32 NumBytes = *pPacket++;
        pPacket = (Uint32 *)((Uint8 *)pPacket + NumBytes);
    }
    return pPacket + 1;
}

/**
 * Release a PSX region's references to its textures.
 *
 * The region's texture table follows its model checksum table (found with
 * Spool_SkipPackets); each Texture entry listed there has its Usage count
 * decremented. Entries left unused are freed later by
 * Spool_RemoveUnusedTextures. Regions marked Usable == 2 hold no texture
 * references.
 *
 * @param region  PSX region index.
 */
void DecrementTextureUsage(Sint32 region) {
    Uint32 *pPSX = PSXRegion[region].pPSX;

    // Animation-only regions have no texture references to release.
    if (PSXRegion[region].Usable != 2) {
        Uint32 *pNumModels =
            PSXFile_ModelCountWord(pPSX, PSXFile_ItemCount(pPSX));
        Uint32 NumModels = *pNumModels;
        pPSX = Spool_SkipPackets(pPSX);
        Uint32 *ChecksumTable = pPSX + (NumModels + 1);
        Uint32 NumChecksums = ChecksumTable[-1];
        Sint32 i = 0;

        if (NumChecksums != 0) {
            Uint32 *cursor = ChecksumTable;
            do {
                Texture *pTexture = (Texture *)*cursor;
                cursor = cursor + 1;
                i = i + 1;
                pTexture->Usage--;
            } while (i < NumChecksums);
        }
    }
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
    while (pTex = NextTexture(), pTex != 0) {
        // In VRAM but no longer referenced by any region
        if (pTex->InVRAM != 0 && pTex->Usage == 0) {
            // Release this texture's reference to its palette
            pTex->pPalette->Usage--;
            // Return its VRAM rectangle to the packer
            Pack_Unpack(pTex->x, pTex->y);
            // Remove the unused texture entry from the hash table
            RemoveTextureEntry(pTex);
        }
    }
}

/** Each palette starts with its checksum, followed by two colours per word. */
enum
{
    Palette16Words = 1 + 16 * sizeof(Uint16) / sizeof(Uint32),
    Palette256Words = 1 + 256 * sizeof(Uint16) / sizeof(Uint32)
};

/** Word indices in the file's texture header. Pixel data follows the dimensions. */
enum PSXTextureHeader
{
    PSXTexture_Flags,
    PSXTexture_NumColours,
    PSXTexture_PaletteChecksum,
    PSXTexture_TextureIndex,
    PSXTexture_Dimensions,
    PSXTexture_HeaderWords
};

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
 *  5. Load the file's 16-colour palettes (9 words each: checksum and 8 colour
 *     words) and 256-colour palettes (129 words each: checksum and 128 colour
 *     words) that are not already loaded.
 *  6. Upload the textures to VRAM; the "bits" region packs with Pack_NoBottom
 *     and Pack_NoRight set. Unless the region keeps its textures in RAM,
 *     shrink the allocation to drop the palette and texture data.
 *  7. Apply the runtime model fixups with M3dInit_ParsePSX.
 *  8. Walk the tagged packet chain (tag, size, data) that starts at the file
 *     offset in word 1:
 *       6            texture wibble data -> pTexWibData
 *       7            colour pulse data   -> pColourPulseData
 *       10           environment zone    -> M3dZone_SetZone
 *       0x2A, 0x2C   animation file      -> pAnimFile, and sets IsSuper
 *       0x45         animation packet    -> PreProcessAnimPacket
 *       "HIER"       hierarchy           -> pHierarchy
 *       "RGBs"       colour table        -> pColourTable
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
    // Resolve each file offset in place before publishing the table.
    Uint32 *offsets = PSXFile_ModelCountWord(pPSX, NumItems) + 1;
    ppModels = (SModel **)offsets;
    NumModels = PSXFile_ModelCount(ppModels);
    const Uint32 baseAddress = (Uint32)pPSX;
    for (Sint32 i = 0; i < NumModels; i++)
        ppModels[i] = (SModel *)(offsets[i] + baseAddress);
    PSXRegion[region].ppModels = ppModels;

    {
        Sint32 i;
        Uint32 *pChecksumBase = Spool_SkipPackets(pPSX);
        PSXRegion[region].pModelChecksums = pChecksumBase;
        ChecksumTable = pChecksumBase + NumModels + 1;
        NumChecksums = ChecksumTable[-1];
        i = 0;
        if (NumChecksums != 0) {
            Uint32 *pChecksum = ChecksumTable;
            do {
                Texture *pTextureEntry =
                    Spool_FindTextureEntry(*pChecksum);
                if (pTextureEntry == 0)
                    pTextureEntry = NewTextureEntry(*pChecksum);
                ++i;
                ++pTextureEntry->Usage;
                *pChecksum++ = (Uint32)pTextureEntry;
            } while (i < NumChecksums);
        }
    }

    {
        Sint32 m = 0;
        Sint32 i;
        if (NumModels != 0) {
            SModel **pModelEntry = ppModels;
            do {
                SModel *pModel = *pModelEntry;
                Uint32 NumVertices = pModel->NumVertices;
                Uint32 NumNormals = pModel->NumNormals;
                Uint32 NumFaces = pModel->NumFaces;
                SVECTOR *normals = pModel->Vertices + NumVertices;
                Uint32 *pFace = M3dFace_First(normals, NumNormals);
                Sint32 j = 0;

                while (j < NumFaces) {
                    i = *pFace;
                    if (i & M3dFace_Textured) {
                        SRelTex &tex = M3dFace_TexturedPacket(pFace).texture.Rel;
                        tex.Checksum = ChecksumTable[tex.Checksum];
                    }
                    pFace += M3dFace_Words(i);
                    ++j;
                }

                ++m;
                ++pModelEntry;
            } while (m < NumModels);
        }
    }

    {
        Sint32 i;
        Uint32 ChecksumBytes;
        i = 0;
        Spool_RemoveUnusedTextures();
        Pal_RemoveUnusedPalettes();

        GeometryAndTableSize =
            (Uint32)((char *)Spool_SkipPackets(pPSX) - (char *)pPSX) +
            NumModels * 4 +
            (ChecksumBytes = NumChecksums * 4 + 4);
        pPaletteInfo = (Uint32 *)((char *)pPSX + GeometryAndTableSize);
        Num16CPalettes = *pPaletteInfo++;
        while (i < Num16CPalettes) {
            if (Pal_FindPaletteEntry(*pPaletteInfo) == 0) {
                Pal_LoadPalette(
                    *pPaletteInfo, pPaletteInfo + 1, 1, 1);
            }
            ++i;
            pPaletteInfo += Palette16Words;
        }
    }

    {
        Sint32 i;
        Num256CPalettes = *pPaletteInfo++;
        for (i = 0; i < Num256CPalettes; i++, pPaletteInfo += Palette256Words) {
            if (Pal_FindPaletteEntry(*pPaletteInfo) == 0) {
                Pal_LoadPalette(
                    *pPaletteInfo, pPaletteInfo + 1, 2, 1);
            }
        }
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
    PacketType = pPacket[PSXPacket_Type];
    while (PacketType != PSXPacket_End) {
        ++pPacket;
        Sint32 NumBytes = *pPacket++;

        switch (PacketType) {
        case PSXPacket_Zone:
            {
                Sint32 EnvIndex = Spool_GetEnvIndex(region);
                M3dZone_SetZone(EnvIndex, pPacket);
            }
            break;
        case PSXPacket_Animation:
            PreProcessAnimPacket(pPSX, pPacket);
            AnimPacketFound = 1;
            break;
        case PSXPacket_UncompressedAnimation:
        case PSXPacket_CompressedAnimation:
            PSXRegion[region].pAnimFile = pPacket;
            PSXRegion[region].IsSuper = 1;
            break;
        case PSXPacket_ColourTable:
            PSXRegion[region].pColourTable = pPacket;
            break;
        case PSXPacket_TextureWibble:
            PSXRegion[region].pTexWibData = pPacket;
            M3dInit_FlagZeroWibbles((STexWibItemInfo *)pPacket);
            pCurrentTexWibPacket = pPacket - PSXPacket_HeaderWords;
            break;
        case PSXPacket_ColourPulse:
            PSXRegion[region].pColourPulseData = pPacket;
            break;
        case PSXPacket_Hierarchy:
            PSXRegion[region].pHierarchy = (Uint16 *)pPacket;
            break;
        }
        pPacket = (Uint32 *)((char *)pPacket + NumBytes);
        PacketType = pPacket[PSXPacket_Type];
    }

    if (AnimPacketFound) {
        ++pPacket;
        const Uint32 size =
            (Uint8 *)pPacket - (Uint8 *)pPSX;
        Mem_Shrink(pPSX, size);
        PSXRegion[region].Size = size;
    }
    PSXRegion[region].Usable = 1;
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
    Item *pStart;
    Item *pScan;

    if (EnviroList == 0) {
        EnviroList = PSXFile_Items(PSXRegion[region].pPSX);
    } else {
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
 * offset of a texture record: flag, colour count, palette checksum and
 * texture index words, then 16-bit width and height, then the pixels. For
 * each texture whose Texture entry is not yet in VRAM:
 *   1. Allocate a VRAM rectangle with Pack_Pack at 8 bpp (256 colours, width
 *      rounded up to even) or 4 bpp (16 colours, width rounded up to a
 *      multiple of 4). The reflection map and smoke-jet texture always use
 *      aligned placement. Other textures request it through flag bit 0.
 *   2. Swap pixel index 0 with the palette's RemapIndex (per nibble for
 *      16-colour textures), then upload the pixels with LoadImage.
 *   3. Fill in the entry's palette, CLUT, texture page, UV corners, and
 *      texture-window command, and mark it in VRAM.
 *
 * When Create_ProcessingSourcePSX reports a source PSX in progress,
 * Create_SaveTextures runs first.
 *
 * @param Region  PSX region index.
 * @param defrag Whether to defragment texture memory before loading.
 */
void Spool_LoadTexturesToVRAM(Sint32 Region, Sint32 defrag) {
    Uint32 *pPSX;
    Uint32 *pStuff;
    Sint32 NumModels;
    Sint32 Temp;
    Texture **TextureLookup;
    Uint32 *pTextureInfo;
    Uint32 NumTextures;
    Sint32 i;

    if (defrag)
        Pack_DefragmentFully();
    if (Create_ProcessingSourcePSX())
        Create_SaveTextures();

    pPSX = PSXRegion[Region].pPSX;
    pStuff = Spool_SkipPackets(pPSX);
    NumModels = PSXFile_ModelCount(PSXRegion[Region].ppModels);
    i = 0;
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

    while (i < NumTextures) {
        Uint32 *pTexture =
            (Uint32 *)((char *)pPSX + *pTextureInfo);
        Uint32 Flags = pTexture[PSXTexture_Flags];
        Uint32 NumColours = pTexture[PSXTexture_NumColours];
        Uint32 PaletteChecksum = pTexture[PSXTexture_PaletteChecksum];
        Uint32 TextureIndex = pTexture[PSXTexture_TextureIndex];
        Texture *pTextureEntry = TextureLookup[TextureIndex];
        ++pTextureInfo;

        if (pTextureEntry != 0) {
            S_Pal *pPal =
                Pal_FindPaletteEntry(PaletteChecksum);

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

                if (NumColours == 256) {
                    Sint32 AlignedWidth = (Width + 1) & ~1;
                    RECT rec;
                    Pack_Pack(
                        0, AlignedWidth, Height, &x, &y, 8,
                        (Flags & PSXTexture_Aligned) ? 2 : 0,
                        pTextureEntry->Checksum);
                    pTextureEntry->x = x;
                    pTextureEntry->y = y;
                    rec.x = x;
                    rec.y = y;
                    rec.w = (Sint16)(AlignedWidth / 2);
                    rec.h = Height;

                    Uint8 remap = pPal->RemapIndex;
                    if (remap != 0) {
                        Sint32 Size = Width * Height;
                        Uint8 *pRemap = (Uint8 *)pTextureData;
                        Sint32 i;
                        for (i = 0; i < Size; i++, pRemap++) {
                            Uint8 pixel = *pRemap;
                            if (pixel == 0)
                                *pRemap = remap;
                            else if (pixel == remap)
                                *pRemap = 0;
                        }
                    }
                    LoadImage(&rec, (unsigned long *)pTextureData);
                }

                if (NumColours == 16) {
                    Sint32 AlignedWidth = (Width + 3) & ~3;
                    RECT rec;
                    Pack_Pack(
                        0, AlignedWidth, Height, &x, &y, 4,
                        (Flags & PSXTexture_Aligned) ? 2 : 0,
                        pTextureEntry->Checksum);
                    pTextureEntry->x = x;
                    pTextureEntry->y = y;

                    Uint8 remap = pPal->RemapIndex;
                    if (remap != 0) {
                        Sint32 Size = Width * Height / 2;
                        Uint8 hi = (Uint8)(remap << 4);
                        Uint8 lo = remap;
                        Uint8 *pRemap = (Uint8 *)pTextureData;
                        Sint32 i;
                        for (i = 0; i < Size; i++, pRemap++) {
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
                    rec.w = (Sint16)(AlignedWidth / 4);
                    rec.h = Height;
                    LoadImage(&rec, (unsigned long *)pTextureData);
                }

                ++pPal->Usage;
                pTextureEntry->pPalette = pPal;
                pTextureEntry->clut = pPal->Clut;
                pTextureEntry->tpage = GetTPage(NumColours == 256, 0, x, y);
                pTextureEntry->u0 = (Uint8)((x & 0x3F) *
                    (NumColours == 256 ? 2 : 4));
                pTextureEntry->v0 = y;
                pTextureEntry->u1 =
                    (Uint8)(pTextureEntry->u0 + Width - 1);
                pTextureEntry->v1 = pTextureEntry->v0;
                pTextureEntry->u2 = pTextureEntry->u0;
                pTextureEntry->v2 =
                    (Uint8)(pTextureEntry->v0 + Height - 1);
                pTextureEntry->u3 = pTextureEntry->u1;
                pTextureEntry->v3 = pTextureEntry->v2;
                Sint32 VWin = (pTextureEntry->v0 & 0xF8) << 12;
                Uint32 TexWindow =
                    ((pTextureEntry->u0 & 0xF8) << 7) | 0xE2000000;
                pTextureEntry->TexWin =
                    VWin |
                    TexWindow |
                    ((-Height & 0xF8) << 2) |
                    ((-Width & 0xF8) >> 3);
                pTextureEntry->InVRAM = 1;
            }
        }

        ++i;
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

    if (EnvRegions[index ^ 1] != -1) {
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

static const Uint32 CompareEntireName = ~0;

/**
 * Find a PSX region slot by name, comparing the whole name with
 * Utils_CompareStrings against each of the 40 slots' Filename.
 *
 * @param pName  Region name to find.
 * @return The matching region index, or -1 when no name matches.
 */
Sint32 Spool_FindRegion(char *pName) {
    for (Sint32 i = 0; i < PSXRegionCapacity; i++) {
        if (Utils_CompareStrings(pName, PSXRegion[i].Filename, CompareEntireName))
            return i;
    }
    return -1;
}

/**
 * Unload a named PSX region if it is usable, freeing its memory and any
 * textures and palettes left unused.
 *
 * @param pName  Name of the region to unload.
 */
void Spool_ClearPSX(char *pName) {
    Sint32 slotIndex;

    slotIndex = Spool_FindRegion(pName);
    if (PSXRegion[slotIndex].Usable != 0) {
        slotIndex = Spool_FindRegion(pName);
        ClearRegion(slotIndex, 1, 0);
    }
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
 * Does nothing for Region -1 or an empty slot. A reduced region
 * (Usable == 2) only frees its file data and clears its name. Otherwise the
 * region's texture references are released and, unless KeepInMemory is set,
 * its fields are reset, an environment region frees its zone and leaves
 * EnviroList, and its file data is freed.
 *
 * @param Region  PSX region index, or -1.
 * @param cleanuptextures Whether to free now-unused texture and palette data.
 * @param KeepInMemory Whether to keep the region's fields and file data.
 */
void ClearRegion(Sint32 Region, Sint32 cleanuptextures, Sint32 KeepInMemory) {
    Sint32 EnvIndex;

    if (Region == -1) return;
    if (PSXRegion[Region].Filename[0] == 0) return;

    if (PSXRegion[Region].Usable == 2) {
        Mem_Delete(PSXRegion[Region].pPSX);
        PSXRegion[Region].pPSX = 0;
        PSXRegion[Region].Filename[0] = 0;
        return;
    }

    DecrementTextureUsage(Region);
    if (KeepInMemory == 0) {
        PSXRegion[Region].pAnimFile = 0;
        PSXRegion[Region].pColourPulseData = 0;
        PSXRegion[Region].pTexWibData = 0;
        PSXRegion[Region].Protected = 0;
        PSXRegion[Region].Usable = 0;
        PSXRegion[Region].pHooks = 0;
        PSXRegion[Region].ppModels = 0;
        PSXRegion[Region].Filename[0] = 0;
        PSXRegion[Region].TexturesInRAM = 0;
        PSXRegion[Region].KeepTexturesInRAM = 0;
        PSXRegion[Region].WhichHeap = 1;

        EnvIndex = Spool_GetEnvIndex(Region);
        if (EnvIndex != -1) {
            M3dZone_FreePSX(EnvIndex);
            DetachOldEnviro(EnvIndex);
            EnvRegions[EnvIndex] = -1;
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
 * Clear both environment regions, reset EnvRegions to -1, remove unused
 * textures, and reset OtherEnvIndex.
 */
void Spool_ClearEnvironmentRegions(void) {
    ClearRegion(EnvRegions[0], 0, 0);
    ClearRegion(EnvRegions[1], 0, 0);
    EnvRegions[0] = -1;
    EnvRegions[1] = -1;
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
 * index in place, set its texture page flag and extend its UV coordinates.
 *
 * @param pPSX  Loaded PSX file containing the packet.
 * @param pPacket  Animation packet data, following its tag and size words.
 */
void PreProcessAnimPacket(Uint32 * pPSX, Uint32 * pPacket) {
    Texture **pTextures = (Texture **)(Spool_SkipPackets(pPSX) + 1);
    SAnimPacket *pNewAnimPacket = (SAnimPacket *)Mem_New(sizeof(SAnimPacket), 0, 1);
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
            frame->pTexture->tpage |= 0x20;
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
 * Used by Spool_PSX to build filenames like "BOSTON.PSX" in the spool queue.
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
 * circular queue of 20 requests that Spool_Continue loads in order.
 *
 * @param Name Base filename without the PSX extension.
 * @param IsEnviro Request type: 0 for a regular region, 1 for an environment
 *        region (named when its load starts), or 2 to load the file without
 *        processing it.
 * @param KeepTextures Whether the region keeps its texture data in RAM after
 *        the textures are uploaded.
 * @param WhichHeap Heap selector stored on the allocated region.
 * @return The existing or newly allocated PSX region index.
 */
Sint32 Spool_PSX(char *Name, Sint32 IsEnviro, Sint32 KeepTextures, Sint32 WhichHeap) {
    Sint32 freeregion;

    for (Sint32 i = 0; i < PSXRegionCapacity; i++) {
        if ((PSXRegion[i].Filename[0] != '\0') &&
            (Utils_CompareStrings(Name, PSXRegion[i].Filename, CompareEntireName) != 0)) {
            return i;
        }
    }

    for (Sint32 i = 0; i < SpoolQueueCapacity; i++) {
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

    if ((IsEnviro == 0) || (IsEnviro == 2)) {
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

    if (IsEnviro != 2) {
        SpoolQ[FreePos].FileType = IsEnviro != 0;
    } else {
        SpoolQ[FreePos].FileType = 2;
    }
    SpoolQ[FreePos].Region = freeregion;
    SpoolQ[FreePos].Occupied = 1;
    SpoolQ[FreePos].KeepTextures = KeepTextures;
    FreePos = (FreePos + 1) % SpoolQueueCapacity;

    return freeregion;
}

/**
 * Look up which environment slot (EnvRegions) holds a region.
 *
 * @param region  PSX region index.
 * @return Zero for environment slot 0, one for slot 1, or -1 otherwise.
 */
Sint32 Spool_GetEnvIndex(Sint32 region) {
    if (region == EnvRegions[0]) return 0;
    if (region == EnvRegions[1]) return 1;
    return -1;
}

/**
 * Advance the queued PSX load through open, asynchronous transfer, and
 * post-processing. Environment requests rotate through the two live region
 * slots; model and animation requests use their assigned region directly.
 */
void Spool_Continue(void) {
    /** Asynchronous phase retained between calls to this state machine. */
    static Sint32 SpoolMode = 0;
    SQueue *Q = &SpoolQ[SpoolPos];

    if (Q->Occupied == 0)
        return;

    switch (SpoolMode) {
    case 0: {
        Sint32 FileSize = FileIO_Open(Q->Name);
        switch (Q->FileType) {
        case 1: {
            if (EnvRegions[0] != -1 && EnvRegions[1] != -1) {
                Q->Region = EnvRegions[OtherEnvIndex];
                ClearRegion(Q->Region, 0, 0);
                EnvRegions[OtherEnvIndex] = Q->Region;
            } else if (EnvRegions[0] == -1) {
                EnvRegions[0] = Q->Region;
            } else {
                EnvRegions[1] = Q->Region;
            }

            char *pNew = Q->Name;
            char *pDest = PSXRegion[Q->Region].Filename;
            Sint32 c;
            for (c = 0; *pNew != '.' && c < PSXRegionNameSize; ++c)
                *pDest++ = *pNew++;
            *pDest = '\0';

            PSXRegion[Q->Region].pPSX =
                (Uint32 *)Mem_New(
                    FileSize, PSXRegion[Q->Region].WhichHeap, 1);
            PSXRegion[Q->Region].Size = FileSize;
            FileIO_Load(PSXRegion[Q->Region].pPSX);
            break;
        }

        case 0:
        case 2:
            if (Create_ProcessingBuildPSX() ||
                Create_ProcessingSourcePSX()) {
                Uint32 *Temp = (Uint32 *)Mem_New(30 * 1024, 0, 1);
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

        SpoolMode = 1;
        PSXRegion[Q->Region].KeepTexturesInRAM = Q->KeepTextures;
        break;
    }

    case 1:
        if (Loading == 0)
            SpoolMode = 2;
        break;

    case 2:
        switch (Q->FileType) {
        case 1: {
            ProcessNewPSX(Q->Region);
            AttachNewEnviro(Q->Region);
            EnvModelChecksums[Spool_GetEnvIndex(Q->Region)] =
                Spool_SkipPackets(PSXRegion[Q->Region].pPSX);
            break;
        }
        case 0:
            ProcessNewPSX(Q->Region);
            break;
        case 2:
            break;
        }

        Q->Occupied = 0;
        SpoolMode = 0;
        SpoolPos = (SpoolPos + 1) % SpoolQueueCapacity;
        break;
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

/** Check the same two conditions as Spool_Sync without advancing either queue. */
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
    char *pPSX;
    char *pAnim;
    Uint32 *pStuff;
    Sint32 NumModels;
    Uint32 *pDest;
    Sint32 NumTextures;
    Sint32 NewModelLen;

    Uint32 *file = PSXRegion[Region].pPSX;
    pPSX = (char *)file;
    pAnim = pPSX + file[PSXFile_PacketOffset];
    pStuff = Spool_SkipPackets(file);

    NumModels = PSXRegion[Region].NumParts;
    pDest = (Uint32 *)pAnim;

    // The model checksums follow the new end of the packet chain.
    *pDest++ = PSXPacket_End;
    PSXRegion[Region].pModelChecksums = pDest;
    for (Sint32 i = 0; i < NumModels; ++i)
        *pDest++ = *pStuff++;

    // The texture table starts with its entry count.
    NumTextures = *pStuff++;
    *pDest++ = NumTextures;
    for (Sint32 i = 0; i < NumTextures; ++i)
        *pDest++ = *pStuff++;

    NewModelLen = (char *)pDest - pPSX;
    Mem_Shrink(pPSX, NewModelLen);

    PSXRegion[Region].Size = NewModelLen;
}

/**
 * Compact an animation region, keeping only the listed animations.
 *
 * Release the region's textures and move the animation packet after the PSX
 * file header. Update offsets for retained clips and clear the other directory
 * entries. Append the hierarchy, shrink the allocation and report its size.
 * Regions already marked as reduced (Usable == 2) are left alone.
 *
 * @param AnimRegion Region whose animation file is compacted.
 * @param pAnimationList  Two consecutive -1-terminated lists of animation
 *        indices to keep.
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
    enum { AnimationSlots = 512 };
    char AnimUsed[AnimationSlots];
    Sint32 NewLen;

    if (PSXRegion[AnimRegion].Usable == 2)
        return;

    DecrementTextureUsage(AnimRegion);
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();

    pAnimPSX = PSXRegion[AnimRegion].pPSX;
    pAnimAnim = PSXRegion[AnimRegion].pAnimFile;
    pAnimHierarchy = (Uint32 *)PSXRegion[AnimRegion].pHierarchy;

    const Uint32 *hierarchyPacket = pAnimHierarchy - PSXPacket_HeaderWords;
    HierarchyLen = hierarchyPacket[PSXPacket_NumBytes];

    // Keep the PSX file header and move the animation packet immediately after it.
    const Uint32 *animationPacket = pAnimAnim - PSXPacket_HeaderWords;
    pAnimPSX += PSXFile_HeaderWords;
    *pAnimPSX++ = animationPacket[PSXPacket_Type];
    *pAnimPSX++ = animationPacket[PSXPacket_NumBytes];
    PSXRegion[AnimRegion].pAnimFile = pAnimPSX;

    NumAnims = *pAnimAnim++;
    *pAnimPSX++ = NumAnims;

    // Both cursors now point at the directory, just past the animation count.
    pSourceBytes = (char *)(pAnimAnim + NumAnims * AnimEntry_Words);
    pDestBytes = (char *)(pAnimPSX + NumAnims * AnimEntry_Words);
    for (Sint32 i = 0; i < NumAnims; i++) {
        const Sint32 entry = i * AnimEntry_Words;
        pAnimPSX[entry + AnimEntry_DataOffset] = pAnimAnim[entry + AnimEntry_DataOffset];
        pAnimPSX[entry + AnimEntry_FrameInfo] = pAnimAnim[entry + AnimEntry_FrameInfo];
    }

    // The two lists are terminated separately.
    pDA = pAnimationList;
    for (Sint32 i = 0; i < AnimationSlots; i++) {
        AnimUsed[i] = 0;
    }
    while (*pDA != -1) {
        AnimUsed[*pDA] = 1;
        pDA++;
    }
    pDA++;
    while (*pDA != -1) {
        AnimUsed[*pDA] = 1;
        pDA++;
    }

    // Offsets are relative to the animation count, one word before each directory.
    for (Sint32 i = 0; i < NumAnims; i++) {
        char *pNextSource;
        const Sint32 entry = i * AnimEntry_Words;

        if (i == NumAnims - 1) {
            // This end pointer includes the hierarchy header in the last clip.
            pNextSource = (char *)pAnimHierarchy;
        } else {
            const Uint32 offset = pAnimPSX[entry + AnimEntry_Words + AnimEntry_DataOffset];
            pNextSource = (char *)(pAnimAnim - AnimFile_HeaderWords) + offset;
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
    enum { WordBytes = sizeof(Uint32), WordMask = WordBytes - 1 };
    const Uint32 end = (Uint32)pDestBytes;
    pAnimPSX = (Uint32 *)((end + WordMask) & ~WordMask);
    PSXRegion[AnimRegion].pHierarchy = (Uint16 *)pAnimPSX;

    for (Sint32 i = 0; i < HierarchyLen / WordBytes; ++i) {
        *pAnimPSX++ = *pAnimHierarchy++;
    }

    NewLen = (char *)pAnimPSX -
             (char *)PSXRegion[AnimRegion].pPSX;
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
 * shares the model table and is marked reduced (Usable == 2).
 *
 * @param modelFile Skater model filename, without extension.
 * @param animFile Skater animation filename, without extension.
 * @return The model region index.
 */
Sint32 Spool_GetReducedSkater(char *modelFile, char *animFile) {
    Sint32 ModelRegion;
    Sint32 AnimRegion;

    /* Load the model PSX and strip its packet data */
    ModelRegion = Spool_PSX(modelFile, 0, 0, 1);
    Spool_Sync();
    Spool_StripAnim(ModelRegion);

    /* Load the animation PSX, add the extra skater animations, and keep only
       the default animations */
    AnimRegion = Spool_PSX(animFile, 0, 0, 1);
    Spool_Sync();
    ExtraAnims_AddSkatersAnims();
    Spool_StripModel(AnimRegion, DefaultAnimations);

    PSXRegion[ModelRegion].pHierarchy = PSXRegion[AnimRegion].pHierarchy;
    PSXRegion[ModelRegion].pAnimFile = PSXRegion[AnimRegion].pAnimFile;
    PSXRegion[AnimRegion].ppModels = PSXRegion[ModelRegion].ppModels;
    PSXRegion[AnimRegion].Usable = 2;
    return ModelRegion;
}

/**
 * Load a PSH file and collect the part names it lists.
 *
 * Loads a ".psh" text file from disc and parses it to extract texture part
 * names into an array. PSH files list texture-to-part assignments, one per line,
 * in the format:
 *   <pPSHName>part_<partName> <texturefile> [other data]
 * The parser:
 *   1. Constructs the PSH filename ("<pPSHName>.psh") and a search pattern
 *      ("<pPSHName>part_") for matching lines
 *   2. Loads the PSH file, null-terminates it, lowercases everything
 *   3. For each occurrence of the pattern:
 *      a. Advances past the pattern match to find the '_' separator
 *      b. Stores a pointer to the '_<partName>' substring in pHierarchyArray
 *      c. Null-terminates the name at the first whitespace
 *      d. Skips any remaining data on the line (past the newline)
 *      e. Increments the name count
 *   4. Returns the file buffer pointer (caller owns the memory)
 *
 * @param pPSHName  Base name of the PSH file, e.g. "boston".
 * @param pHierarchyArray  Receives a pointer to each part name found.
 * @param pPartCount  Receives the number of part names found.
 * @param maxPartNames  Maximum number of part names (unused).
 * @return The loaded PSH buffer, which the part names point into; the caller
 *         owns it.
 */
char * Spool_LoadPSH(
    char *pPSHName, char **pHierarchyArray, Sint32 *pPartCount,
    Sint32 maxPartNames) {
    char *pData;
    Sint32 prefixStringLength;
    char *p;
    char filename[16];
    char prefixString[16];

    // Build PSH filename and search pattern
    sprintf(filename, "%s.psh", pPSHName);
    sprintf(prefixString, "%spart_", pPSHName);
    LowerCase(prefixString);

    // Load PSH file from disc, null-terminate, and lowercase
    pData = FileIO_OpenLoad(filename);
    pData[FileIO_Size - 1] = '\0';
    LowerCase(pData);

    *pPartCount = 0;
    p = pData;
    prefixStringLength = strlen(prefixString);

    // Parse loop: find each occurrence of the part pattern
    while (*p != '\0') {
        // Search for pattern in remaining text
        p = strstr(p, prefixString);
        if (p == 0) break;       // No more matches
        p = p + prefixStringLength;

        // Advance to the '_' separator (start of the actual part name)
        if (*p != '_') {
            do {
                p = p + 1;
            } while (*p != '_');
        }

        // Store pointer to this name in the output array
        pHierarchyArray[*pPartCount] = p;

        // Find end of name: scan forward to first whitespace character
        while (WhiteSpace(p) == 0) {
            p = p + 1;
        }

        // Null-terminate the name at the whitespace
        *p = '\0';
        p = p + 1;

        // Skip remaining data on this line (advance past newline)
        if (*p != '\n') {
            do {
                p = p + 1;
            } while (*p != '\n');
        }

        *pPartCount = *pPartCount + 1;
    }
    return pData;
}

/** Model-checksum tables for the two active streamed environment regions. */
Uint32 *EnvModelChecksums[2] = {};
