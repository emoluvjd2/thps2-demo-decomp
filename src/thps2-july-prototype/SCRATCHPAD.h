#ifndef SCRATCHPAD_INC_H
#define SCRATCHPAD_INC_H

#include <SYS/TYPES.H>
#include <LIBETC.H>

/** Psy-Q's getScratchAddr takes a word offset into the 1 KiB scratchpad. */
enum ScratchpadLayout {
    ScratchpadBytes = 1024,
    ScratchpadWords = ScratchpadBytes / sizeof(u_long),

    // The display stack grows downward and leaves 16 words free above it.
    ScratchpadDisplayStack = ScratchpadWords - 16
};

#endif
