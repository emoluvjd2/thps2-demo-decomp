// Shared declaration of the non-rendered transient-bit base.
#ifndef CNONRENDEREDBIT_INC_H
#define CNONRENDEREDBIT_INC_H

#include "CBIT.h"

/** A transient bit effect with no render payload. */
struct CNonRenderedBit : CBit {
    /** Construct and attach a non-rendered transient bit. */
    CNonRenderedBit();
    /** Detach and destroy a non-rendered transient bit. */
    ~CNonRenderedBit();
};

#endif // CNONRENDEREDBIT_INC_H
