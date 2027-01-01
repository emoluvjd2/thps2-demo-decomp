// MEM.cpp -- Game heap allocator.

#include "TYPES.h"
#include "MEM.h"
#include <LIMITS.H>
#include <STDIO.H>
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

/** Sizes are rounded up to whole words, and new memory is filled with this pattern. */
static const Uint32 WordMask = sizeof(Uint32) - 1;
static const Uint32 AllocationFill = 0x33333333;

/** Counts of blocks allocated and deleted. Nothing uses them. */
Sint32 Mem_NumNew = 0;
Sint32 Mem_NumDelete = 0;

/**
 * Paints an upright stripe, 50 pixels wide, in one color, then stops for good.
 * Called when a heap is full: red for the big heap, blue for the small one.
 * The blue never shows, since what is asked of the small heap comes from the
 * big one too.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
static void Bang(Uint8 r, Uint8 g, Uint8 b)
{
    static RECT bg = {100, 0, 50, 256};

    ClearImage(&bg, r, g, b);
    for (;;)
        ;
}

/** Bottom and top address of each heap. */
Uint32 HeapDefs[MAXHEAPS][2] = {};

/** Whether the big heap is nearly full, so that effects have to be left out. */
Sint32 LowMemory = 0;

/** Big-heap usage (98% of its size) at which LowMemory is set. */
static Uint32 CriticalBigHeapUsage = 0;

/** Number of the last allocation. It is counted, but nothing reads it. */
static Uint32 UniqueIndentifier = 0;

/** The block that starts a number of bytes past an address in a heap. */
#define BLOCK_AT(pAddress, bytes) ((SBlockHeader *)((Uint8 *)(pAddress) + (bytes)))

/** The block that an address from Mem_NewX belongs to. */
#define GETBLOCKHEADER(p) ((SBlockHeader *)(p) - 1)

/** Where a block ends and the next one starts. */
#define FREEAFTER(pBlock) BLOCK_AT((pBlock) + 1, (pBlock)->Size)

/** Note whether the big heap is nearly full now, after its use has changed. */
#define CHECK_LOW_MEMORY(heap)                      \
    {                                               \
        if ((heap) == BIGHEAP)                      \
        {                                           \
            if (Used[heap] >= CriticalBigHeapUsage) \
                LowMemory = 1;                      \
            else                                    \
                LowMemory = 0;                      \
        }                                           \
    }

/** Fill a new block with a pattern that shows memory nobody has written to yet. */
#define ClearMem(pBlock, size)                                  \
    {                                                           \
        Uint32 *pMem = (Uint32 *)((pBlock) + 1);                \
        for (Sint32 ii = 0; ii < (size) / sizeof(Uint32); ii++) \
            *pMem++ = AllocationFill;                           \
    }

/**
 * Inserts a block into a heap's address-ordered free list and coalesces
 * physically adjacent blocks.
 *
 * @param pNewFreeBlock  Block to return to the free list.
 * @param Heap  Heap whose free list owns the block.
 */
void AddToFreeList(SBlockHeader *pNewFreeBlock, Sint32 Heap)
{
    SBlockHeader *pAfter = FirstFreeBlock[Heap];
    SBlockHeader *pBefore = 0;

    while (pAfter < pNewFreeBlock && pAfter)
    {
        pBefore = pAfter;
        pAfter = pAfter->Next;
    }

    // Merge into the preceding block, including the following block if contiguous.
    if (pBefore != 0)
    {
        if (FREEAFTER(pBefore) == pNewFreeBlock)
        {
            if (FREEAFTER(pNewFreeBlock) == pAfter)
            {
                pBefore->Next = pAfter->Next;
                pBefore->Size += pNewFreeBlock->Size + pAfter->Size + 2 * sizeof(SBlockHeader);
            }
            else
            {
                pBefore->Size += pNewFreeBlock->Size + sizeof(SBlockHeader);
            }
            return;
        }
        pBefore->Next = pNewFreeBlock;
    }
    else
    {
        FirstFreeBlock[Heap] = pNewFreeBlock;
    }

    // The new block remains the head of this free span.
    if (FREEAFTER(pNewFreeBlock) == pAfter)
    {
        pNewFreeBlock->Next = pAfter->Next;
        pNewFreeBlock->Size += pAfter->Size + sizeof(SBlockHeader);
    }
    else
    {
        pNewFreeBlock->Next = pAfter;
    }
}

