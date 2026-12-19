// Medal power-up interface.
#ifndef MEDALS_INC_H
#define MEDALS_INC_H

#include "CAREER.h"

struct CPowerUp;

/** Spawn medal t at camera-relative (x, y, z) with scale Size and wobble yvel. */
CPowerUp *Medal_Create(EMedalType t, int x, int y, int z, int Size, int yvel);

#endif // MEDALS_INC_H
