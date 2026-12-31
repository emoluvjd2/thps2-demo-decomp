#ifndef VIDEOINFO_INC_H
#define VIDEOINFO_INC_H

#include "SVIDEOINFO.h"

struct SVideoInfo;

/** Replay of the first skater, defined by VIDEO.cpp. */
extern SVideoInfo GVInfo1;

/** Report whether a replay is playing back. */
inline bool Video_Playing(void)
{
    return GVInfo1.VideoMode == VIDEO_PLAYBACK;
}

/** Replay of the second skater, defined by VIDEO.cpp. */
extern SVideoInfo GVInfo2;

#endif // VIDEOINFO_INC_H