/**
 * Initializes both memory heaps.
 */
void Mem_Init(void)
{
    printf("Heap sizes: ");

    for (Sint32 i = 0; i < MAXHEAPS; i++)
    {
        FirstFreeBlock[i] = 0;
        Used[i] = 0;

        SBlockHeader *pAllFreeMem = (SBlockHeader *)HeapDefs[i][HBOT];
        pAllFreeMem->Size = HeapDefs[i][HTOP] - HeapDefs[i][HBOT] - sizeof(SBlockHeader);
        AddToFreeList(pAllFreeMem, i);

        printf("Heap %d: %ld bytes, ", i, HeapDefs[i][HTOP] - HeapDefs[i][HBOT]);
    }

    printf("\n");
    CriticalBigHeapUsage = (98 * (HeapDefs[BIGHEAP][HTOP] - HeapDefs[BIGHEAP][HBOT])) / 100;
}

/** Nothing uses this one. */
Sint32 ReturnAddress = 12345;

/** Bytes taken from each heap, block headers included. */
Sint32 Used[MAXHEAPS] = {0};

/** Free blocks of each heap, in order of address. */
SBlockHeader *FirstFreeBlock[MAXHEAPS] = {0};

/**
 * Allocates a block from the first suitable hole in the selected heap.
 * Requests for the small heap go to Mem_NewTop, which uses the highest
 * suitable block of the big heap. The payload is rounded up to whole words
 * and filled with the allocator's pattern.
 *
 * @param size  Buffer size in bytes.
 * @param Heap  Heap from which to allocate.
 * @param AssertOnFailure  Whether allocation failure should stop in Bang.
 * @param Location  Address the payload must have, or null for any.
 * @return Pointer to the allocated payload, or null on failure.
 */
