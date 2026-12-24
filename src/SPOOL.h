#ifndef SPOOL_INC_H
#define SPOOL_INC_H

#include "TYPES.h"

struct Item;

/** Finds the loaded environment item with the requested mesh checksum. */
Item *Spool_FindEnviroItem(Uint32 Checksum);

/** Save and restore the model prefix modified when processing a preview. */
void Spool_SavePreview(Sint32 region);
void Spool_RestorePreview(Sint32 region);

/** Finds a model index by checksum within a loaded PSX region. */
Uint32 Spool_GetModel(Uint32 checksum, Sint32 region);

struct Texture;

/** Texture records, including one allocator word per record. */
extern Sint32 TotalTextureUsage;

/** The reflection map also supplies the texture for protected smoke jets. */
const Uint32 ReflectionMapTextureChecksum = 0xCCE0187C;

/** Texture used by the other smoke-jet command. */
const Uint32 SmokeJetTextureChecksum = 0x68B7B136;

/** Finds the loaded texture entry with the requested checksum. */
Texture *Spool_FindTextureEntry(Uint32 checksum);

/** Initializes the PSX spool and streaming state. */
void Spool_Init(void);

/** Finds an unused PSX region slot. */
Sint32 Spool_FreeRegion(void);

/** Advances past the tagged packet prefix in a PSX payload. */
Uint32 *Spool_SkipPackets(Uint32 *fileBase);

/** Decrements texture references owned by one PSX region. */
void DecrementTextureUsage(Sint32 region);

/** Releases texture entries whose usage count reached zero. */
void Spool_RemoveUnusedTextures(void);

/** Processes the newly loaded PSX payload in one region slot. */
void ProcessNewPSX(Sint32 region);

/** Return the environment slot for a loaded region, or -1 if neither slot matches. */
Sint32 Spool_GetEnvIndex(Sint32 region);

/** Finds a loaded PSX region by name. */
Sint32 Spool_FindRegion(char *name);

/** Clears a loaded PSX region by name. */
void Spool_ClearPSX(char *regionName);

/** Clears one PSX region with the requested cleanup policy. */
void ClearRegion(Sint32 region, Sint32 cleanupTextures, Sint32 keepInMemory);

/** Clears both environment region slots. */
void Spool_ClearEnvironmentRegions(void);

/** Strips unused animation data from one PSX region. */
void Spool_StripAnim(Sint32 region);

/** Strips model data using a terminated mesh-index list. */
void Spool_StripModel(Sint32 region, Sint16 *meshIndices);

/** Clears every non-persistent PSX region. */
void Spool_ClearAllPSXs(void);

/** Leave the new PSX region unprocessed until the caller releases it. */
static const Sint32 LoadRawRegion = 2;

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

/** Loads and parses a PSH hierarchy-name table. */
char *Spool_LoadPSH(
    char *pPSHName, char **pHierarchyArray, Sint32 *pPartCount,
    Sint32 maxPartNames);

/** One linked animation packet owned by the spooler. */
typedef struct AnimPacket {
    Uint32 *pPacket;
    struct AnimPacket *pNext;
} SAnimPacket;

#endif // SPOOL_INC_H
