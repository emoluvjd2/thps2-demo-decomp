// Header for FONT.cpp
#ifndef FONT_INC_H
#define FONT_INC_H

#include "TYPES.h"
#include "SANIMFRAME.h"

/** Initializes the immediate-mode font queue. */
void Font_Init(void);

/** Clears the queued font strings for the next frame. */
void Font_Reset(void);

/** Queues one string for immediate-mode font rendering. */
void Font_String(u16 x, u16 y, char *text,
                 u8 red, u8 green, u8 blue,
                 u8 bigText);

/** Queues one integer for immediate-mode font rendering. */
void Font_Number(u16 x, u16 y, s32 number,
                 u8 red, u8 green, u8 blue,
                 u8 bigText);

/** Draws the queued font strings. */
void Font_Display(void);

/** Glyph animation used by the large immediate-mode font. */
extern SAnimFrame *BigFontAnim;

/** Next free byte in NumberStrings for the current frame. */
extern char *pNumberStrings;

/** Scratch storage for the decimal strings queued by Font_Number. */
extern char NumberStrings[512];

#endif // FONT_INC_H
