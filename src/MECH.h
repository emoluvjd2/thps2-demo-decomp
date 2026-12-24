// Public interface for MECH.cpp.
#ifndef MECH_INC_H
#define MECH_INC_H

#include "TYPES.h"

struct CBruce;

/** Default packed RGB before applying lighting to the skater. */
static const Uint32 DefaultSkaterRGB = 0x404040;

/** One entry in a skater's trick history: the trick's checksum and count. */
struct SHistory {
    Sint32 Checksum;
    Uint8 Count;
};

/** Five one-byte bonuses selected by the active skater board. */
struct BoardStats {
    char ollie;
    char speed;
    char air;
    char balance;
    char turning;
};

/** Active skater used by script and collision systems. */
extern CBruce *pCurrentPlayer;

/** Play the context-sensitive grunt selected from a skater's current state. */
void SFX_Grunt(CBruce *pSkater);

#endif // MECH_INC_H
