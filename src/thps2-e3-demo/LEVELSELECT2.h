// The level selection, a code module of its own.
#ifndef LEVELSELECT2_INC_H
#define LEVELSELECT2_INC_H

#include "TYPES.h"

struct reloc_mod;

/** Result of the level selection when the player wants to read the goals of the level. */
const Sint32 LevelSelectViewGoals = 555;

/** Let the player choose a level; return it, or -1 when the player went back. */
Sint32 LevelSelect2_Main(void);

#endif // LEVELSELECT2_INC_H
