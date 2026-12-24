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
void Font_String(Uint16 x, Uint16 y, char *text,
                 Uint8 red, Uint8 green, Uint8 blue,
                 Uint8 bigText);

/** Queues one integer for immediate-mode font rendering. */
void Font_Number(Uint16 x, Uint16 y, Sint32 number,
                 Uint8 red, Uint8 green, Uint8 blue,
                 Uint8 bigText);

/** Draws the queued font strings. */
void Font_Display(void);

/** Glyph animation used by the large immediate-mode font. */
extern SAnimFrame *BigFontAnim;

/** Next free byte in NumberStrings for the current frame. */
extern char *pNumberStrings;

/** Scratch storage for the decimal strings queued by Font_Number. */
extern char NumberStrings[512];

#endif // FONT_INC_H
