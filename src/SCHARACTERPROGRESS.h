// Career progress record for one skater.
#ifndef SCHARACTERPROGRESS_INC_H
#define SCHARACTERPROGRESS_INC_H

/** Persistent goal, medal, and earnings state for one skater. */
struct SCharacterProgress
{
    char NumTapes;
    char NumBronze;
    char NumSilver;
    char NumGold;
    char GoalMask[8];
    char Medals[9];
    int CareerEarnings;
    int Cash;
};

#endif // SCHARACTERPROGRESS_INC_H
