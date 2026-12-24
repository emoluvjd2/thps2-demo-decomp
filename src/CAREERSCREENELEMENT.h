#ifndef CAREERSCREENELEMENT_INC_H
#define CAREERSCREENELEMENT_INC_H

#include "TYPES.h"
#include "SCREENTOOLS.h"

/** Career totals and earned-medal display for the selected skater. */
struct CareerScreenElement : ScreenElementList {
    CareerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~CareerScreenElement();
    void draw(Sint32 x, Sint32 y);
    void refresh();
    void update();

    struct ScreenElement *mpMedalIcons[3];
    Sint32 mDelay[9];
};

#endif // CAREERSCREENELEMENT_INC_H
