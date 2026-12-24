// Trick-history entry used by the player panel.
#ifndef CTRICK_INC_H
#define CTRICK_INC_H

#include "TYPES.h"
#include "MESS.h"

/** One trick-history entry queued by the player panel. */
struct CTrick {
    char *name;
    s32 point_value;
    s32 countdown;
    s32 spins;
    s32 locked;
    s32 depreciate;
    s32 count;
    s32 switched;
    Message *message;

    /** Initialize this queued trick and reset its transient scoring state. */
    void Set(Message *message, char *name, s32 points);
};

#endif // CTRICK_INC_H
