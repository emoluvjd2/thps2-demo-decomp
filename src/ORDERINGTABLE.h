#ifndef ORDERINGTABLE_INC_H
#define ORDERINGTABLE_INC_H

#include "TYPES.h"
#include "DB.h"

/** Depth bits 2 through 13 select the ordering-table word after bias. */
static inline Uint32 Db_DepthIndex(Uint32 depth, Uint32 bias = 0)
{
    return ((depth - bias) >> 2) & (DbViewportEntries - 1);
}

/** Clear the high address bit when setting the GPU polygon cursor. */
static inline Uint32 *Db_GetDmaPolyAddress(const SDoubleBuffer *buffer)
{
    const Uint32 address = (Uint32)buffer->Polys;
    return (Uint32 *)(address & DbCachedAddressMask);
}

#endif // ORDERINGTABLE_INC_H
