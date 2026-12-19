#ifndef ORDERINGTABLE_INC_H
#define ORDERINGTABLE_INC_H

#include "DB.h"

/** Depth bits 2 through 13 select the ordering-table word after bias. */
static inline unsigned int Db_DepthIndex(unsigned int depth, unsigned int bias = 0)
{
    return ((depth - bias) >> 2) & (DbViewportEntries - 1);
}

/** Clear the high address bit when setting the GPU polygon cursor. */
static inline unsigned int *Db_GetDmaPolyAddress(const SDoubleBuffer *buffer)
{
    const unsigned int DbCachedAddressMask = 0x7FFFFFFF;
    const unsigned int address = reinterpret_cast<unsigned int>(buffer->Polys);
    return reinterpret_cast<unsigned int *>(address & DbCachedAddressMask);
}

#endif // ORDERINGTABLE_INC_H
