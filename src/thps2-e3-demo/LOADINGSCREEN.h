// The picture, text and progress bar shown while a level loads.
#ifndef LOADINGSCREEN_INC_H
#define LOADINGSCREEN_INC_H

#include "TYPES.h"

/** Clear the place of the progress bar and start filling it over a number of seconds. */
void LoadingScreen_StartGauge(Sint32 seconds, Sint32 y, Sint32 width, Sint32 height);

/** Stop the progress bar where it stands. */
void LoadingScreen_GaugeOff(void);

/** Draw the progress bar for the time that has gone by. */
void LoadingScreen_UpdateProgress(void);

/** Copy the picture without its progress bar over the one with it. */
void LoadingScreen_RemoveBar(void);

#endif // LOADINGSCREEN_INC_H
