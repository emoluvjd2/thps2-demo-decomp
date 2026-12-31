#ifndef PROMPTSCREENELEMENT_INC_H
#define PROMPTSCREENELEMENT_INC_H

#include "TYPES.h"
#include "SCREENTOOLS.h"

/** Heights of a prompt: where it is shown, and where it waits below the screen. */
enum { PromptY = 220, HiddenPromptY = 260 };

/** Prompt row containing an icon and its explanatory text. */
struct PromptScreenElement : ScreenElementList
{
    /** Build the prompt from the picture of a button and a text. */
    PromptScreenElement(char *pFileName, char *pString, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Free the picture and the text. */
    ~PromptScreenElement();
    /** Width of the picture, the text and the space between them. */
    Sint32 width();
    /** Change the text of the prompt. */
    void setString(char *pString);

    TextScreenElement *mpTextElement;
};

#endif // PROMPTSCREENELEMENT_INC_H
