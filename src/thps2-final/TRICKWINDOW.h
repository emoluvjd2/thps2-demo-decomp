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

/** Cash, specials in use, and warnings that take their place for a moment. */
struct BuyTrickWindow : ScreenElementList
{
    BuyTrickWindow(Font *pLabelFont, Font *pValueFont, Font *pComboFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~BuyTrickWindow();
    /** Keep the cash and the number of specials up to date and blink the warnings. */
    void update();

    /** What can blink. */
    enum EWarning {
        /** Not enough cash. */
        WARNING_CASH = 0,
        /** Every special is in use. */
        WARNING_SPECIALS = 1,
        /** The special is on another combination already. */
        WARNING_ASSIGNED = 2,
        WARNING_COUNT = 3
    };

    /** Blink one of the lines. A text given is shown as the other combination. */
    void showWarning(Sint32 warning, char *pCombo);

    ScoreScreenElement *mpCashItem;
    TextScreenElement *mpCashLabel;
    TextScreenElement *mpSpecials;
    TextScreenElement *mpSpecialsLabel;
    TextScreenElement *mpAssigned;
    TextScreenElement *mpAssignedLabel;
    /** Frames left of the present blink. */
    Sint32 mBlinkTime[WARNING_COUNT];
    /** Blinks left after the present one. */
    Sint32 mBlinksLeft[WARNING_COUNT];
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
        STATE_CONFIRMPURCHASE = 3,
        /** Tells that every special is in use. */
        STATE_SPECIALSMAXED = 4
    };

    /** Buttons explained at the bottom. */
    enum { PROMPT_SELECT, PROMPT_UNASSIGN, PROMPT_ACCEPT, PROMPT_BACK, PROMPT_COUNT };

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
    TextBox *mpSpecialsMaxed;
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    BuyTrickWindow *mpBuyTrickWindow;
    TextScreenElement *mpHeading;
    TextScreenElement *mpCombo;
    PromptScreenElement *mpPrompt[PROMPT_COUNT];
    TrickDatabase mTrickDatabase;
    Sint32 mState;
    STrickConfig *mpConfig;

private:
    /** Make the menu of the kinds of trick, and the looks of all the menus. */
    void set_up_initial_menu();
    /** List the combinations for the chosen kind of trick. */
    void set_menu();
    /** List every combination for special tricks. */
    void set_specials_menu();
    /** List the ordinary combinations that go with the chosen kind of trick. */
    void set_tricks_menu();
    /** List the tricks that fit the chosen combination. */
    void set_buy_menu();
    /** Sort the first items of the list of tricks by price. */
    void sort_buy_menu(Sint32 count);
    /** Return the trick on the chosen combination, or 0. */
    SGenericTrick *get_selected_config_trick();
    /** Return the kind of trick an item of the first menu stands for. */
    Sint32 get_trickset_flags(Sint32 trickSet);
    /** Whether a new special needs a place that is not there. */
    bool specials_maxed();
    /** Run the menu of the kinds of trick. */
    Sint32 handle_trickset_press();
    /** Run the menu of combinations. */
    Sint32 handle_configtricks_press();
    /** Run the menu of tricks. */
    Sint32 handle_buytricks_press();
    /** Run the question whether to buy the trick. */
    Sint32 handle_confirmpurchase_press();
    /** Wait for the player to read that every special is in use. */
    Sint32 handle_specialsmaxed_press();
    /** Put a trick on the highlighted combination, or warn that it cannot be. */
    void handle_assign_trick(Sint32 trickIndex);
    /** Empty the highlighted combination. */
    void handle_unassign_trick();
};

#endif // TRICKWINDOW_INC_H
