#ifndef RANDOMPARAMS_INC_H
#define RANDOMPARAMS_INC_H

#include "TYPES.h"

/**
 * Shared parameters of the game's random number generators.
 * Each owner keeps a separate RandSeed, multiplier (RandA) and increment
 * (RandB). Both terms evolve on every draw. The PS1 keeps the low 32 bits
 * of each product and sum and uses arithmetic right shifts.
 */
static const s32 RandInitialMultiplier = 314159265;
static const s32 RandInitialIncrement = 178453311;
static const s32 RandIncrementStep = 0x10101010;
static const s32 RandSampleBits = 16;
static const s32 RandSampleMask = (1 << RandSampleBits) - 1;

#endif // RANDOMPARAMS_INC_H
