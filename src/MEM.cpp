// MEM.cpp -- Game heap allocator.

#include "TYPES.h"
#include "MEM.h"
#include <LIMITS.H>
#include <STDIO.H>
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>

// Payloads are word-aligned and filled with the same byte in each lane.
static const u32 WordMask = sizeof(u32) - 1;
static const u32 AllocationFill = 0x33333333;

s32 Mem_NumNew = 0;
s32 Mem_NumDelete = 0;

// Functions

/**
 * Clears the screen to a solid color, then stops after a fatal allocator
 * error.
 *
 * @param r  Red component (0-255).
 * @param g  Green component (0-255).
 * @param b  Blue component (0-255).
 */
static void Bang(u8 r, u8 g, u8 b)
{
    static RECT bg = {100, 0, 50, 256};

    ClearImage(&bg, r, g, b);
    for (;;)
        ;
}

// Bottom and top address of each heap.
u32 HeapDefs[HeapCount][2] = {};
s32 LowMemory = 0;

// Big-heap usage (98% of its size) at which LowMemory is set.
static u32 CriticalBigHeapUsage = 0;
static u32 UniqueIndentifier = 0;

/**
 * Inserts a block into a heap's address-ordered free list and coalesces
 * physically adjacent blocks.
 *
 * @param pNewFreeBlock  Block to return to the free list.
 * @param Heap  Heap whose free list owns the block.
 */
void AddToFreeList(SBlockHeader *pNewFreeBlock, s32 Heap)
{
    SBlockHeader *pAfter = FirstFreeBlock[Heap];
    SBlockHeader *pBefore = 0;

    while (pAfter < pNewFreeBlock && pAfter) {
        pBefore = pAfter;
        pAfter = pAfter->Next;
    }

    // Merge into the preceding block, including the following block if contiguous.
    if (pBefore != 0) {
        if ((u8 *)(pBefore + 1) + pBefore->Size ==
            (u8 *)pNewFreeBlock) {
            if ((u8 *)(pNewFreeBlock + 1) +
                    pNewFreeBlock->Size == (u8 *)pAfter) {
                pBefore->Next = pAfter->Next;
                pBefore->Size += pNewFreeBlock->Size + pAfter->Size +
                                 2 * sizeof(SBlockHeader);
            } else {
                pBefore->Size +=
                    pNewFreeBlock->Size + sizeof(SBlockHeader);
            }
            return;
        }
        pBefore->Next = pNewFreeBlock;
    } else {
        FirstFreeBlock[Heap] = pNewFreeBlock;
    }

    // The new block remains the head of this free span.
    if ((u8 *)(pNewFreeBlock + 1) + pNewFreeBlock->Size ==
        (u8 *)pAfter) {
        pNewFreeBlock->Next = pAfter->Next;
        pNewFreeBlock->Size += pAfter->Size + sizeof(SBlockHeader);
    } else {
        pNewFreeBlock->Next = pAfter;
    }
}

/**
 * Initializes both memory heaps.
 */
void Mem_Init(void)
{
    s32 i;

    printf("Heap sizes: ");

    for (i = 0; i < HeapCount; i++) {
        FirstFreeBlock[i] = 0;
        Used[i] = 0;

        SBlockHeader *pAllFreeMem =
            (SBlockHeader *)HeapDefs[i][HeapStart];
        pAllFreeMem->Size =
            HeapDefs[i][HeapEnd] - HeapDefs[i][HeapStart] - sizeof(SBlockHeader);
        AddToFreeList(pAllFreeMem, i);

        printf("Heap %d: %ld bytes, ",
               i, HeapDefs[i][HeapEnd] - HeapDefs[i][HeapStart]);
    }

    printf("\n");
    CriticalBigHeapUsage =
        (98 * (HeapDefs[BigHeap][HeapEnd] - HeapDefs[BigHeap][HeapStart])) / 100;
}

s32 ReturnAddress = 12345;
s32 Used[HeapCount] = {0};
SBlockHeader *FirstFreeBlock[HeapCount] = {0};

/**
 * Allocates a block from the first suitable hole in the selected heap.
 * Requests for the small heap go to Mem_NewTop, which uses the highest
 * suitable block of the big heap. Round each payload up to a whole word
 * and initialize it with the allocator's debug fill pattern.
 *
 * @param size  Buffer size in bytes.
 * @param Heap  Heap from which to allocate.
 * @param AssertOnFailure  Whether allocation failure should stop in Bang.
 * @return Pointer to the allocated payload, or null on failure.
 */
