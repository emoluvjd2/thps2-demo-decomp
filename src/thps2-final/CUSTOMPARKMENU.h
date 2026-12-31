// The menu of the player's own parks.
#ifndef CUSTOMPARKMENU_INC_H
#define CUSTOMPARKMENU_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "MENU.h"
#include "SCREENTOOLS.h"

/** The menu for playing or loading a park of the player's own. */
struct CustomParkMenu : ScreenElementList
{
    /** Build the menu at a place on the screen. */
    CustomParkMenu(Font *pFont, Sint32 x, Sint32 y);
    /** Release the menu with its entries and their style. */
    ~CustomParkMenu();
    /** Move the highlight to the entry for playing. */
    void highlightPlay();
    /** Draw the menu and handle the pads. */
    void draw(Sint32 x, Sint32 y);
    /** Return the entry chosen since the last picture, or 0, and which pad chose it. */
    Sint32 getChoice(Sint32 *pPad);

    /** The entries, as getChoice returns them. */
    enum { PARK_PLAY = 1, PARK_BACK = 2, PARK_MEMORY_CARD = 3, PARK_PRE_MADE = 4 };

    ScrollingMenu2 *mpMenu;
    TextMenuItem *mpItem[MaxMenuItems];
    TextMenuProperties *mpProps;
    /** The entry chosen, or 0. */
    Sint32 mChoice;
    /** EmptyCustomPark as the menu shows it: the park cannot be played while it is empty. */
    bool mParkEmpty;
    /** The pad that chose the entry. */
    Sint32 mPad;
};

#endif // CUSTOMPARKMENU_INC_H
