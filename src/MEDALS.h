// Medal power-up interface.
#ifndef MEDALS_INC_H
#define MEDALS_INC_H

#include "TYPES.h"
#include "CAREER.h"

struct CPowerUp;

/** Spawn medal t at camera-relative (x, y, z) with scale Size and wobble yvel. */
CPowerUp *Medal_Create(EMedalType t, Sint32 x, Sint32 y, Sint32 z, Sint32 Size, Sint32 yvel);

#endif // MEDALS_INC_H
