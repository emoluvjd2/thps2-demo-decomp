#ifndef SKATER_HOOKS_H
#define SKATER_HOOKS_H

#include "TYPES.h"

/** Indices into each skater's packed pair of attachment points. */
const s32 SkaterHeadHook = 0;
const s32 SkaterCarHitHook = 1;

/** Replay stores the attachment point and uses the default particle limit. */
const s32 DefaultBloodSplatLimit = 50;

#endif // SKATER_HOOKS_H
