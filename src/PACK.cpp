// PACK.cpp -- VRAM rectangle packer: free and occupied pack lists, texture
// placement, merging and defragmentation.

#include "TYPES.h"
#include "PACK.h"
#include "MEM.h"
#include "DBAPI.h"

/** Width of video memory in words of 16 bits. */
enum { VramWidth = 1024 };

/** A region smaller than this both ways is cut at the edge of what is in the way, not in the middle. */
enum { SmallestSplit = 32 };

/** The free and the occupied rectangles of video memory. */
TSPack *Pack_pFree = 0;
TSPack *Pack_pFull = 0;

/** Number of rectangles in both lists. */
Sint32 TotSlots = 0;

/** Keep new rectangles away from the bottom or right edge of their texture page. */
Sint32 Pack_NoBottom = 0;
Sint32 Pack_NoRight = 0;

/** Width of the display; the space to the right of it is packed. */
Sint32 Pack_Width = 0;

/** How the packer was set up last. Nothing reads it. */
EPackInitType LastPackInitType = PACK512x240;

/** Heap bytes the rectangles use. */
Sint32 TotalPackUsage = 0;

/** Cleared before the free space is rebuilt. Nothing reads it. */
Sint32 ZapCalls = 0;

Sint32 Pack_Merge(TSPack *p_merge);

/**
 * Bytes counted for one rectangle. The full header of a heap block is counted,
 * although Mem_New gives one word of it to the data.
 */
static const Sint32 PackSlotCharge = sizeof(TSPack) + sizeof(SBlockHeader);

/**
 * Allocate one pack-list entry and account for its heap block.
 *
 * @return A new, uninitialized pack-list entry.
 */
TSPack *Pack_GetSlot(void)
{
    TSPack *ptr = (TSPack *)Mem_New(sizeof(TSPack), SMALLHEAP, 1);
    TotalPackUsage += PackSlotCharge;
    TotSlots += 1;
    return ptr;
}

/**
 * Release one pack-list entry and update the allocator statistics.
 *
 * @param pToFree Entry to release.
 */
void Pack_KillSlot(TSPack *pToFree)
{
    Mem_Delete(pToFree);
    TotalPackUsage -= PackSlotCharge;
    TotSlots -= 1;
}

/**
 * Allocate a pack-list entry and prepend it to a list.
 *
 * @param ppHead Address of the list head that receives the new entry.
 * @return The newly prepended entry.
 */
TSPack *Pack_New(TSPack **ppHead)
{
    TSPack *pNew = Pack_GetSlot();
    pNew->pNext = *ppHead;
    *ppHead = pNew;
    return pNew;
}

/**
 * Add an initialized rectangle to the free-pack list.
 *
 * @param X  VRAM X coordinate of the rectangle.
 * @param Y  VRAM Y coordinate of the rectangle.
 * @param W  Rectangle width.
 * @param H  Rectangle height.
 * @return The new free-list entry.
 */
TSPack *Pack_NewFree(Sint32 X, Sint32 Y, Sint32 W, Sint32 H)
{
    TSPack *pNew = Pack_New(&Pack_pFree);
    pNew->X = X;
    pNew->Y = Y;
    pNew->W = W;
    pNew->H = H;
    return pNew;
}

/**
 * Add an initialized rectangle to the occupied-pack list.
 *
 * @param X  VRAM X coordinate of the rectangle.
 * @param Y  VRAM Y coordinate of the rectangle.
 * @param W  Rectangle width.
 * @param H  Rectangle height.
 * @return The new occupied-list entry.
 */
TSPack *Pack_NewFull(Sint32 X, Sint32 Y, Sint32 W, Sint32 H)
{
    TSPack *pNew = Pack_New(&Pack_pFull);
    pNew->X = X;
    pNew->Y = Y;
    pNew->W = W;
    pNew->H = H;
    return pNew;
}

/**
 * Unlink and release an entry from a pack list.
 *
 * @param pHead Address of the list head.
 * @param pRemove Entry to unlink and release.
 */
void Pack_Remove(TSPack **pHead, TSPack *pRemove)
{
    TSPack *pSkip;

    if (*pHead == pRemove)
    {
        *pHead = pRemove->pNext;
    }
    else
    {
        pSkip = *pHead;
        while (pSkip->pNext != pRemove)
        {
            pSkip = pSkip->pNext;
        }
        pSkip->pNext = pRemove->pNext;
    }
    Pack_KillSlot(pRemove);
}

