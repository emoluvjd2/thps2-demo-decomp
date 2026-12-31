#ifndef THPS2_PSXFILE_H
#define THPS2_PSXFILE_H

#include "TYPES.h"
#include "globals.h"
#include "SMODEL.h"

/** A PSX file starts with the version, packet offset in bytes and item count. */
enum PSXFileHeader { CFILE_VERSION, CFILE_PACKETSOFFSET, CFILE_NUMITEMS, CFILE_ITEMS };

/** A PSX packet starts with its type and payload length in bytes. */
enum PSXPacketHeader { PSXPacket_Type, PSXPacket_NumBytes, PSXPacket_HeaderWords };

/** Packet types recognized by the PSX region loader. Text tags are little-endian. */
enum PSXPacketType {
    PK_TEXTUREWIBBLE = 6,
    PK_COLOURPULSE = 7,
    PK_ZONE = 10,
    PK_3DANIM = 0x2A,
    PK_COMPRESSED3DANIM = 0x2C,
    PK_ANIMATIONINFO = 0x45,
    PK_HIERARCHY = 0x52454948,     // "HIER"
    PK_VERTEXCOLOURS = 0x73424752, // "RGBs"
    PK_END = -1
};

/** The animation count precedes the table of clips in both packet formats. */
enum AnimFileHeader { AnimFile_NumAnims, AnimFile_HeaderWords };

/** Each clip has a byte offset and a word describing its frames. */
enum AnimFileEntry { AnimEntry_DataOffset, AnimEntry_FrameInfo, AnimEntry_Words };

/** Locate the first packet after the model data. */
#define PSXFile_Packets(psx) ((Uint32 *)((Uint8 *)(psx) + (psx)[CFILE_PACKETSOFFSET]))

/** Read the number of scene items. */
#define PSXFile_ItemCount(psx) ((psx)[CFILE_NUMITEMS])

/** Locate the item array. */
#define PSXFile_Items(psx) ((SItem *)((psx) + CFILE_ITEMS))

/** Locate the model count, which follows the items. */
#define PSXFile_ModelCountWord(psx, itemCount) ((Uint32 *)(PSXFile_Items(psx) + (itemCount)))

/** Locate the table of models. ProcessNewPSX turns its file offsets into pointers. */
#define PSXFile_Models(psx, itemCount) ((SModel **)(PSXFile_ModelCountWord(psx, itemCount) + 1))

/** Locate the table of models from the item array. */
#define PSXFile_ItemModels(items, itemCount) ((SModel **)((Uint32 *)((items) + (itemCount)) + 1))

/** Read the count stored immediately before the model table. */
#define PSXFile_ModelCount(models) (((Uint32 *)(models))[-1])

/** Return one model of a resolved model table. */
static inline SModel *PSXFile_Model(SModel **models, Sint32 index)
{
    return models[index];
}

#endif // THPS2_PSXFILE_H
