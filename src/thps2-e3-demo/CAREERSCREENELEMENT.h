#ifndef CAREERSCREENELEMENT_INC_H
#define CAREERSCREENELEMENT_INC_H

#include "TYPES.h"
#include "SCREENTOOLS.h"
#include "SCHARACTERPROGRESS.h"

/** Career totals and earned-medal display for the selected skater. */
struct CareerScreenElement : ScreenElementList
{
    /** Pixels from one medal to the next. */
    enum { MedalSpacing = 68 };

    /** Create the display with its three medal icons. */
    CareerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the medal icons. */
    ~CareerScreenElement();
    /** Draw the career's totals and medals. */
    void draw(Sint32 x, Sint32 y);
    /** Update the parts of the display. */
    void update();

    ScreenElement *mpMedalIcons[3];
    /** Never used. */
    Sint32 mDelay[9];
};

#endif // CAREERSCREENELEMENT_INC_H