/**
 * Initialize the standard 512-pixel-wide VRAM packing regions.
 */
void Pack_Init(void)
{
    TotSlots = 0;
    Pack_pFree = 0;
    Pack_pFull = 0;
    Pack_Width = SCREENWIDTH;
    Pack_NewFree(SCREENWIDTH, PageSize, VramWidth - SCREENWIDTH, PageSize);
    Pack_NewFree(SCREENWIDTH, 0, VramWidth - SCREENWIDTH, PageSize);
    LastPackInitType = PACK512x240;
}

/**
 * Initialize the 640-pixel-wide VRAM packing regions.
 */
void Pack_Init640x480(void)
{
    TotSlots = 0;
    Pack_Width = 640;
    Pack_pFree = 0;
    Pack_pFull = 0;
    Pack_NewFree(640, PageSize, VramWidth - 640, PageSize);
    Pack_NewFree(640, 0, VramWidth - 640, PageSize);
    LastPackInitType = PACK640x480;
}

/**
 * Allocate a VRAM rectangle for a texture: find the best-fitting free block,
 * move it to the occupied list, and return the unused remainder to the free
 * list.
 *
 * @param Type  PackInPage, or PackAcrossPages when the rectangle may cross
 *              the edge of a texture page. It is stored in the rectangle.
 * @param WW  Requested texture width in pixels.
 * @param H  Requested texture height.
 * @param X  Receives the allocated VRAM X coordinate.
 * @param Y  Receives the allocated VRAM Y coordinate.
 * @param BPP  Texture bit depth used to convert pixels to VRAM words.
 * @param Aligned  PackAligned to place the rectangle at a multiple of its own size,
 *                 cutting it out of a larger one if necessary; PackAlignedOnly to do so or
 *                 fail; PackAnywhere for any place.
 * @param checksum  Checksum of the texture being placed; passed on to the
 *                  recursive calls but not stored.
 * @return The allocated pack record, or null when no suitable region exists.
 */