void *Mem_NewX(Uint32 size, Sint32 Heap, Sint32 AssertOnFailure, void *Location)
{
    if (Heap == SMALLHEAP)
    {
        return Mem_NewTop(size);
    }

    UniqueIndentifier = (UniqueIndentifier + 1) & INT_MAX;
    size = (size + WordMask) & ~WordMask;

    if (Location)
    {
        // Take the free block that reaches past the end of the new one. Nothing in the game
        // asks for an address.
        SBlockHeader *pBlock = FirstFreeBlock[Heap];
        SBlockHeader *pLast = 0;
        while ((Uint8 *)pBlock + pBlock->Size < (Uint8 *)Location + (size + sizeof(SBlockHeader)) && pBlock->Next)
        {
            pLast = pBlock;
            pBlock = pBlock->Next;
        }

        printf("Placement Mem_New: found pblock for placement new @ %u.  blockaddr %u, size %u \n", Location, pBlock, pBlock->Size);
        printf("Placement Mem_New: pblock valid \n");
        printf("Placement Mem_New: - \n");
        printf("    pBlock    %u  %d  %d\n", pBlock, sizeof(SBlockHeader), pBlock->Size);

        SBlockHeader *pBlockNew = GETBLOCKHEADER(Location);
        SBlockHeader *pLeftOver = BLOCK_AT(pBlockNew, size + sizeof(SBlockHeader));
        if ((Uint8 *)pBlock + pBlock->Size > (Uint8 *)pBlockNew + size + sizeof(SBlockHeader))
        {
            pLeftOver->Size = (Uint8 *)FREEAFTER(pBlock) - (Uint8 *)(pLeftOver + 1);
            pBlock->Size = (Uint8 *)pBlockNew - (Uint8 *)pBlock - sizeof(SBlockHeader);
            pBlockNew->Size = size;
            printf("    BlockA    %u  %d  %d\n", pBlock, sizeof(SBlockHeader), pBlock->Size);
            printf("    BlockNew  %u  %d  %d  %d\n", pBlockNew, sizeof(SBlockHeader), pBlockNew->Size, size);
            printf("    BlockB    %u  %d  %d\n", pLeftOver, sizeof(SBlockHeader), pLeftOver->Size);
            pBlock->ParentHeap = Heap;
            pLeftOver->ParentHeap = Heap;
            pBlockNew->ParentHeap = Heap;
            Used[Heap] += sizeof(SBlockHeader) + pBlockNew->Size;
            AddToFreeList(pLeftOver, Heap);

            ClearMem(pBlockNew, size);
            CHECK_LOW_MEMORY(Heap);

            return pBlockNew + 1;
        }
        else
        {
            // A mistake of the original without effect: this returns the start of the free
            // block, even when the address lies further in.
            if (pLast)
            {
                pLast->Next = pBlock->Next;
            }
            else
            {
                FirstFreeBlock[Heap] = pBlock->Next;
            }

            pBlock->ParentHeap = Heap;
            Used[Heap] += sizeof(SBlockHeader) + pBlock->Size;

            ClearMem(pBlock, size);
            CHECK_LOW_MEMORY(Heap);

            return pBlock + 1;
        }
    }

    SBlockHeader *pBlock = FirstFreeBlock[Heap];
    SBlockHeader *pLast = 0;
    while (pBlock->Size < size && pBlock->Next)
    {
        pLast = pBlock;
        pBlock = pBlock->Next;
    }

    if (pBlock->Size < size)
    {
        if (AssertOnFailure)
        {
            if (Heap == BIGHEAP)
            {
                Bang(128, 0, 0);
            }
            else if (Heap == SMALLHEAP)
            {
                Bang(0, 0, 128);
            }
        }
        return 0;
    }

    if (pBlock->Size > size + sizeof(SBlockHeader))
    {
        SBlockHeader *pLeftOver = BLOCK_AT(pBlock, size + sizeof(SBlockHeader));
        pLeftOver->Size = pBlock->Size - size - sizeof(SBlockHeader);

        if (pLast)
        {
            pLast->Next = pBlock->Next;
        }
        else
        {
            FirstFreeBlock[Heap] = pBlock->Next;
        }

        pBlock->ParentHeap = Heap;
        pBlock->Size = size;
        Used[Heap] += sizeof(SBlockHeader) + pBlock->Size;
        AddToFreeList(pLeftOver, Heap);

        ClearMem(pBlock, size);
        CHECK_LOW_MEMORY(Heap);

        return pBlock + 1;
    }
    else
    {
        if (pLast)
        {
            pLast->Next = pBlock->Next;
        }
        else
        {
            FirstFreeBlock[Heap] = pBlock->Next;
        }

        pBlock->ParentHeap = Heap;
        Used[Heap] += sizeof(SBlockHeader) + pBlock->Size;

        ClearMem(pBlock, size);
        CHECK_LOW_MEMORY(Heap);

        return pBlock + 1;
    }
}

/**
 * Allocates from the highest suitable free block in the big heap.
 * The last fitting block is selected to keep this allocation near the top;
 * when it is split, the allocated block is carved from that block's end.
 * Without a block that is large enough the game stops in Bang.
 *
 * @param size  Buffer size in bytes.
 * @return Pointer to the allocated payload.
 */
