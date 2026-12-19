#ifndef STATSTABLE_INC_H
#define STATSTABLE_INC_H

/*
 * STATS.h defines SStats and SkaterStatsCount and includes this header after
 * them, so the mutual include resolves in either entry order.
 */
#include "STATS.h"

/**
 * Static identity, appearance, and gameplay settings for the fourteen skaters,
 * defined by STATS.cpp.
 */
extern SStats Stats[SkaterStatsCount];

#endif // STATSTABLE_INC_H
