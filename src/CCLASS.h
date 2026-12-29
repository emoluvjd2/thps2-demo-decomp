// CClass, the root of the game's objects. It clears their storage, and deleting
// one through a CClass pointer runs the destructor of its own class.

#ifndef SRC_CCLASS_H
#define SRC_CCLASS_H

#include "TYPES.h"

/** Root of the game's objects that are allocated from the heap. */
struct CClass {
    /** Allocate zeroed storage for an object from the top of the heap. */
    static void *operator new(Uint32 size) throw();
    /** Free an object's storage. */
    static void operator delete(void *storage);
    /** Destroy the object through its most-derived destructor. */
    virtual ~CClass() {}
};

#endif // SRC_CCLASS_H
