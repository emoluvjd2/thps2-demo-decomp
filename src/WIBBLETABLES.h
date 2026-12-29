#ifndef WIBBLETABLES_INC_H
#define WIBBLETABLES_INC_H

#include "TYPES.h"

/** Header preceding each inline group of texture-wibble vertex records. */
struct STexWibItemInfo {
    Uint32 ItemOffset;
    Sint16 uVel;
    Sint16 vVel;
    Sint32 Frequency;
    Uint16 NumFaces;
    Uint8 ZeroUAmplitudes;
    Uint8 ZeroVAmplitudes;
};

/** Each of the 16 amplitudes has one cycle of signed texture offsets. */
enum WibbleLayout
{
    WibbleAmplitudeCount = 16,
    WibbleSamplesPerCycle = 64,
    WibbleTableSize = WibbleAmplitudeCount * WibbleSamplesPerCycle
};

/** The offsets of all amplitudes, one after the other. */
extern Sint16 WibbleTables[WibbleTableSize];

#endif // WIBBLETABLES_INC_H
