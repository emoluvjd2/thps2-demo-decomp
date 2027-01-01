#ifndef PROMPTSCREENELEMENT_INC_H
#define PROMPTSCREENELEMENT_INC_H

#include "TYPES.h"
#include "SCREENTOOLS.h"

/** Y of a prompt, counted from MenuTop: where it is shown, and where it waits below the screen. */
enum { PromptY = 220, HiddenPromptY = SCREENHEIGHT + 20 };

/** Prompt row containing an icon and its explanatory text. */
struct PromptScreenElement : ScreenElementList
{
    /** Pixels between the picture and the text. */
    enum { PROMPT_SPACING = 4 };

    /** Build the prompt from the picture of a button and a text. */
    PromptScreenElement(char *pFileName, char *pString, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Free the picture and the text. */
    ~PromptScreenElement();
    /** Width of the picture, the text and the space between them. */
    Sint32 width();
};

#endif // PROMPTSCREENELEMENT_INC_H
