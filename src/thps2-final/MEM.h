#ifndef MEM_INC_H
#define MEM_INC_H

#include "TYPES.h"

// HeapDefs holds a half-open interval for each runtime heap.
static const Sint32 SMALLHEAP = 0;
static const Sint32 BIGHEAP = 1;
static const Sint32 MAXHEAPS = 2;
// Where the interval starts and where it ends.
static const Sint32 HBOT = 0;
static const Sint32 HTOP = 1;

/**
 * Free blocks use both words. Mem_New returns the address of the Next
 * field so that an allocated block can reuse that word for its payload.
 */
struct SBlockHeader
{
    Sint32 ParentHeap : 4;
    Uint32 Size : 28;
    SBlockHeader *Next;
};

/** One word remains before the public payload for the heap and size. */
static const Sint32 MemAllocationOverhead = sizeof(Uint32);

/** Where the program ends and the heaps can start, defined by ADDRESS.S. */
extern Sint32 TopOfCode;

/** Allocated bytes of each heap, and its free blocks in order of address. */
extern Sint32 Used[MAXHEAPS];
extern SBlockHeader *FirstFreeBlock[MAXHEAPS];

/** Start and exclusive end addresses established by Init_ResetMemory. */
extern Uint32 HeapDefs[MAXHEAPS][2];

/** Nonzero when the big heap has reached the threshold for reducing effects. */
extern Sint32 LowMemory;

/** Insert a block into a heap's free list, coalescing adjacent blocks. */
void AddToFreeList(SBlockHeader *pNewFreeBlock, Sint32 Heap);

/** Initializes both game-memory heaps. */
void Mem_Init(void);

/** Allocate a block from the first suitable hole in the selected heap, or at a given address. */
void *Mem_NewX(Uint32 size, Sint32 Heap, Sint32 AssertOnFailure, void *Location);

/** Allocate from the highest suitable free block in the big heap. */
void *Mem_NewTop(Uint32 size);

/** Return an internal allocation to its owning heap. */
void Mem_DeleteX(void *p);

/** Shrink an internal allocation and free the tail block. */
void Mem_ShrinkX(void *p, Uint32 newsize);

/** Read the payload size stored in an internal block header. */
Sint32 Mem_GetBlockSizeX(void *p);

/** Returns the number of unallocated bytes in one heap. */
Sint32 Mem_GetFree(char heap);

/** Report the use of the heaps. The game has no report and returns 0. */
Sint32 Mem_SuperDebugUsage(void);

/** Leave a block out of the checks of the heaps. The game has no such checks. */
void Mem_NoCheck(void *p);

/** Look for blocks that were never deleted. Empty in the game. */
void SuperMem_CheckForLeaks(void);

/** Copies a byte range from source to destination. */
void Mem_Copy(void *dest, void *source, Sint32 bytes);

/** Copies a byte range that need not be aligned. */
void Mem_CopyBytes(void *dest, void *source, Sint32 bytes);

/** Exchanges the contents of two byte ranges. */
void Mem_Swap(void *a, void *b, Sint32 bytes);

/** Allocates one game-memory block. */
void *Mem_New(Uint32 size, Sint32 Heap, Sint32 AssertOnFailure, void *Location = 0);

/** Releases one game-memory block. */
void Mem_Delete(void *p);

/** Shrinks one allocated game-memory block. */
void Mem_Shrink(void *p, Uint32 newsize);

/** Returns the usable size of one allocated game-memory block. */
Sint32 Mem_GetBlockSize(void *p);

#endif // MEM_INC_H
