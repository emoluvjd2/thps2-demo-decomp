// Medal power-up interface.
#ifndef MEDALS_INC_H
#define MEDALS_INC_H

#include "TYPES.h"
#include "CAREER.h"

struct CPowerUp;

/** Spawn medal t at camera-relative (x, y, z) with scale Size and wobble yvel. */
CPowerUp *Medal_Create(EMedalType t, s32 x, s32 y, s32 z, s32 Size, s32 yvel);

#endif // MEDALS_INC_H
