// Allocation of complete Psy-Q primitives from the current display buffer.
#ifndef PRIMITIVE_INC_H
#define PRIMITIVE_INC_H

#include "DBAPI.h"
#include "PLACEMENT.h"

/** Construct an SDK primitive and advance the graphics command buffer. */
template<class Primitive>
static inline Primitive *BeginPrimitive()
{
    Primitive *packet = new (pPoly) Primitive;
    pPoly += sizeof(Primitive) / sizeof(*pPoly);
    return packet;
}

#endif // PRIMITIVE_INC_H
