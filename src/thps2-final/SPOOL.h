#ifndef SPOOL_INC_H
#define SPOOL_INC_H

#include "TYPES.h"

struct Item;

/** Finds the loaded environment item with the requested mesh checksum. */
Item *Spool_FindEnviroItem(Uint32 Checksum);

/** Return the mesh checksum of an item's model. */
Uint32 Spool_GetModelChecksum(Item *pItem);

/** Finds a model index by checksum within a loaded PSX region. */
Uint32 Spool_GetModel(Uint32 Checksum, Sint32 Region);

struct Texture;

/** Bytes that all texture entries take, with what the allocator adds to each. */
extern Sint32 TotalTextureUsage;

/** The reflection map. It is always packed at a multiple of its size. */
const Uint32 ReflectionMapTextureChecksum = 0xA61814C4;

/** A texture of the fire jets, which the game does not make. It is packed the same way. */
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

/** Removes everything but the models' color table and checksums from a region's packets. */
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

struct CBruce;

/** Advances the asynchronous PSX spool state machine. */
void Spool_Continue(void);

/** Blocks until all queued PSX work completes. */
void Spool_Sync(void);

/** Loads one skater for a player and returns its region. */
Sint32 Spool_GetReducedSkater(char *name, Sint32 player);

/** Loads an animation file, keeps the animations that are used and returns its region. */
Sint32 Spool_GetReducedAnim(char *pAnimPSXName, Sint32 forGame);

/** Returns what is added to the texture checksums of a player's skater. */
Sint32 Spool_GetChecksumOffset(Sint32 player, Sint32 skater);

/** Added to the texture and palette checksums of the PSX file that is processed. */
extern Sint32 GChecksumOffset;

/** Whether the smooth cheat may change the palettes of the PSX file that is processed. */
extern Sint32 GAllowSmoothCheat;

/** Room that most callers of Spool_LoadPSH have for the names. */
enum { MaxPartNames = 32 };

/** Load a PSH file and collect the names of its parts and of their parents. */
char *Spool_LoadPSH(char *pPSHName, char **pHierarchyArray, char **pGroupArray, Sint32 *pPartCount, Sint32 maxPartNames);

/** Collect the names from a PSH file that is loaded already. */
char *Spool_LoadPSHBuffer(char *pPSHBuffer, char *pPSHName, char **pHierarchyArray, char **pGroupArray, Sint32 *pPartCount, Sint32 maxPartNames);

struct SModel;
struct SPSXRegion;

/** List the checksums of the textures that a model's faces use, each once. */
void Spool_BuildChecksumList(SPSXRegion *pRegion, SModel *pModel, Uint32 *pChecksumList, Sint32 *pChecksumCount);

/** Add an offset to every texture and palette checksum of an unprocessed PSX file. */
void Spool_ModifyChecksums(Uint32 *pPSX, Sint32 offset);

/** Claim an unused PSX region and clear its fields. */
Sint32 Spool_InitRegion(void);

/** Meant to remove the textures of the library regions, but does nothing. */
void Spool_RemoveLibraryTextures(void);

/** Return the checksum of the texture on a skater's board that uses the most colors. */
Uint32 Spool_GetBoardChecksum(CBruce *pBruce);

/** One linked animation packet owned by the spooler. */
typedef struct AnimPacket
{
    Uint32 *pPacket;
    AnimPacket *pNext;
} SAnimPacket;

/** Count the different colors of a loaded texture. */
Sint32 Spool_CountColors(Uint32 checksum);

/** Newest registered animation packet. */
extern SAnimPacket *AnimPackets;

#endif // SPOOL_INC_H