void *Mem_NewTop(Uint32 size)
{
    // Mem_NewX gets these two as arguments.
    Sint32 Heap = BIGHEAP;
    Sint32 AssertOnFailure = 1;
    UniqueIndentifier = (UniqueIndentifier + 1) & INT_MAX;
    size = (size + WordMask) & ~WordMask;

    SBlockHeader *pBlock = FirstFreeBlock[Heap];
    SBlockHeader *pLast = 0;
    SBlockHeader *pChoice = pBlock;
    SBlockHeader *pChoiceLast = 0;

    while (pBlock)
    {
        if (pBlock->Size >= size)
        {
            pChoice = pBlock;
            pChoiceLast = pLast;
        }
        pLast = pBlock;
        pBlock = pBlock->Next;
    }

    pBlock = pChoice;
    pLast = pChoiceLast;

    if (pBlock->Size < size)
    {
        if (AssertOnFailure)
        {
            if (Heap == BIGHEAP)
            {
                Bang(128, 0, 0);
            }
            else if (Heap == SMALLHEAP)
            {
                Bang(0, 0, 128);
            }
        }
        return 0;
    }

    if (pBlock->Size > size + sizeof(SBlockHeader))
    {
        // The low end stays free, and the high end becomes the new block.
        Uint8 *pBlockEnd = (Uint8 *)(pBlock + 1) + pBlock->Size;

        pBlock->Size = pBlock->Size - size - sizeof(SBlockHeader);

        pBlock = (SBlockHeader *)(pBlockEnd - size) - 1;
        pBlock->Size = size;
        pBlock->ParentHeap = Heap;
        Used[Heap] += sizeof(SBlockHeader) + pBlock->Size;

        CHECK_LOW_MEMORY(Heap);

        ClearMem(pBlock, size);

        return pBlock + 1;
    }
    else
    {
        if (pLast)
        {
            pLast->Next = pBlock->Next;
        }
        else
        {
            FirstFreeBlock[Heap] = pBlock->Next;
        }

        pBlock->ParentHeap = Heap;
        Used[Heap] += sizeof(SBlockHeader) + pBlock->Size;

        CHECK_LOW_MEMORY(Heap);

        ClearMem(pBlock, size);

        return pBlock + 1;
    }
}

/**
 * Returns an internal allocation to its owning heap and updates low-memory
 * tracking.
 *
 * @param p  Payload pointer immediately after the internal block header.
 */
void Mem_DeleteX(void *p)
{
    SBlockHeader *pBlock = GETBLOCKHEADER(p);
    Sint32 Heap = pBlock->ParentHeap;

    if (Heap >= 0 && Heap < MAXHEAPS)
    {
        Used[Heap] -= sizeof(SBlockHeader) + pBlock->Size;

        AddToFreeList(pBlock, Heap);

        CHECK_LOW_MEMORY(Heap);
    }
}

/**
 * Shrink an internal allocation and free the tail block.
 *
 * @param p  Internal allocation pointer immediately after the block header.
 * @param newsize  New payload size in bytes.
 */
void Mem_ShrinkX(void *p, Uint32 newsize)
{
    SBlockHeader *pBlock = GETBLOCKHEADER(p);
    Sint32 Heap = pBlock->ParentHeap;

    // A mistake of the original: for a payload of four bytes the subtraction wraps
    // around, and shrinking it to the size it has links a free block to itself.
    if (newsize < pBlock->Size - sizeof(SBlockHeader))
    {
        SBlockHeader *pNewFreeBlock = BLOCK_AT(p, newsize);
        pNewFreeBlock->Size = pBlock->Size - sizeof(SBlockHeader) - newsize;

        Used[Heap] -= pBlock->Size - newsize;
        pBlock->Size = newsize;

        AddToFreeList(pNewFreeBlock, Heap);

        CHECK_LOW_MEMORY(Heap);
    }
}

/**
 * Reads the payload size stored in an allocation's internal block header.
 *
 * @param p  Payload pointer immediately after the internal block header.
 * @return Payload size in bytes.
 */
Sint32 Mem_GetBlockSizeX(void *p)
{
    return GETBLOCKHEADER(p)->Size;
}

/**
 * Returns the selected heap's total span minus its allocated byte count.
 *
 * @param heap  Heap index.
 * @return Remaining bytes in the heap.
 */
Sint32 Mem_GetFree(char heap)
{
    return HeapDefs[heap][HTOP] - HeapDefs[heap][HBOT] - Used[heap];
}

