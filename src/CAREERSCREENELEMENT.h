#ifndef CAREERSCREENELEMENT_INC_H
#define CAREERSCREENELEMENT_INC_H

#include "TYPES.h"
#include "SCREENTOOLS.h"

/** Career totals and earned-medal display for the selected skater. */
struct CareerScreenElement : ScreenElementList {
    CareerScreenElement(Font *pFont, s32 homeX, s32 homeY, s32 screenX, s32 screenY);
    ~CareerScreenElement();
    void draw(s32 x, s32 y);
    void refresh();
    void update();

    struct ScreenElement *mpMedalIcons[3];
    s32 mDelay[9];
};

#endif // CAREERSCREENELEMENT_INC_H
