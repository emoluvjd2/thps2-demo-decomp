#ifndef ORDERINGTABLE_INC_H
#define ORDERINGTABLE_INC_H

#include "TYPES.h"
#include "DB.h"

/** Clear the high address bit when setting the GPU polygon cursor. */
#define Db_GetDmaPolyAddress(buffer) \
    ((Uint32 *)((Uint32)(buffer)->Polys & DbCachedAddressMask))

#endif // ORDERINGTABLE_INC_H