TSPack *Pack_Pack(Sint32 Type, Sint32 WW, Sint32 H, Sint32 *X, Sint32 *Y, Sint32 BPP, Sint32 Aligned, Uint32 checksum)
{
    TSPack *pBest;
    TSPack *pPack;
    TSPack *pNew;
    Sint32 OX, OY, OW, OH;
    Sint32 Over;
    // The width in words of video memory once it is converted; WW stays in pixels.
    Sint32 W;

    W = WW;

    if (Aligned > 0 && W == PageSize && H == W)
    {
        Aligned = PackAnywhere;
    }
    if (Aligned > 0)
    {
        Sint32 NewX;
        Sint32 NewY;
        Sint32 OldX;
        Sint32 OldY;
        Sint32 OldW;
        Sint32 OldH;

        pPack = Pack_Pack(Type, WW, H, X, Y, BPP, PackAlignedOnly, checksum);
        if (!pPack)
        {
            W = WW;
            if ((WW == PageSize) || (H == PageSize))
            {
                // Cut a full-height or full-width texture out of a whole page. By
                // mistake, a page is taken for half as wide as it is at 16 bits a
                // pixel: the rest is lost until Pack_DefragmentFully runs.
                pPack = Pack_Pack(Type, PageSize, PageSize, &NewX, &NewY, BPP, PackAnywhere, checksum);
                if (!pPack)
                    return 0;

                OldW = 2 * PageWidth;
                OldH = PageSize;
                if (BPP != 16)
                    W = (W + 1) / 2;
                if (BPP == 4)
                {
                    W = (W + 1) / 2;
                    OldW = PageWidth;
                }

                OldX = pPack->X;
                OldY = pPack->Y;
            }
            else
            {
                // A rectangle twice as wide and high contains an aligned one.
                pPack = Pack_Pack(Type, WW * 2, H * 2, &NewX, &NewY, BPP, PackAnywhere, checksum);
                if (!pPack)
                    return 0;

                if (BPP != 16)
                    W = (W + 1) / 2;
                if (BPP == 4)
                    W = (W + 1) / 2;

                OldW = W * 2;
                OldH = H * 2;
                OldX = pPack->X;
                OldY = pPack->Y;
                NewX = (NewX + W - 1) & -W;
                NewY = (NewY + H - 1) & -H;
            }

            pPack->W = W;
            pPack->H = H;
            pPack->X = NewX;
            pPack->Y = NewY;
            *X = NewX;
            *Y = NewY;

            if (OldX < NewX)
            {
                Pack_Merge(Pack_NewFree(OldX, OldY, NewX - OldX, OldH));
                OldW -= NewX - OldX;
            }
            if (W < OldW)
            {
                Pack_Merge(Pack_NewFree(NewX + W, OldY, OldW - W, OldH));
            }
            if (OldY < NewY)
            {
                Pack_Merge(Pack_NewFree(NewX, OldY, W, NewY - OldY));
                OldH -= NewY - OldY;
            }
            if (H < OldH)
            {
                Pack_Merge(Pack_NewFree(NewX, NewY + H, W, OldH - H));
            }
        }
        pPack->bpp = BPP;
        pPack->aligned = Aligned;
        pPack->Type = Type;
        pPack->no_bottom = Pack_NoBottom;
        return pPack;
    }

    // Convert the width from pixels to words of video memory.
    if (BPP != 16)
    {
        W = (W + 1) / 2;
    }
    if (BPP == 4)
    {
        W = (W + 1) / 2;
    }

    // First look for the smallest free rectangle that fits at its left edge.
    pPack = Pack_pFree;
    pBest = 0;
    while (pPack)
    {
        Sint32 RightEdge;

        if (BPP == 16)
            RightEdge = (pPack->X & -PageWidth) + 4 * PageWidth;
        else if (BPP == 8)
            RightEdge = (pPack->X & -PageWidth) + 2 * PageWidth;
        else
            RightEdge = (pPack->X & -PageWidth) + PageWidth;

        Over = pPack->X + W > RightEdge;
        if (!Over && Aligned == PackAlignedOnly &&
            ((pPack->X & (W - 1)) || (pPack->Y & (H - 1))))
        {
            Over = 1;
        }

        if ((!Pack_NoBottom || ((pPack->Y + H) & (PageSize - 1))) &&
            (!Pack_NoRight || pPack->X + W != RightEdge) &&
            (Type < 0 || !Over))
        {
            if (pPack->W == W && pPack->H == H)
            {
                pBest = pPack;
                break;
            }

            if ((pBest == 0 ||
                 (pBest->W != W && pBest->H != H) ||
                 pPack->W == W || pPack->H == H) &&
                W <= pPack->W && H <= pPack->H &&
                (pBest == 0 ||
                 pPack->W * pPack->H < pBest->W * pBest->H))
            {
                pBest = pPack;
            }
        }
        pPack = pPack->pNext;
    }

    if (!pBest)
    {
        // Then look for one that fits at its right edge. By mistake, the alignment
        // of a place left of the rectangle is tested, not of the place in it.
        pPack = Pack_pFree;
        while (pPack)
        {
            Sint32 RightEdge;

            if (BPP == 16)
                RightEdge = ((pPack->X + pPack->W - W) & -PageWidth) + 4 * PageWidth;
            else if (BPP == 8)
                RightEdge = ((pPack->X + pPack->W - W) & -PageWidth) + 2 * PageWidth;
            else
                RightEdge = ((pPack->X + pPack->W - W) & -PageWidth) + PageWidth;

            Over = pPack->X + pPack->W > RightEdge;
            if (!Over && Aligned == PackAlignedOnly &&
                (((pPack->X - W) & (W - 1)) ||
                 (pPack->Y & (H - 1))))
            {
                Over = 1;
            }

            if ((!Pack_NoBottom || ((pPack->Y + H) & (PageSize - 1))) &&
                (!Pack_NoRight || pPack->X + pPack->W != RightEdge) &&
                (Type < 0 || !Over))
            {
                if (pPack->W == W && pPack->H == H)
                {
                    pBest = pPack;
                }
                else if ((pBest == 0 ||
                          (pBest->W != W && pBest->H != H) ||
                          pPack->W == W || pPack->H == H) &&
                         W <= pPack->W && H <= pPack->H &&
                         (pBest == 0 ||
                          pPack->W * pPack->H < pBest->W * pBest->H))
                {
                    pBest = pPack;
                }
            }
            pPack = pPack->pNext;
        }

        if (!pBest)
        {
            // Last, look for one that fits from its first page edge on.
            if (Aligned == PackAlignedOnly)
                return 0;

            Sint32 AlignedX;
            Sint32 AlignedW;

            for (pPack = Pack_pFree; pPack; pPack = pPack->pNext)
            {
                if ((!Pack_NoBottom || ((pPack->Y + H) & (PageSize - 1))) &&
                    (!Pack_NoRight || WW != PageSize) &&
                    (pBest == 0 ||
                     (pBest->W != W && pBest->H != H) ||
                     pPack->W == W || pPack->H == H))
                {
                    AlignedX = (pPack->X + PageWidth) & -PageWidth;
                    AlignedW = pPack->W - (AlignedX - pPack->X);
                    if (W <= AlignedW && H <= pPack->H &&
                        (pBest == 0 ||
                         pPack->W * pPack->H < pBest->W * pBest->H))
                    {
                        pBest = pPack;
                    }
                }
            }

            if (!pBest)
                return 0;

            // Split the rectangle at the page edge.
            AlignedX = (pBest->X + PageWidth) & -PageWidth;
            AlignedW = pBest->W - (AlignedX - pBest->X);
            if (AlignedW > 0)
            {
                Pack_NewFree(AlignedX, pBest->Y, AlignedW, pBest->H);
                pBest->W -= AlignedW;
            }

            // The new part fits now.
            pPack = Pack_Pack(Type, WW, H, X, Y, BPP, PackAnywhere, checksum);
            pPack->bpp = BPP;
            pPack->aligned = Aligned;
            pPack->Type = Type;
            pPack->no_bottom = Pack_NoBottom;
            return pPack;
        }

        // Fill the rectangle from its right edge.
        OX = pBest->X;
        OY = pBest->Y;
        OW = pBest->W;
        OH = pBest->H;
        Pack_Remove(&Pack_pFree, pBest);

        pNew = Pack_NewFull(OX + OW - W, OY, W, H);

        if (OW != W)
        {
            if (OH != H)
            {
                Pack_Merge(Pack_NewFree(OX, OY, OW - W, OH));
                Pack_Merge(Pack_NewFree(OX + OW - W, OY + H, W, OH - H));
            }
            else
            {
                Pack_Merge(Pack_NewFree(OX, OY, OW - W, OH));
            }
        }
        else
        {
            if (OH != H)
            {
                Pack_Merge(Pack_NewFree(OX, OY + H, OW, OH - H));
            }
        }

        *X = OX + OW - W;
    }
    else
    {
        // Fill the rectangle from its left edge.
        OX = pBest->X;
        OY = pBest->Y;
        OW = pBest->W;
        OH = pBest->H;
        Pack_Remove(&Pack_pFree, pBest);

        pNew = Pack_NewFull(OX, OY, W, H);

        if (OW != W)
        {
            if (OH != H)
            {
                Pack_Merge(Pack_NewFree(OX + W, OY, OW - W, OH));
                Pack_Merge(Pack_NewFree(OX, OY + H, W, OH - H));
            }
            else
            {
                Pack_Merge(Pack_NewFree(OX + W, OY, OW - W, OH));
            }
        }
        else
        {
            if (OH != H)
            {
                Pack_Merge(Pack_NewFree(OX, OY + H, OW, OH - H));
            }
        }

        *X = OX;
    }

    *Y = OY;
    pNew->bpp = BPP;
    pNew->aligned = Aligned;
    pNew->Type = Type;
    pNew->no_bottom = Pack_NoBottom;
    return pNew;
}