/**
 * Copy aligned words first, then the last one to three bytes, if any.
 *
 * @param dest  Destination buffer.
 * @param source  Source buffer.
 * @param bytes  Number of bytes to copy.
 */
void Mem_Copy(void *dest, void *source, Sint32 bytes)
{
    Sint32 num32 = bytes >> 2;
    Sint32 num8 = bytes & 3;
    const Uint32 *s1 = (Uint32 *)source;
    Uint32 *d1 = (Uint32 *)dest;

    while (num32 > 0)
    {
        *d1++ = *s1++;
        --num32;
    }

    const Uint8 *s2 = (const Uint8 *)s1;
    Uint8 *d2 = (Uint8 *)d1;

    while (num8 > 0)
    {
        *d2++ = *s2++;
        --num8;
    }
}

/**
 * Measure text height below the baseline in the big font.
 *
 * @param pMessage  Null-terminated text to measure (unused).
 * @return Always zero.
 */
Sint32 Mess_TextHeightBelowBaseline2(const char *pMessage)
{
    return 0;
}

/**
 * Exchange the contents of two byte ranges.
 */
void Mem_Swap(void *a, void *b, Sint32 bytes)
{
    Uint8 *p = (Uint8 *)a;
    Uint8 *q = (Uint8 *)b;

    while (bytes)
    {
        Uint8 c = *p;
        *p++ = *q;
        *q++ = c;
        bytes--;
    }
}

/** Report the use of the heaps. The game has no report and returns 0. */
Sint32 Mem_SuperDebugUsage(void)
{
    return 0;
}

/** Leave a block out of the checks of the heaps. The game has no such checks. */
void Mem_NoCheck(void *)
{
}

/** Look for blocks that were never deleted. Empty in the game. */
void SuperMem_CheckForLeaks(void)
{
}

/** The address that Mem_NewX and its companions use for a public allocation. */
#define INTERNAL_ADDRESS(p) ((Uint32 *)(p) + 1)

/**
 * Allocates at least two words. The first public word overlaps the free
 * list link, so the internal allocator needs one word less.
 *
 * @param size  Buffer size in bytes.
 * @param Heap  Heap from which to allocate.
 * @param AssertOnFailure  Whether allocation failure should stop in Bang.
 * @param Location  Address the allocation must have, or null for any.
 * @return User-visible allocation pointer, or null on failure.
 */
void *Mem_New(Uint32 size, Sint32 Heap, Sint32 AssertOnFailure, void *Location)
{
    if (size <= MemAllocationOverhead)
    {
        size = 2 * MemAllocationOverhead;
    }
    void *p = Mem_NewX(size - MemAllocationOverhead, Heap, AssertOnFailure, Location ? INTERNAL_ADDRESS(Location) : 0);
    if (p == 0)
    {
        return 0;
    }
    return (Uint32 *)p - 1;
}

/**
 * Returns a public allocation to its heap after skipping its one-word prefix.
 *
 * @param p  User-visible allocation pointer.
 */
void Mem_Delete(void *p)
{
    Mem_DeleteX(INTERNAL_ADDRESS(p));
}

/**
 * Shrinks a public allocation while preserving its one-word prefix and
 * minimum two-word allocation size.
 *
 * @param p  User allocation pointer.
 * @param newsize  Requested user-visible allocation size.
 */
void Mem_Shrink(void *p, Uint32 newsize)
{
    if (newsize <= MemAllocationOverhead)
    {
        newsize = 2 * MemAllocationOverhead;
    }
    Mem_ShrinkX(INTERNAL_ADDRESS(p), newsize - MemAllocationOverhead);
}

/**
 * Returns a public allocation's size, including its one-word prefix.
 *
 * @param p  User-visible allocation pointer.
 * @return User-visible allocation size in bytes.
 */
Sint32 Mem_GetBlockSize(void *p)
{
    return Mem_GetBlockSizeX(INTERNAL_ADDRESS(p)) + MemAllocationOverhead;
}
