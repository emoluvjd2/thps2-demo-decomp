// Public platform interface shared by trigger and skater systems.
#ifndef PLATFORM_INC_H
#define PLATFORM_INC_H

#include "TYPES.h"
#include <SYS/TYPES.H>
#include <LIBGTE.H>

struct CBruce;

/**
 * How far the box around a skater's movement, which is tested against platforms and
 * cars, goes past it on each side.
 */
enum { BOX_EXTENSION = 20 * ONE };

/** Knock over the things that a skater touched in this frame. */
void Platform_HandleBounce(CBruce *pSkater);

#endif // PLATFORM_INC_H
