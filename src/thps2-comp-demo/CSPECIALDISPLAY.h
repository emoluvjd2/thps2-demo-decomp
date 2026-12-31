// Shared declaration of the special-display transient-bit base.
#ifndef CSPECIALDISPLAY_INC_H
#define CSPECIALDISPLAY_INC_H

#include "CBIT.h"

/** A transient bit whose default display hook emits no geometry. */
struct CSpecialDisplay : CBit
{
    /** Construct and attach a special-display bit. */
    CSpecialDisplay();
    /** Detach and destroy a special-display bit. */
    ~CSpecialDisplay();
    /** Draw the bit; does nothing here. */
    virtual void Display() {}
};

#endif // CSPECIALDISPLAY_INC_H
