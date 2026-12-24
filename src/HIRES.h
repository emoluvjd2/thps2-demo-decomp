#ifndef HIRES_H
#define HIRES_H

#include "TYPES.h"

struct SViewport;

/** High-resolution rendering initialization hook; does nothing. */
void HiRes_Init(bool clear_screen);

/** Set up the camera for a rotating skater preview. */
SViewport *HiRes_SetupPreview(void);

/** Clears the current double buffer's panel ordering table. */
void HiRes_ClearOTag(void);

/** Draws the current ordering table and swaps to the other double buffer. */
void HiRes_DrawOTag(void);

/** Runs the high-resolution title-screen front end. */
void HiRes_TitleScreen(void);

/** Selects the requested level and skater, then launches gameplay. */
void kickIt(Sint32 Selected, Sint32 guy);

#endif // HIRES_H
