#ifndef ORDERINGTABLE_INC_H
#define ORDERINGTABLE_INC_H

#include "TYPES.h"
#include "DB.h"

/** Depth bits 2 through 13 select the ordering-table word after bias. */
static inline u32 Db_DepthIndex(u32 depth, u32 bias = 0)
{
    return ((depth - bias) >> 2) & (DbViewportEntries - 1);
}

/** Clear the high address bit when setting the GPU polygon cursor. */
static inline u32 *Db_GetDmaPolyAddress(const SDoubleBuffer *buffer)
{
    const u32 address = (u32)buffer->Polys;
    return (u32 *)(address & DbCachedAddressMask);
}

#endif // ORDERINGTABLE_INC_H
