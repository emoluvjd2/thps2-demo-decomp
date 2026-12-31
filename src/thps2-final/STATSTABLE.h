#ifndef STATSTABLE_INC_H
#define STATSTABLE_INC_H

#include "STATS.h"

/** Names, looks and abilities of the skaters, defined by STATS.cpp. */
extern SStats Stats[SkaterStatsCount];

/** Checksums of the billboards that show the skater's logos, ended by a 0. */
extern Uint32 DynamicLogoChecksums[];

#endif // STATSTABLE_INC_H
