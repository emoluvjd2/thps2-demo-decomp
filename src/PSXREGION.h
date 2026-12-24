#ifndef THPS2_PSXREGION_H
#define THPS2_PSXREGION_H

#include "TYPES.h"
#include "SMODEL.h"

/** PSX files use an eight-character base name and a terminator. */
const s32 PSXRegionNameSize = 9;

/** Number of model and environment regions tracked by the spooler. */
const s32 PSXRegionCapacity = 40;

/** One loadable PSX region slot (64 bytes). */
struct SPSXRegion {
    char Filename[PSXRegionNameSize];
    u8 IsSuper;
    u8 Usable;
    u8 Protected;
    u32 *pModelChecksums;
    SModel **ppModels;
    u32 *pPSX;
    u32 *pAnimFile;
    u16 *pHierarchy;
    SHook *pHooks;
    u32 *pColourTable;
    u32 *pTexWibData;
    u32 *pColourPulseData;
    s16 *mpAnimTranslation;
    u16 NumParts;
    u8 Fastable;
    u8 TexturesInRAM;
    u8 KeepTexturesInRAM;
    u8 WhichHeap;
    char Pad[2];
    s32 Size;
};

/** Forty loadable PSX region slots, defined by SPOOL.cpp. */
extern SPSXRegion PSXRegion[PSXRegionCapacity];

#endif
