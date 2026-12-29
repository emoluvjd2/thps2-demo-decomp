#ifndef CAREERSCREENELEMENT_INC_H
#define CAREERSCREENELEMENT_INC_H

#include "TYPES.h"
#include "SCREENTOOLS.h"
#include "SCHARACTERPROGRESS.h"

/** Career totals and earned-medal display for the selected skater. */
struct CareerScreenElement : ScreenElementList {
    /** Frames from one medal to the next when they appear. */
    enum { MedalDelay = 5 };

    /** Create the display with its three medal icons. */
    CareerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the medal icons. */
    ~CareerScreenElement();
    /** Draw the career's totals and medals. */
    void draw(Sint32 x, Sint32 y);
    /** Take over the chosen skater's career. */
    void refresh();
    /** Update the parts of the display. */
    void update();

    ScreenElement *mpMedalIcons[3];
    Sint32 mDelay[CareerMedalSlotCount];
};

#endif // CAREERSCREENELEMENT_INC_H
