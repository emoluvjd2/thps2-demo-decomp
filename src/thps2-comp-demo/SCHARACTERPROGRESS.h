// Career progress record for one skater.
#ifndef SCHARACTERPROGRESS_INC_H
#define SCHARACTERPROGRESS_INC_H

#include "TYPES.h"

/** Ordinary career levels award one tape for each of the five goals. */
static const Sint32 CareerOrdinaryGoalCount = 5;

/** Competitions of a career, each with a medal to win. */
static const Sint32 CareerCompetitionCount = 3;

/** Places for medals in a career, one for each level. */
enum { CareerMedalSlotCount = 9 };

/** Persistent goal, medal, and earnings state for one skater. */
struct SCharacterProgress
{
    char NumTapes;
    char NumBronze;
    char NumSilver;
    char NumGold;
    char GoalMask[8];
    char Medals[CareerMedalSlotCount];
    Sint32 CareerEarnings;
    Sint32 Cash;
};

#endif // SCHARACTERPROGRESS_INC_H
