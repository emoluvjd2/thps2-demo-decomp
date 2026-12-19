#ifndef SCRATCHPAD_INC_H
#define SCRATCHPAD_INC_H

#include <SYS/TYPES.H>
#include <LIBETC.H>

/** Psy-Q's getScratchAddr takes a word offset into the 1 KiB scratchpad. */
enum ScratchpadLayout
{
    ScratchpadBytes = 1024,
    ScratchpadWords = ScratchpadBytes / sizeof(u_long),

    // The two downward-growing stacks leave different amounts of space above them.
    ScratchpadDisplayStack = ScratchpadWords - 16,
    ScratchpadZoneStack = ScratchpadWords - 4
};

#endif
