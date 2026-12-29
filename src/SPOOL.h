#ifndef SPOOL_INC_H
#define SPOOL_INC_H

#include "TYPES.h"

struct Item;

/** Finds the loaded environment item with the requested mesh checksum. */
Item *Spool_FindEnviroItem(Uint32 Checksum);

/** Keep a copy of the start of a region's file before it is processed. */
void Spool_SavePreview(Sint32 region);

/** Put the start of a region's file back as it was and free the copy. */
void Spool_RestorePreview(Sint32 region);

/** Finds a model index by checksum within a loaded PSX region. */
Uint32 Spool_GetModel(Uint32 Checksum, Sint32 Region);

struct Texture;

/** Word indices in the header of a texture in a PSX file. Pixel data follows the dimensions. */
enum PSXTextureHeader
{
    PSXTexture_Flags,
    PSXTexture_NumColors,
    PSXTexture_PaletteChecksum,
    PSXTexture_TextureIndex,
    PSXTexture_Dimensions,
    PSXTexture_HeaderWords
};

/** Bytes that all texture entries take, with what the allocator adds to each. */
extern Sint32 TotalTextureUsage;

/** The reflection map also supplies the texture for protected smoke jets. */
const Uint32 ReflectionMapTextureChecksum = 0xCCE0187C;

/** Texture of the fire jets. */
const Uint32 SmokeJetTextureChecksum = 0x68B7B136;

/** Finds the loaded texture entry with the requested checksum. */
Texture *Spool_FindTextureEntry(Uint32 checksum);

/** Initializes the PSX spool and streaming state. */
void Spool_Init(void);

/** Finds an unused PSX region slot. */
Sint32 Spool_FreeRegion(void);

/** Returns the place behind the packets of a PSX file, where the checksums of the models start. */
Uint32 *Spool_SkipPackets(Uint32 *pPSX);

/** Decrements texture references owned by one PSX region. */
void DecrementTextureUsage(Sint32 region);

/** Releases texture entries whose usage count reached zero. */
void Spool_RemoveUnusedTextures(void);

/** Processes the newly loaded PSX payload in one region slot. */
void ProcessNewPSX(Sint32 region);

/** Returns which part of the level a region holds, or NoEnvIndex. */
Sint32 Spool_GetEnvIndex(Sint32 region);

/** Stands for no part of the level. */
enum { NoEnvIndex = -1 };

/** Finds a loaded PSX region by name. */
Sint32 Spool_FindRegion(char *pName);

/** Clears a loaded PSX region by name. */
void Spool_ClearPSX(char *pName);

/** Clears one PSX region with the requested cleanup policy. */
void ClearRegion(Sint32 Region, Sint32 cleanuptextures, Sint32 KeepInMemory);

/** Clears both environment region slots. */
void Spool_ClearEnvironmentRegions(void);

/** Removes the packets from a region that only needs its models. */
void Spool_StripAnim(Sint32 Region);

/** Removes the models from an animation region and all animations that are not listed. */
void Spool_StripModel(Sint32 AnimRegion, Sint16 *pAnimationList);

/** Clears every unprotected PSX region, and the level. */
void Spool_ClearAllPSXs(void);

/**
 * Request types for Spool_PSX: a file of models or animations, a part of the
 * level, or a file that is loaded without being processed.
 */
enum { FILE_PSX = 0, FILE_ENVPSX = 1 };
static const Sint32 FILE_PSX_NOPROCESS = 2;

/** Queues a PSX file and returns its assigned region slot. */
Sint32 Spool_PSX(char *Name, Sint32 IsEnviro, Sint32 KeepTextures, Sint32 WhichHeap);

/** Advances the asynchronous PSX spool state machine. */
void Spool_Continue(void);

/** Blocks until all queued PSX work completes. */
void Spool_Sync(void);

/** True while a file is loading or a PSX request is pending. */
bool Spool_Busy(void);

/** Loads the reduced model and animation pair for one skater. */
Sint32 Spool_GetReducedSkater(char *modelFile, char *animFile);

/** Loads a PSH file and collects the names of its parts. */
char *Spool_LoadPSH(
    char *pPSHName, char **pHierarchyArray, Sint32 *pPartCount,
    Sint32 maxPartNames);

/** One linked animation packet owned by the spooler. */
typedef struct AnimPacket {
    Uint32 *pPacket;
    AnimPacket *pNext;
} SAnimPacket;

/** Room that most callers of Spool_LoadPSH have for the names. */
enum { MaxPartNames = 32 };

#endif // SPOOL_INC_H
