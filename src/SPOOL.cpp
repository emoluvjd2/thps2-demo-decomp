// SPOOL.cpp -- PSX region loading: the spool queue, region slots, texture
// hash table, texture and palette upload, animation packets and environment
// regions.
// Object: SPOOL.CPP, text 0x800674F8-0x80069768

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
#include "SANIMFRAME.h"
#include "MEM.h"
#include "CREATE.h"
#include "PAL.h"
#include "UTILS.h"
#include "STRLIB.h"
#include <LIBGPU.H>

/**
 * Spool queue, PSX region slots, texture checksum hash table, per-region
 * memory records, and the environment, queue-position, animation-packet and
 * texture-usage state.
 */
#include "SPOOLQUEUE.h"
#include "ENVREGIONS.h"
#include "ENVIROLIST.h"
#include "SPOOLPOS.h"
#include "TOTALTEXTUREUSAGE.h"

// Default skater animation index lists used by Spool_GetReducedSkater.
#include "DEFAULTANIMATIONS.h"
#include "SPOOLENV.h"

/** One linked animation packet owned by the spooler. */
struct AnimPacket {
    unsigned int *pPacket;
    struct AnimPacket *pNext;
};

struct tag_S_Pal;
struct STexWibItemInfo;

SQueue SpoolQ[20] = {};
SPSXRegion PSXRegion[40] = {};
enum { TextureBucketCount = 512, TextureBucketMask = TextureBucketCount - 1 };
Texture *TextureChecksumHashTable[TextureBucketCount] = {};
unsigned int *Memories[40] = {};

int EnvRegions[2] = {-1, -1};
static Uint32 *pCurrentTexWibPacket = 0;
Uint32 *pTexWibPacket[2] = {};
Item *EnviroList = 0;
int OtherEnvIndex = 0;
int SpoolPos = 0;
static int FreePos = 0;
AnimPacket *AnimPackets = 0;
int TotalTextureUsage = 0;

static int HashIndex;
static Texture *pCurrentTex;

// Prototypes
Texture *NewTextureEntry(Uint32 checksum);
void RemoveTextureEntry(Texture *texEntry);
void GotoStartOfTextureList(void);
Texture *NextTexture(void);
void AttachNewEnviro(int region);
void Spool_LoadTexturesToVRAM(int Region, int defrag);
void DetachOldEnviro(unsigned char index);
void PreProcessAnimPacket(unsigned int * pPSX, unsigned int * pPacket);
void LoadNameExt(char *Name, char *Ext);

// Functions

/**
 * Reset the spool system at startup or on a level change.
 *
 * Marks all 20 spool queue entries unoccupied, resets the names, flags and
 * data pointers of the 40 PSX region slots (an empty Filename marks a free
 * slot; WhichHeap returns to heap 1), empties the 512-bucket texture checksum hash table, and resets the
 * queue positions, animation packet list, and environment regions.
 *
 * Address:   0x800674F8
 * void Spool_Init(void)
 */
