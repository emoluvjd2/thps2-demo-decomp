// Public interface for MECH.cpp.
#ifndef MECH_INC_H
#define MECH_INC_H

#include "TYPES.h"

struct CBruce;

/** Color of a skater before the light is applied. */
static const Uint32 DefaultSkaterRGB = 0x404040;

/** Scale of a skater turned into a kid by the cheat. */
const Sint32 KidScale = 0xB54;

/** One entry in a skater's trick history: the trick's checksum and count. */
struct SHistory
{
    Sint32 Checksum;
    Uint16 Count;
};

/** Skater for whom trigger scripts and collision checks run. */
extern CBruce *pCurrentPlayer;

/** The skater being updated. While a woman is, a game for two plays her voice sounds. */
extern CBruce *pVoiceSkater;

/** Play the sounds of a skater bumping into something. */
void SFX_Grunt(CBruce *pSkater);

#endif // MECH_INC_H
