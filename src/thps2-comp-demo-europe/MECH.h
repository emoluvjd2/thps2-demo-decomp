// Public interface for MECH.cpp.
#ifndef MECH_INC_H
#define MECH_INC_H

#include "TYPES.h"

struct CBruce;

/** Color of a skater before the light is applied. */
static const Uint32 DefaultSkaterRGB = 0x404040;

/** One entry in a skater's trick history: the trick's checksum and count. */
struct SHistory
{
    Sint32 Checksum;
    Uint8 Count;
};

/** What a board adds to the skater's abilities. */
struct BoardStats
{
    char ollie;
    char speed;
    char air;
    char balance;
    char turning;
};

/** Skater for whom trigger scripts and collision checks run. */
extern CBruce *pCurrentPlayer;

/** Play the sounds of a skater bumping into something. */
void SFX_Grunt(CBruce *pSkater);

#endif // MECH_INC_H
