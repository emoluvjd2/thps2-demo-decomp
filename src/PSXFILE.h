#ifndef THPS2_PSXFILE_H
#define THPS2_PSXFILE_H

#include "globals.h"

struct SModel;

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
static inline Uint32 *PSXFile_Packets(Uint32 *psx)
{
    return (Uint32 *)((Uint8 *)psx + psx[PSXFile_PacketOffset]);
}

/** Read the number of scene items. */
static inline Uint32 PSXFile_ItemCount(const Uint32 *psx)
{
    return psx[PSXFile_NumItems];
}

/** Locate the item array, optionally starting at a given item index. */
static inline Item *PSXFile_Items(Uint32 *psx, Uint32 first = 0)
{
    return reinterpret_cast<Item *>(psx + PSXFile_HeaderWords) + first;
}

/** In generated regions a word for the count precedes the model addresses. */
static inline Uint32 *PSXFile_GeneratedModels(Item *items, int itemCount)
{
    return (Uint32 *)(items + itemCount) + 1;
}

/** Locate the model count from the start of the file. */
static inline Uint32 *PSXFile_ModelCountWord(Uint32 *psx, int itemCount)
{
    const int itemWords = sizeof(Item) / sizeof(Uint32);
    return psx + PSXFile_HeaderWords + itemCount * itemWords;
}

/** Access model pointers after ProcessNewPSX has resolved the file offsets. */
static inline SModel **PSXFile_Models(Uint32 *psx, int itemCount)
{
    return (SModel **)(PSXFile_ModelCountWord(psx, itemCount) + 1);
}

/** Read the count stored immediately before the model table. */
static inline Uint32 PSXFile_ModelCount(SModel *const *models)
{
    return ((const Uint32 *)models)[-1];
}

#endif // THPS2_PSXFILE_H