void Spool_Init(void) {
    int i;

    for (i = 0; i < 20; i++)
        SpoolQ[i].Occupied = 0;

    SpoolPos = 0;
    FreePos = 0;
    for (i = 0; i < 40; i++) {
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
 * Address:   0x80068608
 * int Spool_FreeRegion(void)
 *
 * @return The free slot index (0-39), or -1 when every slot is in use.
 */
int Spool_FreeRegion(void) {
    int freeregion = -1;
    int i;

    for (i = 0; i < 40; i++) {
        if (PSXRegion[i].Filename[0] == 0) {
            freeregion = i;
            break;
        }
    }

    return freeregion;
}

/**
 * Look up a model by checksum in a PSX region's model checksum table.
 *
 * Address:   0x80067658
 * unsigned int Spool_GetModel(unsigned int, int)
 *
 * @param Checksum  Model checksum to find.
 * @param Region  PSX region index.
 * @return Index of the matching model. The function has no return statement
 *         for an absent checksum, so callers must pass a model the region has.
 */
unsigned int Spool_GetModel(Uint32 Checksum, int Region) {
    unsigned int NumModels;
    Uint32 *pChecksums;
    unsigned int i;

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
 * Address:   0x800676A8
 * Item *Spool_FindEnviroItem(unsigned int)
 *
 * @param Checksum  Model checksum to find.
 * @return The matching environment item, or null when no item uses the model.
 */
Item *Spool_FindEnviroItem(Uint32 Checksum) {
    Item *pItem = EnviroList;
    int Region = -1;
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
 * Address:   0x80067720
 * Texture *NewTextureEntry(unsigned int)
 *
 * @param checksum  Texture checksum.
 * @return The new entry, with zero usage and not yet in VRAM.
 */
Texture *NewTextureEntry(Uint32 checksum) {
    Texture *pNew = (Texture *)Mem_New(sizeof(Texture), 0, 1);
    TotalTextureUsage += sizeof(Texture) + sizeof(Uint32);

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
 * Address:   0x800677B0
 * void RemoveTextureEntry(Texture *)
 *
 * @param pEntry  Entry to remove.
 */
void RemoveTextureEntry(Texture *pEntry) {
    Texture **hashBucket;

    // Unlink next's prev pointer
    if (pEntry->pNext != 0) {
        pEntry->pNext->pPrevious = pEntry->pPrevious;
    }
    // Unlink prev's next pointer
    if (pEntry->pPrevious != 0) {
        pEntry->pPrevious->pNext = pEntry->pNext;
    }
    // If this was the hash table head, replace with next
    hashBucket = &TextureChecksumHashTable[pEntry->Checksum & TextureBucketMask];
    if (pEntry == *hashBucket) {
        *hashBucket = pEntry->pNext;
    }
    Mem_Delete(pEntry);
    unsigned int Lower = TotalTextureUsage;
    TotalTextureUsage = Lower - sizeof(Texture) - sizeof(Uint32);
}

/**
 * Use the low bits of the checksum to find the texture bucket to search.
 *
 * Address:   0x80067848
 * Texture *Spool_FindTextureEntry(unsigned int)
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
 *
 * Address:   0x80067894
 * void GotoStartOfTextureList(void)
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
 * Address:   0x800678AC
 * Texture *NextTexture(void)
 *
 * @return The next texture entry, or null after the final hash bucket.
 */
Texture *NextTexture(void) {
    Texture *pReturnedTex;

    if (HashIndex >= TextureBucketCount)
        return 0;

    pReturnedTex = pCurrentTex;
    if (pReturnedTex != 0) {
advance:
        pCurrentTex = pReturnedTex->pNext;
        return pReturnedTex;
    }

    do {
        HashIndex = HashIndex + 1;
        pReturnedTex = TextureChecksumHashTable[HashIndex];
        pCurrentTex = pReturnedTex;
        if (HashIndex >= TextureBucketCount) {
            return 0;
        }
    } while (pReturnedTex == 0);

    goto advance;
}

/**
 * Skip past the tagged packet chain in a PSX file.
 *
 * The chain starts at the file offset stored in word 1. Each packet is
 * [tag:Uint32] [size:Uint32] [data:size bytes], and a tag of -1 ends the chain.
 *
 * Address:   0x80067930
 * unsigned int *Spool_SkipPackets(unsigned int *)
 *
 * @param pPSX  Loaded PSX file.
 * @return The address just past the -1 terminator, where the model checksum
 *         table begins.
 */
Uint32 *Spool_SkipPackets(Uint32 *pPSX) {
    Uint32 *pPacket = PSXFile_Packets(pPSX);
    while (pPacket[PSXPacket_Type] != (Uint32)PSXPacket_End) {
        pPacket++;
        int NumBytes = *pPacket++;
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
 * Address:   0x80067978
 * void DecrementTextureUsage(int)
 *
 * @param region  PSX region index.
 */
void DecrementTextureUsage(int region) {
    Uint32 *pPSX = PSXRegion[region].pPSX;

    // Animation-only regions have no texture references to release.
    if (PSXRegion[region].Usable != 2) {
        Uint32 *pNumModels =
            PSXFile_ModelCountWord(pPSX, PSXFile_ItemCount(pPSX));
        Uint32 NumModels = *pNumModels;
        pPSX = Spool_SkipPackets(pPSX);
        Uint32 *ChecksumTable = pPSX + (NumModels + 1);
        Uint32 NumChecksums = ChecksumTable[-1];
        int i = 0;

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
 *
 * Address:   0x80067A1C
 * void Spool_RemoveUnusedTextures(void)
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
 * Address:   0x80067AB4
 * void ProcessNewPSX(int)
 *
 * @param region  PSX region index.
 */
void ProcessNewPSX(int region) {
    Uint32 *pPSX;
    int NumItems;
    SModel **ppModels;
    Uint32 NumModels;
    Uint32 *ChecksumTable;
    Uint32 NumChecksums;
    Uint32 GeometryAndTableSize;
    Uint32 *pPaletteInfo;
    Uint32 Num16CPalettes;
    Uint32 Num256CPalettes;
    Uint32 *pPacket;
    int AnimPacketFound;
    int PacketType;

    pCurrentTexWibPacket = 0;
    pPSX = PSXRegion[region].pPSX;
    NumItems = PSXFile_ItemCount(pPSX);
    // Resolve each file offset in place before publishing the table.
    Uint32 *offsets = PSXFile_ModelCountWord(pPSX, NumItems) + 1;
    ppModels = (SModel **)offsets;
    NumModels = PSXFile_ModelCount(ppModels);
    for (int i = 0; i < NumModels; i++)
        ppModels[i] = (SModel *)(offsets[i] + (Uint32)pPSX);
    PSXRegion[region].ppModels = ppModels;

    {
        int i;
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
        int m = 0;
        int i;
        if (NumModels != 0) {
            SModel **pModelEntry = ppModels;
            do {
                SModel *pModel = *pModelEntry;
                Uint32 NumVertices = pModel->NumVertices;
                Uint32 NumNormals = pModel->NumNormals;
                Uint32 NumFaces = pModel->NumFaces;
                SVECTOR *normals = pModel->Vertices + NumVertices;
                Uint32 *pFace = M3dFace_First(normals, NumNormals);
                int j = 0;

                if (NumFaces != 0) {
                    do {
                        i = *pFace;
                        if (i & M3dFace_Textured)
                            pFace[M3dFace_TextureWord] =
                                ChecksumTable[pFace[M3dFace_TextureWord]];
                        pFace += M3dFace_Words(i);
                        ++j;
                    } while (j < NumFaces);
                }

                ++m;
                ++pModelEntry;
            } while (m < NumModels);
        }
    }

    {
        int i;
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
        if (i < Num16CPalettes) {
            do {
                if (Pal_FindPaletteEntry(*pPaletteInfo) == 0) {
                    Pal_LoadPalette(
                        *pPaletteInfo, pPaletteInfo + 1, 1, 1);
                }
                ++i;
                pPaletteInfo += Palette16Words;
            } while (i < Num16CPalettes);
        }
    }

    {
        int i;
        Num256CPalettes = *pPaletteInfo++;
        i = 0;
        if (Num256CPalettes != 0) {
            do {
                if (Pal_FindPaletteEntry(*pPaletteInfo) == 0) {
                    Pal_LoadPalette(
                        *pPaletteInfo, pPaletteInfo + 1, 2, 1);
                }
                ++i;
                pPaletteInfo += Palette256Words;
            } while (i < Num256CPalettes);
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
        int NumBytes = *pPacket++;

        switch (PacketType) {
        case PSXPacket_Zone:
            {
                int EnvIndex = Spool_GetEnvIndex(region);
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
            M3dInit_FlagZeroWibbles(reinterpret_cast<STexWibItemInfo *>(pPacket));
            pCurrentTexWibPacket = pPacket - PSXPacket_HeaderWords;
            break;
        case PSXPacket_ColourPulse:
            PSXRegion[region].pColourPulseData = pPacket;
            break;
        case PSXPacket_Hierarchy:
            PSXRegion[region].pHierarchy = reinterpret_cast<Uint16 *>(pPacket);
            break;
        }
        pPacket = (Uint32 *)((char *)pPacket + NumBytes);
        PacketType = pPacket[PSXPacket_Type];
    }

    if (AnimPacketFound) {
        ++pPacket;
        const Uint32 size =
            reinterpret_cast<Uint8 *>(pPacket) - reinterpret_cast<Uint8 *>(pPSX);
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
 * Address:   0x80067FFC
 * void AttachNewEnviro(int)
 *
 * @param region  PSX region index.
 */
void AttachNewEnviro(int region) {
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
 * Address:   0x800680AC
 * void Spool_LoadTexturesToVRAM(int, int)
 *
 * @param Region  PSX region index.
 * @param defrag Whether to defragment texture memory before loading.
 */
void Spool_LoadTexturesToVRAM(int Region, int defrag) {
    Uint32 *pPSX;
    Uint32 *pStuff;
    int NumModels;
    int Temp;
    Texture **TextureLookup;
    Uint32 *pTextureInfo;
    Uint32 NumTextures;
    int i;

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

    if (NumTextures != 0) {
        do {
            Uint32 *pTexture =
                (Uint32 *)((char *)pPSX + *pTextureInfo);
            Uint32 Flags = pTexture[PSXTexture_Flags];
            Uint32 NumColours = pTexture[PSXTexture_NumColours];
            Uint32 PaletteChecksum = pTexture[PSXTexture_PaletteChecksum];
            Uint32 TextureIndex = pTexture[PSXTexture_TextureIndex];
            Texture *pTextureEntry = TextureLookup[TextureIndex];
            ++pTextureInfo;

            if (pTextureEntry != 0) {
                tag_S_Pal *pPal =
                    Pal_FindPaletteEntry(PaletteChecksum);

                if (pTextureEntry->InVRAM == 0) {
                    if (pTextureEntry->Checksum == ReflectionMapTextureChecksum)
                        Flags |= PSXTexture_Aligned;
                    if (pTextureEntry->Checksum == SmokeJetTextureChecksum)
                        Flags |= PSXTexture_Aligned;

                    Uint16 Width = pTexture[PSXTexture_Dimensions];
                    Uint16 Height = pTexture[PSXTexture_Dimensions] >> 16;
                    Uint32 *pTextureData = pTexture + PSXTexture_HeaderWords;
                    int x;
                    int y;

                    if (NumColours == 256) {
                        int AlignedWidth = (Width + 1) & ~1;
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
                            int Size = Width * Height;
                            Uint8 *pRemap = (Uint8 *)pTextureData;
                            int i = 0;
                            if (Size > 0) {
                                do {
                                    Uint8 pixel = *pRemap;
                                    if (pixel == 0)
                                        *pRemap = remap;
                                    else if (pixel == remap)
                                        *pRemap = 0;
                                    ++i;
                                    ++pRemap;
                                } while (i < Size);
                            }
                        }
                        LoadImage(&rec, (unsigned long *)pTextureData);
                    }

                    if (NumColours == 16) {
                        int AlignedWidth = (Width + 3) & ~3;
                        RECT rec;
                        Pack_Pack(
                            0, AlignedWidth, Height, &x, &y, 4,
                            (Flags & PSXTexture_Aligned) ? 2 : 0,
                            pTextureEntry->Checksum);
                        pTextureEntry->x = x;
                        pTextureEntry->y = y;

                        Uint8 remap = pPal->RemapIndex;
                        if (remap != 0) {
                            int Size = Width * Height / 2;
                            Uint8 hi = (Uint8)(remap << 4);
                            Uint8 lo = remap;
                            Uint8 *pRemap = (Uint8 *)pTextureData;
                            int i = 0;
                            if (Size > 0) {
                                do {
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
                                    ++i;
                                    ++pRemap;
                                } while (i < Size);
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
                    int VWin = (pTextureEntry->v0 & 0xF8) << 12;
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
        } while (i < NumTextures);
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
 * Address:   0x80068558
 * void DetachOldEnviro(unsigned char)
 *
 * @param index  Environment slot index.
 */
void DetachOldEnviro(unsigned char index) {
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

/**
 * Find a PSX region slot by name, comparing the whole name with
 * Utils_CompareStrings against each of the 40 slots' Filename.
 *
 * Address:   0x80068644
 * int Spool_FindRegion(char *)
 *
 * @param pName  Region name to find.
 * @return The matching region index, or -1 when no name matches.
 */
int Spool_FindRegion(char *pName) {
    int i;
    SPSXRegion *region;

    i = 0;
    region = PSXRegion;
    do {
        if (Utils_CompareStrings(pName, region->Filename, -1) != 0)
            return i;
        i = i + 1;
        ++region;
    } while (i < 40);
    return -1;
}

/**
 * Unload a named PSX region if it is usable, freeing its memory and any
 * textures and palettes left unused.
 *
 * Address:   0x8006868C
 * void Spool_ClearPSX(char *)
 *
 * @param pName  Name of the region to unload.
 */
void Spool_ClearPSX(char *pName) {
    int slotIndex;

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
 *
 * Address:   0x800686E8
 * void Spool_ClearAllPSXs(void)
 */
void Spool_ClearAllPSXs(void) {
    int i;

    Spool_Sync();
    Spool_ClearEnvironmentRegions();
    for (i = 0; i < 40; i++) {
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
 * Address:   0x80068758
 * void ClearRegion(int, int, int)
 *
 * @param Region  PSX region index, or -1.
 * @param cleanuptextures Whether to free now-unused texture and palette data.
 * @param KeepInMemory Whether to keep the region's fields and file data.
 */
void ClearRegion(int Region, int cleanuptextures, int KeepInMemory) {
    int EnvIndex;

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
 *
 * Address:   0x800688B0
 * void Spool_ClearEnvironmentRegions(void)
 */
void Spool_ClearEnvironmentRegions(void) {
    ClearRegion(EnvRegions[0], 0, 0);
    ClearRegion(EnvRegions[1], 0, 0);
    EnvRegions[0] = -1;
    EnvRegions[1] = -1;
    Spool_RemoveUnusedTextures();
    OtherEnvIndex = 0;
}

/**
 * Register an animation packet in AnimPackets and resolve its texture indices.
 *
 * 1. Find the texture pointer array via Spool_SkipPackets
 * 2. Allocate an 8-byte linked list node (data=pPacket, next=old head)
 * 3. For each animation group in the packet:
 *    For each animation frame in the group (8 bytes each):
 *      - Resolve the frame's texture index to its Texture pointer
 *      - Set bit 5 of the texture's tpage (mark as animated)
 *      - Add one to its u1, v2, u3 and v3 coordinates
 *
 * Address:   0x800688FC
 * void PreProcessAnimPacket(unsigned int *, unsigned int *)
 *
 * @param pPSX  Loaded PSX file containing the packet.
 * @param pPacket  Animation packet data, following its tag and size words.
 */
void PreProcessAnimPacket(unsigned int * pPSX, unsigned int * pPacket) {
    Texture **pTextures;
    AnimPacket *pNewAnimPacket;
    Texture **entryPtr;
    Uint32 NumAnims;
    Uint32 NumFrames;
    Uint32 i;
    Uint32 j;
    Texture *pTexture;

    pTextures = (Texture **)(Spool_SkipPackets(pPSX) + 1);
    pNewAnimPacket = (AnimPacket *)Mem_New(sizeof(AnimPacket), 0, 1);
    {
        AnimPacket *oldHead = AnimPackets;
        i = 0;
        pNewAnimPacket->pPacket = pPacket;
        AnimPackets = pNewAnimPacket;
        pNewAnimPacket->pNext = oldHead;
    }
    NumAnims = *pPacket;
    pPacket = pPacket + 1;
    if (NumAnims != 0) {
        pPacket = pPacket + 2;

        do {
            NumFrames = *pPacket;
            pPacket = pPacket + 1;
            j = 0;
            if (NumFrames != 0) {
                entryPtr = (Texture **)(pPacket + 1);
                do {
                    Uint32 index = (Uint32)*entryPtr;
                    pTexture = pTextures[index];
                    *entryPtr = pTexture;
                    pTexture->tpage |= 0x20;
                    (*entryPtr)->u1++;
                    (*entryPtr)->v2++;
                    pPacket = pPacket + 2;
                    (*entryPtr)->u3++;
                    j = j + 1;
                    (*entryPtr)->v3++;
                    entryPtr = entryPtr + 2;
                } while (j < NumFrames);
            }
            i = i + 1;
        } while (pPacket = pPacket + 2, i < NumAnims);
    }
}

/**
 * Find an animation by name in the loaded animation packets.
 *
 * Traverses the AnimPackets list of animation containers.
 * Each container holds a pointer to an animation block starting with
 * a count (Uint32) followed by entries. Each entry has a name at offset 0
 * (8 significant chars, compared case-insensitively via AND 0xDF).
 * On match, returns pointer to animation data at entry + 0x0C.
 * On no match, returns NULL.
 * Animation entry layout (variable stride):
 *   +0x00: char[8] name (8 chars significant, case-insensitive)
 *   +0x08: Uint32 frameCount
 *   +0x0C: animation frame data (frameCount * 8 bytes)
 *   Entry stride = 0x0C + (frameCount * 8)
 * Linked list node:
 *   +0x00: Uint32* animBlock
 *   +0x04: node* next
 *
 * Address:   0x80068A18
 * SAnimFrame *Spool_FindAnim(char *)
 *
 * @param pName  Animation name; up to eight characters are compared, ignoring
 *               case.
 * @return Animation frame data, or null when no loaded packet contains the name.
 */
SAnimFrame *Spool_FindAnim(char *pName) {
    AnimPacket *pPacketInfo = AnimPackets;
    SAnimFrame *pAnim = 0;

    while (pPacketInfo != 0) {
        Uint32 NumAnims = *pPacketInfo->pPacket;
        char *pAnimName = (char *)(pPacketInfo->pPacket + 1);
        int found = 0;

        for (int i = 0; i < NumAnims; i++) {
            char lettera;
            char letterb;
            char *pA = pName;
            char *pB = pAnimName;
            int count;
            Uint32 NumFrames;

            lettera = *pA & 0xDF;
            letterb = *pB & 0xDF;
            count = 0;
            while (1) {
                if (lettera != letterb) break;
                if (letterb == 0) goto match;
                if (count >= 8) break;
                pA = pA + 1;
                pB = pB + 1;
                lettera = *pA & 0xDF;
                letterb = *pB & 0xDF;
                count = count + 1;
            }

            if ((lettera == 0 && letterb == 0) || count == 8) {
match:
                found = 1;
                break;
            }

            /* An eight-character name and a frame count precede the frames. */
            NumFrames = *(Uint32 *)(pAnimName + 8);
            NumFrames = NumFrames * sizeof(SAnimFrame) + 12;
            pAnimName = pAnimName + NumFrames;
        }

        if (found != 0) {
            pAnim = (SAnimFrame *)(pAnimName + 12);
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
 * Address:   0x80068AF4
 * void LoadNameExt(char *, char *)
 *
 * @param Name Base filename to copy into the active queue entry.
 * @param Ext Extension to append to the base filename.
 */
void LoadNameExt(char * Name, char * Ext) {
    char *p;
    char *from;
    char *to;
    char ch;
    char ch2;

    from = Name;
    p = Ext;
    to = (char *)&SpoolQ[FreePos];
    ch = *from;
    while (ch != 0) {
        from++;
        *to = ch;
        ch = *from;
        to++;
    }
    ch2 = *Ext;
    while (ch2 != 0) {
        p++;
        *to = ch2;
        ch2 = *p;
        to++;
    }
    *to = 0;
}

/**
 * Request a PSX file load and return the region slot it will occupy.
 *
 * Returns the existing region when one with this name is already loaded, or
 * when a queued request's filename matches the name up to its '.'. Otherwise
 * a free region is claimed and "<Name>.psx" is queued at SpoolQ[FreePos], a
 * circular queue of 20 requests that Spool_Continue loads in order.
 *
 * Address:   0x80068B64
 * int Spool_PSX(char *, int, int, int)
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
int Spool_PSX(char *Name, int IsEnviro, int KeepTextures, int WhichHeap) {
    int freeregion;

    {
        int i;

        for (i = 0; i < 40; i++) {
            if ((PSXRegion[i].Filename[0] != '\0') &&
                (Utils_CompareStrings(Name, PSXRegion[i].Filename, 0xffffffff) != 0)) {
                return i;
            }
        }
    }

    {
        int i;

        for (i = 0; i < 20; i++) {
            if (SpoolQ[i].Occupied != 0) {
                char *pQName;
                char *pPSXName;
                int Identical;

                pQName = SpoolQ[i].Name;
                pPSXName = Name;
                Identical = 1;
                while (*pPSXName != '\0') {
                    if (*pPSXName != *pQName) {
                        Identical = 0;
                        break;
                    }
                    pPSXName = pPSXName + 1;
                    pQName = pQName + 1;
                }
                if (Identical != 0) {
                    if (*pQName != '.') {
                        Identical = 0;
                    }
                }
                if (Identical != 0) {
                    return SpoolQ[i].Region;
                }
            }
        }
    }

    freeregion = Spool_FreeRegion();

    if ((IsEnviro == 0) || (IsEnviro == 2)) {
        char *pNew;
        char *pDest;
        int c;

        pNew = Name;
        pDest = PSXRegion[freeregion].Filename;
        for (c = 0; (*pNew != '\0') && (c < 9); c++) {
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
    FreePos = (FreePos + 1) % 20;

    return freeregion;
}

/**
 * Look up which environment slot (EnvRegions) holds a region.
 *
 * Address:   0x80068DE0
 * int Spool_GetEnvIndex(int)
 *
 * @param region  PSX region index.
 * @return Zero for environment slot 0, one for slot 1, or -1 otherwise.
 */
int Spool_GetEnvIndex(int region) {
    if (region == EnvRegions[0]) return 0;
    if (region == EnvRegions[1]) return 1;
    return -1;
}

/**
 * Advance the queued PSX load through open, asynchronous transfer, and
 * post-processing. Environment requests rotate through the two live region
 * slots; model and animation requests use their assigned region directly.
 *
 * Address:   0x80068E10
 * void Spool_Continue(void)
 */
void Spool_Continue(void) {
    /** Asynchronous phase retained between calls to this state machine. */
    static int SpoolMode = 0;
    SQueue *Q = &SpoolQ[SpoolPos];
    int FileSize;
    char *pNew;
    char *pDest;
    int c;
    Uint32 *Temp;

    if (Q->Occupied == 0)
        return;

    switch (SpoolMode) {
    case 0:
        FileSize = FileIO_Open(Q->Name);
        switch (Q->FileType) {
        case 1:
            if (EnvRegions[0] == -1)
                goto use_first_environment_slot;
            if (EnvRegions[1] == -1) {
                if (EnvRegions[0] != EnvRegions[1])
                    goto use_second_environment_slot;
                goto use_first_environment_slot;
            }

            Q->Region = EnvRegions[OtherEnvIndex];
            ClearRegion(Q->Region, 0, 0);
            EnvRegions[OtherEnvIndex] = Q->Region;
            goto environment_slot_selected;

        use_first_environment_slot:
            EnvRegions[0] = Q->Region;
            goto environment_slot_selected;

        use_second_environment_slot:
            EnvRegions[1] = Q->Region;

        environment_slot_selected:

            pNew = Q->Name;
            pDest = PSXRegion[Q->Region].Filename;
            for (c = 0; *pNew != '.' && c < 9; ++c)
                *pDest++ = *pNew++;
            *pDest = 0;

            PSXRegion[Q->Region].pPSX =
                (Uint32 *)Mem_New(
                    FileSize, PSXRegion[Q->Region].WhichHeap, 1);
            PSXRegion[Q->Region].Size = FileSize;
            FileIO_Load(PSXRegion[Q->Region].pPSX);
            break;

        case 0:
        case 2:
            if (Create_ProcessingBuildPSX() ||
                Create_ProcessingSourcePSX()) {
                Temp = (Uint32 *)Mem_New(0x7800, 0, 1);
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

    case 1:
        if (Loading == 0)
            SpoolMode = 2;
        break;

    case 2:
        switch (Q->FileType) {
        case 1: {
            ProcessNewPSX(Q->Region);
            AttachNewEnviro(Q->Region);
            int envIndex = Spool_GetEnvIndex(Q->Region);
            EnvModelChecksums[envIndex] =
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
        SpoolPos = (SpoolPos + 1) % 20;
        break;
    }
}

/**
 * Block until all pending spool I/O completes, polling Spool_Continue and
 * FileIO_Continue while Loading is set or the current queue entry is occupied.
 *
 * Address:   0x80069228
 * void Spool_Sync(void)
 */
void Spool_Sync(void) {
    while (Loading != 0 || SpoolQ[SpoolPos].Occupied != 0) {
        Spool_Continue();
        FileIO_Continue();
    }
}

/**
 * Strip a loaded model region's packet data.
 *
 * Terminates the packet chain at its first packet, copies the first NumParts
 * model checksums and the texture table down directly after the terminator,
 * points pModelChecksums at the copy, and shrinks the allocation to fit.
 *
 * Address:   0x800692BC
 * void Spool_StripAnim(int)
 *
 * @param Region  PSX region index.
 */
void Spool_StripAnim(int Region) {
    char *pPSX;
    char *pAnim;
    Uint32 *pStuff;
    int NumModels;
    Uint32 *pDest;
    int NumTextures;
    int NewModelLen;
    int i;

    pPSX = (char *)PSXRegion[Region].pPSX;
    pAnim = pPSX + ((Uint32 *)pPSX)[1];
    pStuff = Spool_SkipPackets((Uint32 *)pPSX);

    NumModels = PSXRegion[Region].NumParts;
    pDest = (Uint32 *)pAnim;

    /* Write sentinel and advance */
    *pDest = (Uint32)-1;
    ++pDest;

    i = 0;

    /* The model checksum table now starts here */
    PSXRegion[Region].pModelChecksums = pDest;

    /* Copy the first NumParts model checksums */
    if (NumModels != 0) {
        do {
            *pDest = *pStuff;
            ++pStuff;
            i++;
            ++pDest;
        } while (i < NumModels);
    }

    /* Copy the texture table: its count, then that many entries */
    NumTextures = *pStuff;
    ++pStuff;
    i = 0;
    *pDest = NumTextures;
    ++pDest;

    if (NumTextures > 0) {
        do {
            *pDest = *pStuff;
            ++pStuff;
            i++;
            ++pDest;
        } while (i < NumTextures);
    }

    /* Shrink allocation to actual used size */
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
 * Address:   0x800693B4
 * void Spool_StripModel(int, short *)
 *
 * @param AnimRegion Region whose animation file is compacted.
 * @param pAnimationList  Two consecutive -1-terminated lists of animation
 *        indices to keep.
 */
void Spool_StripModel(int AnimRegion, Sint16 *pAnimationList) {
    Uint32 *pAnimPSX;
    Uint32 *pAnimAnim;
    Uint32 *pAnimHierarchy;
    int HierarchyLen;
    int NumAnims;
    char *pSourceBytes;
    char *pDestBytes;
    Sint16 *pDA;
    enum { AnimationSlots = 512 };
    char AnimUsed[AnimationSlots];
    int NewLen;

    if (PSXRegion[AnimRegion].Usable == 2)
        return;

    DecrementTextureUsage(AnimRegion);
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();

    pAnimPSX = PSXRegion[AnimRegion].pPSX;
    pAnimAnim = PSXRegion[AnimRegion].pAnimFile;
    pAnimHierarchy = reinterpret_cast<Uint32 *>(PSXRegion[AnimRegion].pHierarchy);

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
    pSourceBytes = reinterpret_cast<char *>(pAnimAnim + NumAnims * AnimEntry_Words);
    pDestBytes = reinterpret_cast<char *>(pAnimPSX + NumAnims * AnimEntry_Words);
    for (int i = 0; i < NumAnims; i++) {
        const int entry = i * AnimEntry_Words;
        pAnimPSX[entry + AnimEntry_DataOffset] = pAnimAnim[entry + AnimEntry_DataOffset];
        pAnimPSX[entry + AnimEntry_FrameInfo] = pAnimAnim[entry + AnimEntry_FrameInfo];
    }

    // The two lists are terminated separately.
    pDA = pAnimationList;
    for (int i = 0; i < AnimationSlots; i++) {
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
    for (int i = 0; i < NumAnims; i++) {
        char *pNextSource;
        const int entry = i * AnimEntry_Words;

        if (i == NumAnims - 1) {
            // This end pointer includes the hierarchy header in the last clip.
            pNextSource = reinterpret_cast<char *>(pAnimHierarchy);
        } else {
            const Uint32 offset = pAnimPSX[entry + AnimEntry_Words + AnimEntry_DataOffset];
            pNextSource = reinterpret_cast<char *>(pAnimAnim - AnimFile_HeaderWords) + offset;
        }

        if (AnimUsed[i] == 0) {
            pSourceBytes = pNextSource;
            pAnimPSX[entry + AnimEntry_DataOffset] = 0;
            pAnimPSX[entry + AnimEntry_FrameInfo] = 0;
        } else {
            pAnimPSX[entry + AnimEntry_DataOffset] =
                pDestBytes - reinterpret_cast<char *>(pAnimPSX) +
                AnimFile_HeaderWords * sizeof(Uint32);
            while (pSourceBytes < pNextSource) {
                *pDestBytes++ = *pSourceBytes++;
            }
        }
    }

    // The hierarchy begins on the next word boundary.
    enum { WordBytes = sizeof(Uint32), WordMask = WordBytes - 1 };
    const Uint32 end = reinterpret_cast<Uint32>(pDestBytes);
    pAnimPSX = reinterpret_cast<Uint32 *>((end + WordMask) & ~WordMask);
    PSXRegion[AnimRegion].pHierarchy = reinterpret_cast<Uint16 *>(pAnimPSX);

    for (int i = 0; i < HierarchyLen / WordBytes; ++i) {
        *pAnimPSX++ = *pAnimHierarchy++;
    }

    NewLen = reinterpret_cast<char *>(pAnimPSX) -
             reinterpret_cast<char *>(PSXRegion[AnimRegion].pPSX);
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
 * Address:   0x80069690
 * int Spool_GetReducedSkater(char *, char *)
 *
 * @param modelFile Skater model filename, without extension.
 * @param animFile Skater animation filename, without extension.
 * @return The model region index.
 */
int Spool_GetReducedSkater(char *modelFile, char *animFile) {
    int ModelRegion;
    int AnimRegion;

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
 * Address:   0x80069768
 * char * Spool_LoadPSH(char *, char **, int *, int)
 *
 * @param pPSHName  Base name of the PSH file, e.g. "boston".
 * @param pHierarchyArray  Receives a pointer to each part name found.
 * @param pPartCount  Receives the number of part names found.
 * @param maxPartNames  Maximum number of part names (unused).
 * @return The loaded PSH buffer, which the part names point into; the caller
 *         owns it.
 */
char * Spool_LoadPSH(
    char *pPSHName, char **pHierarchyArray, int *pPartCount,
    int maxPartNames) {
    char *pData;
    int prefixStringLength;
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
