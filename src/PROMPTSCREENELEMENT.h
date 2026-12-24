#ifndef PROMPTSCREENELEMENT_INC_H
#define PROMPTSCREENELEMENT_INC_H

#include "TYPES.h"
#include "SCREENTOOLS.h"

/** Prompt row containing an icon and its explanatory text. */
struct PromptScreenElement : ScreenElementList {
    PromptScreenElement(char *pFileName, char *pString, Font *pFont,
                        Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~PromptScreenElement();
    Sint32 width();
};

#endif // PROMPTSCREENELEMENT_INC_H
