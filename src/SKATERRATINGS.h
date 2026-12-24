#ifndef SKATERRATINGS_INC_H
#define SKATERRATINGS_INC_H

#include "TYPES.h"
#include "PHYSICS.h"
#include "MAIN.h"
#include "MECH.h"
#include "STATS.h"

/** The magic timer and the fire cheat grant the same non-stacking bonus. */
enum { StatBoost = 3 };

/** Add the base rating in an unsigned word so fixed-point scaling wraps. */
static const Uint32 KickSpeedRating = 17;

/** Scale the unsigned rating, then divide the signed low word toward zero. */
#define PHYSICS_RATED_SPEED(rating) (Sint32(((rating) << 12) * 45) / 28)

#define PHYSICS_HAS_STAT_BOOST(skater) \
    ((skater)->mMagicTime != 0 || Cheat_Fire != 0)

/**
 * Add the skater, boost and board points in an unsigned word. The override
 * bypasses the additions and uses the same unsigned representation.
 */
#define PHYSICS_STAT_POINTS(skater, overrideValue, stat, boardStat) \
    ((overrideValue) != 0                                           \
         ? (overrideValue)                                          \
         : Stats[(skater)->mSkaterType].stat                        \
               + (PHYSICS_HAS_STAT_BOOST(skater) ? StatBoost : 0u)  \
               + Uint8((skater)->mpBoardStats->boardStat))

/** Interpret the points as a signed stat for comparisons and display. */
#define PHYSICS_EFFECTIVE_STAT(skater, overrideValue, stat, boardStat) \
    Sint32(PHYSICS_STAT_POINTS(skater, overrideValue, stat, boardStat))

/** Convert a skater and board speed rating to fixed-point units. */
#define PHYSICS_SPEED_LIMIT(skater, base)                              \
    PHYSICS_RATED_SPEED(                                               \
        PHYSICS_STAT_POINTS(skater, Cheat_StatsOverride, Speed, speed) \
        + (base))

#endif
