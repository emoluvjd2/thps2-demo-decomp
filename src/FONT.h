// Text that is queued during a frame and drawn at its end.
#ifndef FONT_INC_H
#define FONT_INC_H

#include "TYPES.h"
#include "SANIMFRAME.h"

/** Look up the letters of both fonts. */
void Font_Init(void);

/** Empty the queue for a new frame. */
void Font_Reset(void);

/** Queue a string; it must stay in memory until it is drawn. */
void Font_String(Uint16 X, Uint16 Y, char *pString,
                 Uint8 r, Uint8 g, Uint8 b,
                 Uint8 BigText);

/** Queue a number, written in decimal. */
void Font_Number(Uint16 X, Uint16 Y, Sint32 Num,
                 Uint8 r, Uint8 g, Uint8 b,
                 Uint8 BigText);

/** Draw the queued strings. */
void Font_Display(void);

/** The letters of the large font. */
extern SAnimFrame *BigFontAnim;

/** Next free byte in NumberStrings. */
extern char *pNumberStrings;

/** The numbers queued by Font_Number, as text. */
extern char NumberStrings[512];

#endif // FONT_INC_H
