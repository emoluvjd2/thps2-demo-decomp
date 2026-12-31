// Trick-history entry used by the player panel.
#ifndef CTRICK_INC_H
#define CTRICK_INC_H

#include "TYPES.h"
#include "MESS.h"

/** When the half turns of a trick are counted, kept in CTrick::locked. */
enum ESpinLock {
    /** As they are made, until the next trick of the combo starts. */
    SpinOpen = 0,
    /** At once; the turns that follow belong to the next trick. */
    SpinLocked = 1,
    /** Never. */
    SpinNone = 2
};

/** One trick-history entry queued by the player panel. */
struct CTrick
{
    char *name;
    Sint32 point_value;
    /** Set to 18 for each trick, but nothing counts it down or reads it. */
    Sint32 countdown;
    Sint32 spins;
    Sint32 locked;
    Sint32 depreciate;
    Sint32 count;
    Sint32 switched;
    Sint32 item;
    Message *message;

    /** Initialize this queued trick and reset its transient scoring state. */
    void Set(Message *m, char *n, Sint32 p);
};

#endif // CTRICK_INC_H