/**
 * Free the occupied rectangle at the given VRAM origin and merge it back into
 * the free list.
 *
 * @param X  VRAM X coordinate of the occupied rectangle.
 * @param Y  VRAM Y coordinate of the occupied rectangle.
 */
void Pack_Unpack(Sint16 X, Sint16 Y)
{
    TSPack *pToFree = Pack_pFull;
    while (pToFree)
    {
        if (pToFree->X == X && pToFree->Y == Y)
        {
            Sint32 w = pToFree->W;
            Sint32 h = pToFree->H;
            Pack_Remove(&Pack_pFull, pToFree);
            Pack_Merge(Pack_NewFree(X, Y, w, h));
            return;
        }
        pToFree = pToFree->pNext;
    }
}

/**
 * Join two free rectangles that share a complete edge.
 *
 * Pack_Merge only calls this for adjacent rectangles. For positive sizes,
 * one of the four cases below applies. Nothing is returned for other inputs.
 *
 * @param p_first  First free rectangle to test.
 * @param p_second  Second free rectangle to test.
 * @return The combined free rectangle.
 */
TSPack *Pack_MergeAdjacent(TSPack *p_first, TSPack *p_second)
{
    Sint32 x;
    Sint32 y;
    Sint32 w;
    Sint32 h;

    if (p_first->Y == p_second->Y)
    {
        if (p_first->X < p_second->X)
        {
            if (p_first->X + p_first->W == p_second->X &&
                p_first->H == p_second->H)
            {
                x = p_first->X;
                y = p_first->Y;
                w = p_first->W + p_second->W;
                h = p_first->H;
                Pack_Remove(&Pack_pFree, p_first);
                Pack_Remove(&Pack_pFree, p_second);
                return Pack_NewFree(x, y, w, h);
            }
        }
        else if (p_second->X < p_first->X)
        {
            if (p_second->X + p_second->W == p_first->X &&
                p_first->H == p_second->H)
            {
                x = p_second->X;
                y = p_second->Y;
                w = p_first->W + p_second->W;
                h = p_first->H;
                Pack_Remove(&Pack_pFree, p_first);
                Pack_Remove(&Pack_pFree, p_second);
                return Pack_NewFree(x, y, w, h);
            }
        }
    }
    else if (p_first->X == p_second->X)
    {
        if (p_first->Y < p_second->Y)
        {
            if (p_first->Y + p_first->H == p_second->Y &&
                p_first->W == p_second->W)
            {
                x = p_first->X;
                y = p_first->Y;
                w = p_first->W;
                h = p_first->H + p_second->H;
                Pack_Remove(&Pack_pFree, p_first);
                Pack_Remove(&Pack_pFree, p_second);
                return Pack_NewFree(x, y, w, h);
            }
        }
        else if (p_second->Y < p_first->Y)
        {
            if (p_second->Y + p_second->H == p_first->Y &&
                p_first->W == p_second->W)
            {
                x = p_second->X;
                y = p_second->Y;
                w = p_first->W;
                h = p_first->H + p_second->H;
                Pack_Remove(&Pack_pFree, p_first);
                Pack_Remove(&Pack_pFree, p_second);
                return Pack_NewFree(x, y, w, h);
            }
        }
    }
}

