#ifndef WIBBLETABLES_INC_H
#define WIBBLETABLES_INC_H

#include "TYPES.h"

/** Each of the 16 amplitudes has one cycle of signed texture offsets. */
enum WibbleLayout
{
    WibbleAmplitudeCount = 16,
    WibbleSamplesPerCycle = 64,
    WibbleTableSize = WibbleAmplitudeCount * WibbleSamplesPerCycle
};

extern Sint16 WibbleTables[WibbleTableSize];

#endif // WIBBLETABLES_INC_H