void *Mem_NewX(u32 size, s32 Heap, s32 AssertOnFailure)
{
    if (Heap == SmallHeap)
    {
        return Mem_NewTop(size);
    }

    UniqueIndentifier = (UniqueIndentifier + 1) & INT_MAX;
    size = (size + WordMask) & ~WordMask;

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
            if (Heap == BigHeap)
            {
                Bang(128, 0, 0);
            }
            else if (Heap == SmallHeap)
            {
                Bang(0, 0, 128);
            }
        }
        return 0;
    }

    if (pBlock->Size > size + sizeof(SBlockHeader))
    {
        SBlockHeader *pLeftOver = (SBlockHeader *)((u8 *)(pBlock + 1) + size);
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

        {
            u32 *pMem =
                (u32 *)(pBlock + 1);
            for (s32 ii = 0; ii < size / sizeof(u32); ++ii)
            {
                *pMem++ = AllocationFill;
            }
        }

        if (Heap == BigHeap)
        {
            if (Used[Heap] >= CriticalBigHeapUsage)
                LowMemory = 1;
            else
                LowMemory = 0;
        }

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

        {
            u32 *pMem =
                (u32 *)(pBlock + 1);
            for (s32 ii = 0; ii < size / sizeof(u32); ++ii)
            {
                *pMem++ = AllocationFill;
            }
        }

        if (Heap == BigHeap)
        {
            if (Used[Heap] >= CriticalBigHeapUsage)
                LowMemory = 1;
            else
                LowMemory = 0;
        }

        return pBlock + 1;
    }
}

/**
 * Allocates from the highest suitable free block in the big heap.
 * The last fitting block is selected to keep this allocation near the top;
 * when it is split, the allocated block is carved from that block's end.
 *
 * @param size  Buffer size in bytes.
 * @return Pointer to the allocated payload, or null on failure.
 */
void *Mem_NewTop(u32 size)
{
    s32 Heap = BigHeap;
    s32 AssertOnFailure = 1;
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
            if (Heap == BigHeap)
            {
                Bang(128, 0, 0);
            }
            else if (Heap == SmallHeap)
            {
                Bang(0, 0, 128);
            }
        }
        return 0;
    }

    if (pBlock->Size > size + sizeof(SBlockHeader))
    {
        s32 old_size = pBlock->Size;
        SBlockHeader *pLeftOver = pBlock;
        pLeftOver->Size = old_size - size - sizeof(SBlockHeader);

        // Put the allocated header immediately before the high-end payload.
        pBlock = (SBlockHeader *)((u8 *)(pLeftOver + 1) + old_size - size) - 1;
        pBlock->Size = size;
        pBlock->ParentHeap = Heap;

        Used[Heap] += sizeof(SBlockHeader) + pBlock->Size;

        if (Heap == BigHeap)
        {
            if (Used[Heap] >= CriticalBigHeapUsage)
                LowMemory = 1;
            else
                LowMemory = 0;
        }

        {
            u32 *pMem =
                (u32 *)(pBlock + 1);
            for (s32 ii = 0; ii < size / sizeof(u32); ++ii)
            {
                *pMem++ = AllocationFill;
            }
        }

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

        if (Heap == BigHeap)
        {
            if (Used[Heap] >= CriticalBigHeapUsage)
                LowMemory = 1;
            else
                LowMemory = 0;
        }

        {
            u32 *pMem =
                (u32 *)(pBlock + 1);
            for (s32 ii = 0; ii < size / sizeof(u32); ++ii)
            {
                *pMem++ = AllocationFill;
            }
        }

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
    SBlockHeader *pBlock = (SBlockHeader *)p - 1;
    s32 Heap = pBlock->ParentHeap;

    if (Heap >= 0 && Heap < HeapCount)
    {
        Used[Heap] -= sizeof(SBlockHeader) + pBlock->Size;

        AddToFreeList(pBlock, Heap);

        if (Heap == BigHeap)
        {
            if (Used[BigHeap] >= CriticalBigHeapUsage)
                LowMemory = 1;
            else
                LowMemory = 0;
        }
    }
}

