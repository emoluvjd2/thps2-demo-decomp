#ifndef THPS2_PSXREGION_H
#define THPS2_PSXREGION_H

#include "TYPES.h"
#include "SMODEL.h"

/** PSX files use an eight-character base name and a terminator. */
const Sint32 PSXRegionNameSize = 9;

/** Number of model and environment regions tracked by the spooler. */
const Sint32 PSXRegionCapacity = 20;

/** Stands for no region: in a byte, and in a whole number. */
enum { NoPSXRegion = 0xff, NoRegion = -1 };

/** Builds of a skater. */
enum ESkaterBuild { OrdinaryBuild = 0, KidBuild = 1, BigHeadBuild = 2 };

/** What a region holds: nothing yet, a whole file, or the animations of one without its models. */
enum { RegionEmpty = 0, RegionUsable = 1, RegionAnimationsOnly = 2 };

/** One loadable PSX region slot (64 bytes). */
struct SPSXRegion
{
    char Filename[PSXRegionNameSize];
    Uint8 IsSuper;
    /** RegionEmpty, RegionUsable or RegionAnimationsOnly. */
    Uint8 Usable;
    Uint8 Protected;
    Uint32 *pModelChecksums;
    SModel **ppModels;
    Uint32 *pPSX;
    Uint32 *pAnimFile;
    Uint16 *pHierarchy;
    SHook *pHooks;
    Uint32 *pColourTable;
    Uint32 *pTexWibData;
    Uint32 *pColourPulseData;
    Sint16 *mpAnimTranslation;
    Uint16 NumParts;
    Uint8 Fastable;
    Uint8 TexturesInRAM;
    Uint8 KeepTexturesInRAM;
    Uint8 WhichHeap;
    /** Height the skater's board has been moved by. */
    Uint8 Shift;
    /** Body of the skater's models, from a cheat or a built skater: an ESkaterBuild. */
    Sint8 Build;
    Sint32 Size;
};

/** Twenty loadable PSX region slots, defined by SPOOL.cpp. */
extern SPSXRegion PSXRegion[PSXRegionCapacity];

#endif
