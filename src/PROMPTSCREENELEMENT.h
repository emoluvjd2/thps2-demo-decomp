#ifndef PROMPTSCREENELEMENT_INC_H
#define PROMPTSCREENELEMENT_INC_H

#include "SCREENTOOLS.h"

/** Prompt row containing an icon and its explanatory text. */
struct PromptScreenElement : ScreenElementList {
    PromptScreenElement(char *pFileName, char *pString, Font *pFont,
                        int homeX, int homeY, int screenX, int screenY);
    ~PromptScreenElement();
    int width();
};

#endif // PROMPTSCREENELEMENT_INC_H
