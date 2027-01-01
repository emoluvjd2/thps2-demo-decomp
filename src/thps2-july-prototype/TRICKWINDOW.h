// The window where tricks are bought and put on button combinations. Both the
// trick screen and the skater editor show it.
#ifndef TRICKWINDOW_INC_H
#define TRICKWINDOW_INC_H

#include "TYPES.h"
#include "DIALOGBOX.h"
#include "MENU.h"
#include "PROMPTSCREENELEMENT.h"
#include "SCHARACTERPROGRESS.h"
#include "SCREENTOOLS.h"
#include "TRICKDATABASE.h"

struct ScoreScreenElement;

/** Cash and specials in use. The specials blink as a warning. */
struct BuyTrickWindow : ScreenElementList
{
    BuyTrickWindow(Font *pLabelFont, Font *pValueFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~BuyTrickWindow();
    /** Keep the cash and the number of specials up to date, and blink the specials after a warning. */
    void update();

    /** Blink the number of specials. */
    void showWarning();

    ScoreScreenElement *mpCashItem;
    TextScreenElement *mpSpecials;
    TextScreenElement *mpSpecialsLabel;
    /** Frames left of the present blink. */
    Sint32 mBlinkTime;
    /** Blinks left after the present one. */
    Sint32 mBlinksLeft;
};

/** The whole trick window: kinds of trick, combinations, tricks to choose. */
struct TrickWindow : ScreenElementList
{
    TrickWindow(Sint32 homeX, Sint32 homeY);
    ~TrickWindow();
    /** Draw the heading, prompts and boxes for what is being chosen, and the window. */
    void draw(Sint32 x, Sint32 y);
    /** Move the elements of the window while it is shown. */
    void update();
    /** Go back to the first item in every menu. */
    void reset_menus();
    /** Handle the pad. Returns one of the EResult values. */
    Sint32 handlePress();

    /** What the pad did in the window. */
    enum EResult { RESULT_NONE = 0, RESULT_DONE = 1, RESULT_BACK = 2 };

    /** What is being chosen. */
    enum EState {
        STATE_EDITTRICKSET = 0,
        STATE_CONFIGTRICKS = 1,
        STATE_BUYTRICKS = 2,
        /** Asks whether to buy the trick. */
        STATE_CONFIRMPURCHASE = 3
    };

    Font mHeadingFont;
    Font mLabelFont;
    Font mValueFont;
    Font mPromptFont;
    Font mComboFont;
    Font mDialogFont;
    ScrollingMenu2 *mpEditMenu;
    VMenuItem *mpEditMenuItem[MaxMenuItems];
    ScrollingMenu2 *mpConfigMenu;
    /** The combinations, which have a second column for the trick, and Done. */
    VMenuItem *mpConfigMenuItem[MaxMenuItems];
    ScrollingMenu2 *mpBuyMenu;
    ColumnTextMenuItem *mpBuyMenuItem[MaxMenuItems];
    TextMenuProperties *mpTrickSetProperties;
    TextMenuProperties *mpTitleProperties;
    TextMenuProperties *mpComboProperties;
    TextMenuProperties *mpTrickProperties;
    TextMenuProperties *mpDoneProperties;
    TextMenuProperties *mpEmptyProperties;
    DialogBox *mpDialogBox;
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    BuyTrickWindow *mpBuyTrickWindow;
    TextScreenElement *mpHeading;
    TextScreenElement *mpCombo;
    /** The prompt that offers to empty a combination. */
    PromptScreenElement *mpUnassignPrompt;
    TrickDatabase mTrickDatabase;
    Sint32 mState;

private:
    /** Make the menu of the kinds of trick, and the looks of all the menus. */
    void set_up_initial_menu();
    /** Make the menus of combinations and tricks for the chosen kind of trick. */
    void set_menu();
    /** List every combination for special tricks. */
    void set_specials_menu();
    /** List the ordinary combinations that go with the chosen kind of trick. */
    void set_tricks_menu();
    /** Let only the tricks that fit a special combination be selected, and every trick for the others. */
    void set_buy_menu();
    /** Return the kind of trick an item of the first menu stands for. */
    Sint32 get_trickset_flags(Sint32 trickSet);
    /** Run the menu of the kinds of trick. */
    Sint32 handle_trickset_press();
    /** Run the menu of combinations. */
    Sint32 handle_configtricks_press();
    /** Run the menu of tricks. */
    Sint32 handle_buytricks_press();
    /** Run the question whether to buy the trick. */
    Sint32 handle_confirmpurchase_press();
    /** Put a trick on the highlighted combination, or warn that it cannot be. */
    void handle_assign_trick(Sint32 trickIndex);
    /** Empty the highlighted combination. */
    void handle_unassign_trick();
};

#endif // TRICKWINDOW_INC_H
