#ifndef SKATERRATINGS_INC_H
#define SKATERRATINGS_INC_H

#include "TYPES.h"
#include "STATS.h"

/** Stat points added to the speed stat for each speed limit. */
enum { KickSpeedPoints = 17, FastKickSpeedPoints = 22, BaseSpeedPoints = 39, FinalSpeedPoints = 50 };

/** A speed limit of a skater: the speed stat plus some points, scaled by 45/280. */
#define SKATER_SPEED_LIMIT(skater, base) ((((skater)->GetStat(STATS_SPEED) + (base) * 10) << FRACBITS) * 45 / 280)

#endif
