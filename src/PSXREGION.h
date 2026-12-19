#ifndef THPS2_PSXREGION_H
#define THPS2_PSXREGION_H

struct SModel;
struct SHook;

/** One loadable PSX region slot (64 bytes). */
struct SPSXRegion {
    char Filename[9];
    unsigned char IsSuper;
    unsigned char Usable;
    unsigned char Protected;
    unsigned int *pModelChecksums;
    struct SModel **ppModels;
    unsigned int *pPSX;
    unsigned int *pAnimFile;
    unsigned short *pHierarchy;
    struct SHook *pHooks;
    unsigned int *pColourTable;
    unsigned int *pTexWibData;
    unsigned int *pColourPulseData;
    short *mpAnimTranslation;
    unsigned short NumParts;
    unsigned char Fastable;
    unsigned char TexturesInRAM;
    unsigned char KeepTexturesInRAM;
    unsigned char WhichHeap;
    char Pad[2];
    int Size;
};

/** Forty loadable PSX region slots, defined by SPOOL.cpp. */
extern SPSXRegion PSXRegion[40];

#endif
