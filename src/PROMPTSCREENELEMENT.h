#ifndef PROMPTSCREENELEMENT_INC_H
#define PROMPTSCREENELEMENT_INC_H

#include "TYPES.h"
#include "SCREENTOOLS.h"

/** Prompt row containing an icon and its explanatory text. */
struct PromptScreenElement : ScreenElementList {
    PromptScreenElement(char *pFileName, char *pString, Font *pFont,
                        s32 homeX, s32 homeY, s32 screenX, s32 screenY);
    ~PromptScreenElement();
    s32 width();
};

#endif // PROMPTSCREENELEMENT_INC_H
