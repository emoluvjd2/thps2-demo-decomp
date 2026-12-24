// Trick-history entry used by the player panel.
#ifndef CTRICK_INC_H
#define CTRICK_INC_H

#include "TYPES.h"
#include "MESS.h"

/** One trick-history entry queued by the player panel. */
struct CTrick {
    char *name;
    Sint32 point_value;
    Sint32 countdown;
    Sint32 spins;
    Sint32 locked;
    Sint32 depreciate;
    Sint32 count;
    Sint32 switched;
    Message *message;

    /** Initialize this queued trick and reset its transient scoring state. */
    void Set(Message *message, char *name, Sint32 points);
};

#endif // CTRICK_INC_H
