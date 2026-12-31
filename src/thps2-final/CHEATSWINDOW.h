// The window of the cheats.
#ifndef CHEATSWINDOW_INC_H
#define CHEATSWINDOW_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "MENU.h"
#include "SCREENTOOLS.h"
#include "STATS.h"

/** The cheats the player has earned, above pictures of the skaters. */
struct CheatsWindow : ScreenElementList
{
    /** Build the entries of the cheats and the pictures of the skaters. */
    CheatsWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow);
    /** Free the menu with its entries and the pictures. */
    ~CheatsWindow();
    /** Move what the window holds while it is shown. */
    void update();
    /** Move and draw the menu and the pictures. */
    void draw(Sint32 x, Sint32 y);
    /** Leave the cheats with X on the last entry or with Triangle. */
    Sint32 handlePress();
    /** Make the entries show what the cheats are set to. */
    void GetSettings();
    /** Set the cheats to what the entries show. */
    void CommitChanges();
    /** Test whether left and right change the highlighted cheat. */
    bool ShowsChangePrompt();
    /** Test whether X takes the highlighted entry. */
    bool ShowsAcceptPrompt();

    /** Number of the entry that goes back. */
    enum { CHEATS_BACK = -1 };

    /** The menu, its entries and the looks of open and locked cheats. */
    ScrollingMenu2 *mMenu;
    VMenuItem *mItem[MaxMenuItems];
    TextMenuProperties *mProps;
    TextMenuProperties *mLockedProps;
    /** Pictures of the skaters; gray for a career that is not finished. */
    Sprite2 *mPortrait[SkaterStatsCount];
};

#endif // CHEATSWINDOW_INC_H