/**
 * Repeatedly merges a free slot with any adjacent neighbor in the free list.
 *
 * @param p_merge Free rectangle to merge repeatedly.
 * @return Nonzero when at least one merge occurred.
 */
Sint32 Pack_Merge(TSPack *p_merge)
{
    TSPack *p_free;
    Sint32 worth_continuing;
    Sint32 merged = 0;

    do
    {
        p_free = Pack_pFree;
        worth_continuing = 0;

        while (p_free)
        {
            if (p_merge->Y == p_free->Y && p_merge->H == p_free->H)
            {
                // Side by side with the same height.
                if (p_free->X + p_free->W == p_merge->X ||
                    p_merge->X + p_merge->W == p_free->X)
                {
                    worth_continuing = 1;
                    p_merge = Pack_MergeAdjacent(p_free, p_merge);
                    merged = 1;
                    break;
                }
            }
            else if (p_merge->X == p_free->X && p_merge->W == p_free->W)
            {
                // Stacked with the same width inside one texture page.
                if ((p_free->Y & PageSize) == (p_merge->Y & PageSize) &&
                    (p_free->Y + p_free->H == p_merge->Y ||
                     p_merge->Y + p_merge->H == p_free->Y))
                {
                    worth_continuing = 1;
                    p_merge = Pack_MergeAdjacent(p_free, p_merge);
                    merged = 1;
                    break;
                }
            }
            p_free = p_free->pNext;
        }
    } while (worth_continuing);

    return merged;
}

/**
 * Recursively expose a VRAM rectangle, splitting it around occupied packs and
 * returning each uncovered piece to the free-pack list.
 *
 * @param x  VRAM X coordinate of the rectangle to expose.
 * @param y  VRAM Y coordinate of the rectangle to expose.
 * @param w  Rectangle width.
 * @param h  Rectangle height.
 */
