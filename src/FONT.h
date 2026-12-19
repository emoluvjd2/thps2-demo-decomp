// Header for FONT.cpp
#ifndef FONT_INC_H
#define FONT_INC_H

/** Initializes the immediate-mode font queue. */
void Font_Init(void);

/** Clears the queued font strings for the next frame. */
void Font_Reset(void);

/** Queues one string for immediate-mode font rendering. */
void Font_String(unsigned short x, unsigned short y, char *text,
                 unsigned char red, unsigned char green, unsigned char blue,
                 unsigned char bigText);

/** Queues one integer for immediate-mode font rendering. */
void Font_Number(unsigned short x, unsigned short y, int number,
                 unsigned char red, unsigned char green, unsigned char blue,
                 unsigned char bigText);

/** Draws the queued font strings. */
void Font_Display(void);

struct SAnimFrame;

/** Glyph animation used by the large immediate-mode font. */
extern SAnimFrame *BigFontAnim; // 0x800DA3D8

/** Next free byte in NumberStrings for the current frame. */
extern char *pNumberStrings;

/** Scratch storage for the decimal strings queued by Font_Number. */
extern char NumberStrings[512];

#endif // FONT_INC_H
