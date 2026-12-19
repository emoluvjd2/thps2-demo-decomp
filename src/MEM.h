#ifndef MEM_INC_H
#define MEM_INC_H

#include "LOWMEMORY.h"

/** Header stored immediately before each allocator payload. */
struct SBlockHeader
{
    signed int ParentHeap : 4;
    unsigned int Size : 28;
    SBlockHeader *Next;
};

/** Linker-provided start address used to place the two runtime heaps. */
extern int TopOfCode;

/** Bottom and top address of each heap, defined by MEM.cpp. */
extern unsigned int HeapDefs[2][2];

/** Allocated byte count of each heap, defined by MEM.cpp. */
extern int Used[2];

/** Head of each heap's address-ordered free list. */
extern SBlockHeader *FirstFreeBlock[2];

/** Insert a block into a heap's free list, coalescing adjacent blocks. */
void AddToFreeList(SBlockHeader *pNewFreeBlock, int Heap);

/** Initializes both game-memory heaps. */
void Mem_Init(void);

/** Allocate a block from the first suitable hole in the selected heap. */
void *Mem_NewX(unsigned int size, int Heap, int AssertOnFailure);

/** Allocate from the highest suitable free block in the big heap. */
void *Mem_NewTop(unsigned int size);

/** Return an internal allocation to its owning heap. */
void Mem_DeleteX(void *p);

/** Shrink an internal allocation and free the tail block. */
void Mem_ShrinkX(void *p, unsigned int newsize);

/** Read the payload size stored in an internal block header. */
int Mem_GetBlockSizeX(void *p);

/** Returns the number of unallocated bytes in one heap. */
int Mem_GetFree(char heap);

/** Copies a byte range from source to destination. */
void Mem_Copy(void *dest, void *source, int bytes);

/** Allocates one game-memory block. */
void *Mem_New(unsigned int size, int Heap, int AssertOnFailure);

/** Releases one game-memory block. */
void Mem_Delete(void *p);

/** Shrinks one allocated game-memory block. */
void Mem_Shrink(void *p, unsigned int newsize);

/** Returns the usable size of one allocated game-memory block. */
int Mem_GetBlockSize(void *p);

#endif // MEM_INC_H
