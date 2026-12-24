#ifndef THPS2_PSXFILE_H
#define THPS2_PSXFILE_H

#include "TYPES.h"
#include "globals.h"
#include "SMODEL.h"

/** A PSX file starts with the version, packet offset in bytes and item count. */
enum PSXFileHeader
{
    PSXFile_Version,
    PSXFile_PacketOffset,
    PSXFile_NumItems,
    PSXFile_HeaderWords
};

/** A PSX packet starts with its type and payload length in bytes. */
enum PSXPacketHeader
{
    PSXPacket_Type,
    PSXPacket_NumBytes,
    PSXPacket_HeaderWords
};

/** Packet types recognized by the PSX region loader. Text tags are little-endian. */
enum PSXPacketType
{
    PSXPacket_TextureWibble = 6,
    PSXPacket_ColourPulse = 7,
    PSXPacket_Zone = 10,
    PSXPacket_UncompressedAnimation = 0x2A,
    PSXPacket_CompressedAnimation = 0x2C,
    PSXPacket_Animation = 0x45,
    PSXPacket_Hierarchy = 0x52454948,   // "HIER"
    PSXPacket_ColourTable = 0x73424752, // "RGBs"
    PSXPacket_End = -1
};

/** The animation count precedes the table of clips in both packet formats. */
enum AnimFileHeader
{
    AnimFile_NumAnims,
    AnimFile_HeaderWords
};

/** Each clip has a byte offset and a word describing its frames. */
enum AnimFileEntry
{
    AnimEntry_DataOffset,
    AnimEntry_FrameInfo,
    AnimEntry_Words
};

/** Locate the first packet after the model data. */
static inline u32 *PSXFile_Packets(u32 *psx)
{
    u8 *bytes = (u8 *)psx;
    return (u32 *)(bytes + psx[PSXFile_PacketOffset]);
}

/** Read the number of scene items. */
static inline u32 PSXFile_ItemCount(const u32 *psx)
{
    return psx[PSXFile_NumItems];
}

/** Locate the item array, optionally starting at a given item index. */
static inline SItem *PSXFile_Items(u32 *psx, u32 first = 0)
{
    return (SItem *)(psx + PSXFile_HeaderWords) + first;
}

/** The model count follows the items in a generated region. */
static inline u32 *PSXFile_ModelCountWord(SItem *items, s32 itemCount)
{
    return (u32 *)(items + itemCount);
}

/** Locate the model count from the start of the file. */
static inline u32 *PSXFile_ModelCountWord(u32 *psx, s32 itemCount)
{
    const s32 itemWords = sizeof(SItem) / sizeof(u32);
    return psx + PSXFile_HeaderWords + itemCount * itemWords;
}

/** Read resolved pointers from generated items. Their count precedes the table. */
static inline SModel **PSXFile_Models(SItem *items, s32 itemCount)
{
    return (SModel **)(PSXFile_ModelCountWord(items, itemCount) + 1);
}

/** Access model pointers after ProcessNewPSX has resolved the file offsets. */
static inline SModel **PSXFile_Models(u32 *psx, s32 itemCount)
{
    return (SModel **)(PSXFile_ModelCountWord(psx, itemCount) + 1);
}

/** Read the count stored immediately before the model table. */
static inline u32 PSXFile_ModelCount(SModel *const *models)
{
    return ((const u32 *)models)[-1];
}

#endif // THPS2_PSXFILE_H
