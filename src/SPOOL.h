#ifndef SPOOL_INC_H
#define SPOOL_INC_H

struct Item;

/** Finds the loaded environment item with the requested mesh checksum. */
Item *Spool_FindEnviroItem(unsigned int Checksum);

/** Finds a model index by checksum within a loaded PSX region. */
unsigned int Spool_GetModel(unsigned int checksum, int region);

struct Texture;
struct SAnimFrame;

/** The reflection map also supplies the texture for protected smoke jets. */
const unsigned int ReflectionMapTextureChecksum = 0xCCE0187C;

/** Texture used by the other smoke-jet command. */
const unsigned int SmokeJetTextureChecksum = 0x68B7B136;

/** Finds the loaded texture entry with the requested checksum. */
Texture *Spool_FindTextureEntry(unsigned int checksum);

/** Finds the loaded animation-frame sequence with the requested name. */
SAnimFrame *Spool_FindAnim(char *name);

/** Initializes the PSX spool and streaming state. */
void Spool_Init(void);

/** Finds an unused PSX region slot. */
int Spool_FreeRegion(void);

/** Advances past the tagged packet prefix in a PSX payload. */
unsigned int *Spool_SkipPackets(unsigned int *fileBase);

/** Decrements texture references owned by one PSX region. */
void DecrementTextureUsage(int region);

/** Releases texture entries whose usage count reached zero. */
void Spool_RemoveUnusedTextures(void);

/** Processes the newly loaded PSX payload in one region slot. */
void ProcessNewPSX(int region);

/** Return the environment slot for a loaded region, or -1 if neither slot matches. */
int Spool_GetEnvIndex(int region);

/** Finds a loaded PSX region by name. */
int Spool_FindRegion(char *name);

/** Clears a loaded PSX region by name. */
void Spool_ClearPSX(char *regionName);

/** Clears one PSX region with the requested cleanup policy. */
void ClearRegion(int region, int cleanupTextures, int keepInMemory);

/** Clears both environment region slots. */
void Spool_ClearEnvironmentRegions(void);

/** Strips unused animation data from one PSX region. */
void Spool_StripAnim(int region);

/** Strips model data using a terminated mesh-index list. */
void Spool_StripModel(int region, short *meshIndices);

/** Clears every non-persistent PSX region. */
void Spool_ClearAllPSXs(void);

/** Queues a PSX file and returns its assigned region slot. */
int Spool_PSX(char *Name, int IsEnviro, int KeepTextures, int WhichHeap);

/** Advances the asynchronous PSX spool state machine. */
void Spool_Continue(void);

/** Blocks until all queued PSX work completes. */
void Spool_Sync(void);

/** Loads the reduced model and animation pair for one skater. */
int Spool_GetReducedSkater(char *modelFile, char *animFile);

/** Loads and parses a PSH hierarchy-name table. */
char *Spool_LoadPSH(
    char *pPSHName, char **pHierarchyArray, int *pPartCount,
    int maxPartNames);

/** One pending spool request in the packed global queue. */
struct SQueue {
    char Name[13];
    unsigned char Occupied;
    unsigned char FileType;
    unsigned char Region;
    unsigned char KeepTextures;
};

#endif // SPOOL_INC_H
