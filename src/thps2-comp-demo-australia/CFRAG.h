#ifndef THPS2_CFRAG_H
#define THPS2_CFRAG_H

#include "CFLATBIT.h"

/** Flat fragment with lifetime-limited motion. */
struct CFrag : CFlatBit
{
    /** Destroy the fragment. */
    ~CFrag();
    /** Advance fragment physics and retire it at the end of its lifetime. */
    void Move();
};

#endif // THPS2_CFRAG_H
