#ifndef HEADBLOODATFRAME_INC_H
#define HEADBLOODATFRAME_INC_H

#include "TYPES.h"
#include "STATS.h"

/**
 * For each skater the frame of SKATER_ANIM_FALLBACK at which the head bleeds, or -1 for
 * never. Defined by MECH.cpp.
 */
extern Sint16 HeadBloodAtFrame[SkaterStatsCount];

#endif // HEADBLOODATFRAME_INC_H
