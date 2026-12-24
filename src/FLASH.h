// Public screen-flash and fade interface.
#ifndef FLASH_INC_H
#define FLASH_INC_H

#include "TYPES.h"

/** Clears all active screen-flash and fade state. */
void Flash_Reset(void);

/** Reports whether the active fade has finished. */
Sint32 Flash_FadeFinished(void);

/** Starts a colored screen flash when its importance is high enough. */
void Flash_Screen(
    Uint8 StartR, Uint8 StartG, Uint8 StartB,
    Sint32 Frames, Uint8 Importance, Sint32 Sort);

/** Starts a full-screen fade over the requested number of frames. */
void Flash_Fade(Sint32 Frames, Sint32 Sort);

/** Advances the active flash or fade by one frame. */
void Flash_Update(void);

/** Draws the active flash or fade into the panel ordering table. */
void Flash_Display(void);

#endif // FLASH_INC_H
