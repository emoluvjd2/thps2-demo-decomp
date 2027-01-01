// The credits, a code module of its own.
#ifndef CREDITS_INC_H
#define CREDITS_INC_H

#include "TYPES.h"

struct Font;
struct Sprite2;
struct reloc_mod;

/** Most characters of a line of the credits. */
enum { MaxLineLength = 49 };

/**
 * One line of the credits: some text or a picture. It knows its place on the
 * whole roll.
 */
struct CreditsTextLine
{
    /** What a line stands for. */
    enum { LINE_TEXT, LINE_BITMAP };

    /** Begin an empty line of text in the small font. */
    CreditsTextLine();
    /** Free the picture. */
    ~CreditsTextLine();
    /** Read the line and return its length, or -1 at the end of the text. */
    Sint32 readLine(char *pText);
    /** Read a command that starts a line and return its length, or 0. */
    Sint32 readCommand(char *pText);
    /** Place the line and return its height. */
    Sint32 setup(Sint32 y);
    /** Draw the line with the roll moved up by a number of lines. */
    void draw(Sint32 scroll);

    /** The text, or the file name of the picture. */
    char mText[MaxLineLength + 1];
    /** Distance from the top of the roll. */
    Sint32 mY;
    Sint32 mHeight;
    Sint32 mType;
    Font *mpFont;
    Sprite2 *mpSprite;

    /** The two fonts of the credits, a small one and a large one. Which is which is a best guess. */
    static Font sFont1;
    static Font sFont2;
};

/** Tell the main program what this code module offers. */
void Credits_InitModule(reloc_mod *pModule);

/** Roll the credits. */
void Credits_DoCredits(const Uint32 *p_in, Uint32 *p_out);

#endif // CREDITS_INC_H
