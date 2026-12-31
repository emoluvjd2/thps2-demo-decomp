// The part of the skater editor with the name, hometown, age, style, stance and
// weight of the skater.
#ifndef BIOWINDOW_INC_H
#define BIOWINDOW_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "MENU.h"
#include "SCREENTOOLS.h"
#include "SCUSTOMSKATER.h"

/** The people who made the game, as skaters. An empty name ends the list. */
extern SCustomInfo SkateTeam[];

/** Item of the windows of the skater editor that goes on to the next window. */
enum { MENU_CONTINUE = -1 };

/** Name, hometown, age, style, stance and weight in a menu. */
struct BioWindow : ScreenElementList
{
    /** Build the pictures, the letters for the names, and the menu. */
    BioWindow(Sint32 homeX, Sint32 homeY);
    /** Delete the menu, the letters and the arrows. */
    ~BioWindow();
    /** Handle the pad; return WINDOW_OPEN, or how the window was left. */
    Sint32 handlePress();
    /** Move through the menu, and change the style, the stance or the weight. */
    void update();
    /** Draw the letters while a name is entered, otherwise the menu with its values. */
    void draw(Sint32 x, Sint32 y);
    /** Highlight the first item. */
    void ResetMenu();
    /** Test whether the letters for a name are shown. */
    bool IsEnteringName();

    enum { IconCount = 5 };

    /** Whether the name just entered is that of a maker of the game. */
    Sint32 mIsTeamMember;
    Font mNameFont;
    ScrollingMenu2 *mpMenu;
    VMenuItem *mpItem[MaxMenuItems];
    TextMenuProperties *mpProperties;
    TextMenuProperties *mpValueProperties;
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    NameControl *mpNameControl;
    /** STATE_ value. */
    Sint32 mState;
    /** Pictures of the three styles and the two stances. */
    SpriteScreenElement *mpIcon[IconCount];

private:
    /** What the pad controls. */
    enum { STATE_MENU = 0, STATE_ENTERING_NAME = 1 };

    /** Build the menu. */
    void set_up_menu();
    /** Test whether the skater has the name of a person who made the game, and take over the age. */
    bool is_team_member();
};

#endif // BIOWINDOW_INC_H
