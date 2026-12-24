// Career progress record for one skater.
#ifndef SCHARACTERPROGRESS_INC_H
#define SCHARACTERPROGRESS_INC_H

#include "TYPES.h"

/** Ordinary career levels award one tape for each of the five goals. */
static const Sint32 CareerOrdinaryGoalCount = 5;

/** Persistent goal, medal, and earnings state for one skater. */
struct SCharacterProgress
{
    char NumTapes;
    char NumBronze;
    char NumSilver;
    char NumGold;
    char GoalMask[8];
    char Medals[9];
    Sint32 CareerEarnings;
    Sint32 Cash;
};

#endif // SCHARACTERPROGRESS_INC_H
