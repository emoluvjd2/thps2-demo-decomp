#ifndef WIBBLETABLES_INC_H
#define WIBBLETABLES_INC_H

#include "TYPES.h"

/** Header preceding each inline group of texture-wibble vertex records. */
struct STexWibItemInfo {
    u32 ItemOffset;
    s16 uVel;
    s16 vVel;
    s32 Frequency;
    u16 NumFaces;
    u8 ZeroUAmplitudes;
    u8 ZeroVAmplitudes;
};

/** Each of the 16 amplitudes has one cycle of signed texture offsets. */
enum WibbleLayout
{
    WibbleAmplitudeCount = 16,
    WibbleSamplesPerCycle = 64,
    WibbleTableSize = WibbleAmplitudeCount * WibbleSamplesPerCycle
};

extern s16 WibbleTables[WibbleTableSize];

#endif // WIBBLETABLES_INC_H
