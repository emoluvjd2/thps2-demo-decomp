#ifndef THPS2_PLACEMENT_H
#define THPS2_PLACEMENT_H

/** Return caller-provided storage for placement construction. */
inline void *operator new(unsigned int, void *storage)
{
    return storage;
}

#endif
