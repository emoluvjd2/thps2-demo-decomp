// Public screen-flash and fade interface.
#ifndef FLASH_INC_H
#define FLASH_INC_H

#include "TYPES.h"

/** Frames in which the screen fades: when a movie or the menus follow, and when a menu closes. */
enum { SlowFadeFrames = 32, QuickFadeFrames = 16 };

/** End any flash or fade. */
void Flash_Reset(void);

/** Test whether the fade has finished. */
Sint32 Flash_FadeFinished(void);

/** Start a colored flash, unless a more important one is on the screen. */
void Flash_Screen(
    Uint8 StartR, Uint8 StartG, Uint8 StartB,
    Sint32 Frames, Uint8 Importance, Sint32 Sort);

/** Fade the screen to black over a number of frames. */
void Flash_Fade(Sint32 Frames, Sint32 Sort);

/** Advance the flash or fade by one frame. */
void Flash_Update(void);

/** Draw the flash or fade over the whole screen. */
void Flash_Display(void);

#endif // FLASH_INC_H
