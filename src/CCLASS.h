// CCLASS.h — CClass, the root of the game's arena-allocated object hierarchy.
//
// CClass carries an inline virtual destructor, so every class derived from it
// is polymorphic and deleting through a CClass pointer runs the most-derived
// destructor. The header depends on nothing else, so files that do not include
// globals.h can still derive from CClass.

#ifndef SRC_CCLASS_H
#define SRC_CCLASS_H

#include "TYPES.h"

/** Root of every arena-allocated, polymorphic game object. */
struct CClass {
    /**
     * Allocate zeroed object storage through the shared CClass arena. The
     * empty exception specification makes every new-expression test the
     * returned storage for null before running a constructor.
     */
    static void *operator new(Uint32 size) throw();
    /** Release object storage through the shared CClass arena. */
    static void operator delete(void *storage);
    /** Destroy the object through its most-derived destructor. */
    virtual ~CClass() {}
};

#endif // SRC_CCLASS_H
