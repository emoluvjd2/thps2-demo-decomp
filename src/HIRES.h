#ifndef HIRES_H
#define HIRES_H

enum {
    HiresSkaterRegionCount = 14,
};

struct SViewport;

/** High-resolution rendering initialization hook; does nothing. */
void HiRes_Init(bool clear_screen);

/** Clears the current double buffer's panel ordering table. */
void HiRes_ClearOTag(void);

/** Draws the current ordering table and swaps to the other double buffer. */
void HiRes_DrawOTag(void);

/** Runs the high-resolution title-screen front end. */
void HiRes_TitleScreen(void);

/** Selects the requested level and skater, then launches gameplay. */
void kickIt(int Selected, int guy);

#endif // HIRES_H
