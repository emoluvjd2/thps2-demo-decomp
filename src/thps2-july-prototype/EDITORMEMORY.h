#ifndef EDITORMEMORY_INC_H
#define EDITORMEMORY_INC_H

#include "TYPES.h"

/** Get cleared memory for an object of the park editor. */
void *operator new(Uint32 size) throw();
/** Give the memory of an object of the park editor back. */
void operator delete(void *pObject);

#endif // EDITORMEMORY_INC_H
