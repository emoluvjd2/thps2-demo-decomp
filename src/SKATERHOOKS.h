#ifndef SKATER_HOOKS_H
#define SKATER_HOOKS_H

#include "TYPES.h"

/** Indices into each skater's packed pair of attachment points. */
const Sint32 SkaterHeadHook = 0;
const Sint32 SkaterCarHitHook = 1;

/** Replay stores the attachment point and uses the default particle limit. */
const Sint32 DefaultBloodSplatLimit = 50;

#endif // SKATER_HOOKS_H