void Pack_Zap(Sint32 x, Sint32 y, Sint32 w, Sint32 h)
{
    TSPack *p_loop;

REDO:
    for (p_loop = Pack_pFull; p_loop; p_loop = p_loop->pNext)
    {
        if ((p_loop->X + (p_loop->W - 1) >= x) &&
            (p_loop->X < x + w) &&
            (p_loop->Y + (p_loop->H - 1) >= y) &&
            (p_loop->Y < y + h))
        {
            break;
        }
    }

    if (!p_loop)
    {
        Pack_Merge(Pack_NewFree(x, y, w, h));
    }
    else
    {
        // Nothing is free when one occupied rectangle covers the whole region.
        if ((x >= p_loop->X) &&
            (y >= p_loop->Y) &&
            (x + w <= p_loop->X + p_loop->W) &&
            (y + h <= p_loop->Y + p_loop->H))
        {
            return;
        }

        // Small regions are clipped at the first intersecting pack edge.
        if ((w < SmallestSplit) && (h < SmallestSplit))
        {
            if (x < p_loop->X)
            {
                Sint32 half = p_loop->X - x;
                Pack_Zap(x, y, half, h);
                x += half;
                w -= half;
                goto REDO;
            }

            if (p_loop->X + p_loop->W < x + w)
            {
                Sint32 half = p_loop->X + p_loop->W - x;
                Pack_Zap(x, y, half, h);
                x += half;
                w -= half;
                goto REDO;
            }

            if (y < p_loop->Y)
            {
                Sint32 half = p_loop->Y - y;
                Pack_Zap(x, y, w, half);
                y += half;
                h -= half;
                goto REDO;
            }

            if (p_loop->Y + p_loop->H < y + h)
            {
                Sint32 half = p_loop->Y + p_loop->H - y;
                Pack_Zap(x, y, w, half);
                y += half;
                h -= half;
                goto REDO;
            }
        }

        if (w >= h)
        {
            Sint32 half = w / 2;
            Pack_Zap(x, y, half, h);
            x += half;
            w -= half;
        }
        else
        {
            Sint32 half = h / 2;
            Pack_Zap(x, y, w, half);
            y += half;
            h -= half;
        }
        goto REDO;
    }
}

/**
 * Rebuild and fully merge the free-region list around all occupied packs.
 */
void Pack_DefragmentFully(void)
{
    TSPack *p_loop;
    Sint32 Changes;

    if (Pack_pFree == 0)
        return;

    // Forget the free rectangles.
    ZapCalls = 0;
    p_loop = Pack_pFree;
    while (p_loop)
    {
        TSPack *p_kill = p_loop;
        p_loop = p_loop->pNext;
        Pack_KillSlot(p_kill);
    }

    Pack_pFree = 0;

    // Find the free space to the right of the display again. No display is 320
    // pixels wide.
    switch (Pack_Width)
    {
    case 320:
        Pack_Zap(Pack_Width, PageSize, PageWidth, PageSize);
        Pack_Zap(Pack_Width + PageWidth, PageSize, 2 * PageWidth, PageSize);
        Pack_Zap(Pack_Width + 3 * PageWidth, PageSize, 8 * PageWidth, PageSize);
        Pack_Zap(Pack_Width, 0, PageWidth, PageSize);
        Pack_Zap(Pack_Width + PageWidth, 0, 2 * PageWidth, PageSize);
        Pack_Zap(Pack_Width + 3 * PageWidth, 0, 8 * PageWidth, PageSize);
        break;
    case 640:
        Pack_Zap(Pack_Width, PageSize, 2 * PageWidth, PageSize);
        Pack_Zap(Pack_Width + 2 * PageWidth, PageSize, 4 * PageWidth, PageSize);
        Pack_Zap(Pack_Width, 0, 2 * PageWidth, PageSize);
        Pack_Zap(Pack_Width + 2 * PageWidth, 0, 4 * PageWidth, PageSize);
        break;
    default:
        Pack_Zap(Pack_Width, PageSize, VramWidth - Pack_Width, PageSize);
        Pack_Zap(Pack_Width, 0, VramWidth - Pack_Width, PageSize);
    }

    // Join free rectangles until none can be joined any more. By mistake, the next
    // one is read from a rectangle that Pack_Merge may just have freed.
    do
    {
        Changes = 0;
        TSPack *p_merge = Pack_pFree;
        while (p_merge)
        {
            Changes |= Pack_Merge(p_merge);
            p_merge = p_merge->pNext;
        }
    } while (Changes);
}