/**
 * Shrink an internal allocation and free the tail block.
 *
 * @param p  Internal allocation pointer immediately after the block header.
 * @param newsize  New payload size in bytes.
 */
void Mem_ShrinkX(void *p, u32 newsize)
{
    SBlockHeader *pBlock = (SBlockHeader *)p - 1;
    s32 Heap = pBlock->ParentHeap;

    // Subtraction wraps for a minimum allocation with four payload bytes.
    // Even a same-size shrink can then link the free block to itself.
    if (newsize < pBlock->Size - sizeof(SBlockHeader))
    {
        SBlockHeader *pNewFreeBlock = (SBlockHeader *)((u8 *)p + newsize);
        pNewFreeBlock->Size = pBlock->Size - sizeof(SBlockHeader) - newsize;

        Used[Heap] -= pBlock->Size - newsize;
        pBlock->Size = newsize;

        AddToFreeList(pNewFreeBlock, Heap);

        if (Heap == BigHeap)
        {
            if (Used[BigHeap] >= CriticalBigHeapUsage)
                LowMemory = 1;
            else
                LowMemory = 0;
        }
    }
}

/**
 * Reads the payload size stored in an allocation's internal block header.
 *
 * @param p  Payload pointer immediately after the internal block header.
 * @return Payload size in bytes.
 */
s32 Mem_GetBlockSizeX(void *p)
{
    return ((SBlockHeader *)p - 1)->Size;
}

/**
 * Returns the selected heap's total span minus its allocated byte count.
 *
 * @param heap  Heap index.
 * @return Remaining bytes in the heap.
 */
s32 Mem_GetFree(char heap)
{
    return HeapDefs[heap][HeapEnd] - HeapDefs[heap][HeapStart] - Used[heap];
}

/**
 * Copy aligned words first, then the last one to three bytes, if any.
 *
 * @param dest  Destination buffer.
 * @param source  Source buffer.
 * @param bytes  Number of bytes to copy.
 */
void Mem_Copy(void *dest, void *source, s32 bytes)
{
    s32 num32 = bytes >> 2;
    s32 num8 = bytes & 3;
    const u32 *s1 = (u32 *)source;
    u32 *d1 = (u32 *)dest;

    while (num32 > 0)
    {
        *d1++ = *s1++;
        --num32;
    }

    const u8 *s2 = (const u8 *)s1;
    u8 *d2 = (u8 *)d1;

    while (num8 > 0)
    {
        *d2++ = *s2++;
        --num8;
    }
}

/**
 * Allocates at least two words. The first public word overlaps the free
 * list link, so the internal allocator needs one word less.
 *
 * @param size  Buffer size in bytes.
 * @param Heap  Heap from which to allocate.
 * @param AssertOnFailure  Whether allocation failure should stop in Bang.
 * @return User-visible allocation pointer.
 */
void *Mem_New(u32 size, s32 Heap, s32 AssertOnFailure)
{
    if (size <= MemAllocationOverhead)
    {
        size = 2 * MemAllocationOverhead;
    }
    void *p = Mem_NewX(size - MemAllocationOverhead, Heap, AssertOnFailure);
    return (u32 *)p - 1;
}

/**
 * Returns a public allocation to its heap after skipping its one-word prefix.
 *
 * @param p  User-visible allocation pointer.
 */
void Mem_Delete(void *p)
{
    Mem_DeleteX((u32 *)p + 1);
}

/**
 * Shrinks a public allocation while preserving its one-word prefix and
 * minimum two-word allocation size.
 *
 * @param p  User allocation pointer.
 * @param newsize  Requested user-visible allocation size.
 */
void Mem_Shrink(void *p, u32 newsize)
{
    if (newsize <= MemAllocationOverhead)
    {
        newsize = 2 * MemAllocationOverhead;
    }
    Mem_ShrinkX((u32 *)p + 1,
                newsize - MemAllocationOverhead);
}

/**
 * Returns a public allocation's size, including its one-word prefix.
 *
 * @param p  User-visible allocation pointer.
 * @return User-visible allocation size in bytes.
 */
s32 Mem_GetBlockSize(void *p)
{
    return Mem_GetBlockSizeX((u32 *)p + 1) +
           MemAllocationOverhead;
}
