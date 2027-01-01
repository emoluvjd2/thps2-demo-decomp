#ifndef RANDOMPARAMS_INC_H
#define RANDOMPARAMS_INC_H

#include "TYPES.h"

/**
 * Numbers shared by the game's random number generators. Each generator keeps
 * a seed (RandSeed), a multiplier (RandA) and an increment (RandB) of its own,
 * and all three change with every number drawn.
 */
static const Sint32 RandInitialMultiplier = 314159265;
static const Sint32 RandInitialIncrement = 178453311;
static const Sint32 RandIncrementStep = 0x10101010;
static const Sint32 RandSampleBits = 16;
static const Sint32 RandSampleMask = (1 << RandSampleBits) - 1;

#endif // RANDOMPARAMS_INC_H
