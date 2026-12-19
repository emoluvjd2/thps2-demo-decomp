#ifndef CAREERSCREENELEMENT_INC_H
#define CAREERSCREENELEMENT_INC_H

#include "SCREENTOOLS.h"

/** Career totals and earned-medal display for the selected skater. */
struct CareerScreenElement : ScreenElementList {
    CareerScreenElement(Font *pFont, int homeX, int homeY, int screenX, int screenY);
    ~CareerScreenElement();
    void draw(int x, int y);
    void refresh();
    void update();

    struct ScreenElement *mpMedalIcons[3];
    int mDelay[9];
};

#endif // CAREERSCREENELEMENT_INC_H
