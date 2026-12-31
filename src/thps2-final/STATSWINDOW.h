// STATSWINDOW.h -- The list of a skater's skills, where points are bought,
// and the panel beside it that shows what they cost.
#ifndef STATSWINDOW_INC_H
#define STATSWINDOW_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "MENU.h"
#include "SCHARACTERPROGRESS.h"
#include "SCREENTOOLS.h"

class DialogBox;
struct ScoreScreenElement;

/** Panel with the skater's cash and the price of the next skill point. */
struct LevelUpWindow : ScreenElementList
{
    /** Build the panel: cash, the price of a point or the free points left, and a frame. */
    LevelUpWindow(Font *pTitleFont, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Remember the skills and cash a skater has now. */
    void SetSkater(Sint32 skater);
    /** Delete the panel with its texts. */
    ~LevelUpWindow();
    /** Show the skater's cash, and the price of the next point or the free points left. */
    void refresh();
    /** Exchange the points one style of skating adds for those of the present style. */
    void ChangeStyle(Sint32 oldStyle);
    /** Test whether points were bought since the skater was set. */
    bool PointsChanged();
    /** Return the question to ask before the points are kept. */
    char *GetConfirmationMessage();

    ScoreScreenElement *mpCashItem;
    ScoreScreenElement *mpNextPointItem;
    TextScreenElement *mpPriceText;
    TextScreenElement *mpPointsLeft;
    /** Skills and cash of the skater when it was set. */
    Uint8 mInitialPoints[NUMSTATS];
    Sint32 mInitialCash;
    /** The question of GetConfirmationMessage. */
    char mConfirmationMsg[128];
};

/** Result of a press in one of the windows of the skater screens. */
enum EWindowResult { WINDOW_OPEN = 0, WINDOW_ACCEPTED = 1, WINDOW_CLOSED = 2 };

/** The skills of the current player's skater. */
struct StatsWindow : ScreenElementList
{
    /** Build the list of skills, its fonts and pictures, and the panel beside it. */
    StatsWindow(Sint32 homeX, Sint32 homeY);
    /** Delete the menu, its items and pictures, and an open question. */
    ~StatsWindow();
    /** Handle the pad; return a WINDOW_ value. */
    Sint32 handlePress();
    /** Draw the question, the menu and the panel, unless the window is hidden. */
    void draw(Sint32 x, Sint32 y);
    /** Move through the menu while no question is open, and update the panel. */
    void update();
    /** Build the menu: one item for each skill and one to continue. */
    void set_up_menu();
    /** Highlight the first skill. */
    void ResetMenu();
    /** Exchange the points one style of skating adds for those of the present style. */
    void ChangeStyle(Sint32 oldStyle);
    /** Keep the points that were bought. */
    void CommitPurchase();

    Font mMenuFont;
    Font mNumberFont;
    Font mDialogFont;
    ScrollingMenu2 *mpMenu;
    VMenuItem *mpMenuItem[MaxMenuItems];
    TextMenuProperties *mpMenuProps;
    Sprite2 *mpDots;
    LevelUpWindow *mpLevelUpWindow;
    DialogBox *mpDialogBox;
    /** What handlePress returns once the dialog is answered with yes. */
    Sint32 mDialogResult;
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
};

#endif // STATSWINDOW_INC_H
