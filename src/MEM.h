#ifndef MEM_INC_H
#define MEM_INC_H

#include "TYPES.h"

// HeapDefs holds a half-open interval for each runtime heap.
static const s32 SmallHeap = 0;
static const s32 BigHeap = 1;
static const s32 HeapCount = 2;
static const s32 HeapStart = 0;
static const s32 HeapEnd = 1;

/**
 * Free blocks use both words. Mem_New returns the address of the Next
 * field so that an allocated block can reuse that word for its payload.
 */
struct SBlockHeader
{
    s32 ParentHeap : 4;
    u32 Size : 28;
    SBlockHeader *Next;
};

/** One word remains before the public payload for the heap and size. */
static const s32 MemAllocationOverhead = sizeof(u32);

/** Linker-provided start address used to place the two runtime heaps. */
extern s32 TopOfCode;

/** Allocated bytes and address-ordered free lists for both heaps. */
extern s32 Used[HeapCount];
extern SBlockHeader *FirstFreeBlock[HeapCount];

/** Start and exclusive end addresses established by Init_ResetMemory. */
extern u32 HeapDefs[HeapCount][2];

/** Nonzero when the big heap has reached the threshold for reducing effects. */
extern s32 LowMemory;

/** Insert a block into a heap's free list, coalescing adjacent blocks. */
void AddToFreeList(SBlockHeader *pNewFreeBlock, s32 Heap);

/** Initializes both game-memory heaps. */
void Mem_Init(void);

/** Allocate a block from the first suitable hole in the selected heap. */
void *Mem_NewX(u32 size, s32 Heap, s32 AssertOnFailure);

/** Allocate from the highest suitable free block in the big heap. */
void *Mem_NewTop(u32 size);

/** Return an internal allocation to its owning heap. */
void Mem_DeleteX(void *p);

/** Shrink an internal allocation and free the tail block. */
void Mem_ShrinkX(void *p, u32 newsize);

/** Read the payload size stored in an internal block header. */
s32 Mem_GetBlockSizeX(void *p);

/** Returns the number of unallocated bytes in one heap. */
s32 Mem_GetFree(char heap);

/** Copies a byte range from source to destination. */
void Mem_Copy(void *dest, void *source, s32 bytes);

/** Allocates one game-memory block. */
void *Mem_New(u32 size, s32 Heap, s32 AssertOnFailure);

/** Releases one game-memory block. */
void Mem_Delete(void *p);

/** Shrinks one allocated game-memory block. */
void Mem_Shrink(void *p, u32 newsize);

/** Returns the usable size of one allocated game-memory block. */
s32 Mem_GetBlockSize(void *p);

#endif // MEM_INC_H
