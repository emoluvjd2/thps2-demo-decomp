// MENU.h -- menu items, menus and menu wrappers.
#ifndef MENU_INC_H
#define MENU_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"

/** Number of items a menu has room for. */
const Sint32 MaxMenuItems = 16;

/** Result of a menu when no item is highlighted, or when it was canceled. */
enum { NoMenuItem = -1 };

/** Identifier of the title of a menu. */
enum { MenuTitleId = -1 };

/** Base menu item. */
class MenuItem : public CClass {
public:
    /** Build an item with an identifier. */
    MenuItem(Sint32 id);
    /** Destroy the item. */
    ~MenuItem();
    /** Set the place of the item; an item without one does nothing. */
    virtual void setXY(Sint32 x, Sint32 y) {}
    /** Draw the item; an item without a picture does nothing. */
    virtual void draw() {}
    /** Set whether the item is highlighted. */
    virtual void setHighlightState(bool highlight_state);
    /** Set the state an item keeps for itself, such as its choice. */
    virtual void setItemState(Sint32 state);
    /** Handle a press that is not for the menu; only prints a debug line here. */
    virtual void processPress(Sint32 press);
    /** Go on by one frame; does nothing here. */
    virtual void update();

    Sint32 ID;
    bool Selectable;
    bool Choosable;
    bool Highlighted;
    Sint32 InternalState;
    Sint32 W;
    Sint32 H;
    Sint32 X;
    Sint32 Y;
};

/** Menu item with horizontal justification. */
class VMenuItem : public MenuItem {
public:
    /** Build an item that can be added to a menu. */
    VMenuItem(Sint32 id);

    Sint32 JustX;
};

/** Base menu container with a fixed item array. */
class BasicMenu : public CClass {
public:
    /** Set the arrows beside the selected item. */
    virtual void setArrows(SlicedImage2 *left, SlicedImage2 *right, Sint32 spacing);
    /** Lay out the items and highlight the selected one; each kind of menu has its own way. */
    virtual void activate() {}
    /** Draw the arrows and the items; each kind of menu has its own way. */
    virtual void draw() {}
    /** Go on by one frame; each kind of menu has its own way. */
    virtual void update() {}
    /** Handle a press; each kind of menu has its own way. */
    virtual void processPress(Sint32 press) {}
    /** Add an item; each kind of menu has its own way. */
    virtual void addItem(VMenuItem *item) {}
    /** Return the identifier of the highlighted item, or NoMenuItem. */
    Sint32 getHighlighted();
    /** Highlight the item with an identifier. */
    void setHighlighted(Sint32 id);

    SlicedImage2 *LeftArrow;
    SlicedImage2 *RightArrow;
    Sint32 ArrowSpace;
    VMenuItem *Item[MaxMenuItems];
    Sint32 HighestSlot;
    Sint32 Selected;
    Sint32 X;
    Sint32 Y;
    Sint32 W;
    Sint32 H;
};

/** Font and color configuration shared by a menu's text items. */
class TextMenuProperties : public CClass {
public:
    /** Set the usual scales and colors. */
    TextMenuProperties();

    Font TheFont;
    Sint32 BigScale;
    Sint32 NormalScale;
    Sint32 SelectedR;
    Sint32 SelectedG;
    Sint32 SelectedB;
    Sint32 NormalR;
    Sint32 NormalG;
    Sint32 NormalB;
    Sint32 GrayR;
    Sint32 GrayG;
    Sint32 GrayB;
};

/** Text-based menu item. */
class TextMenuItem : public VMenuItem {
public:
    /** Build an item with a label. */
    TextMenuItem(Sint32 id, const char *text, TextMenuProperties &properties);
    /** Destroy the item. */
    ~TextMenuItem();
    /** Set the top left corner of the item. */
    void setXY(Sint32 x, Sint32 y);
    /** Draw the label in the color of its state. */
    void draw();

    char Text[32];
    TextMenuProperties *TheProperties;
};

/** Unselectable title line. */
class TitleMenuItem : public TextMenuItem {
public:
    /** Build a title, with half a line free under it. */
    TitleMenuItem(Sint32 id, const char *text, TextMenuProperties &properties);
    /** Draw the title in the selected color. */
    void draw();
};

/** Item that cycles through several text options. */
class SelectMenuItem : public VMenuItem {
public:
    /** Destroy the item. */
    ~SelectMenuItem();
    /** Set the top left corner of the item. */
    void setXY(Sint32 x, Sint32 y);
    /** Draw the label and all choices on one line, the chosen one bright. */
    void draw();
    /** Choose the option before on a left press and the one after on a right press. */
    void processPress(Sint32 press);

    bool AmHighlighted;
    char Option[6][32];
    Sint32 NumOptions;
    Sint32 Spacing;
    TextMenuProperties *TheProperties;
    Sint32 SmallW;
};

/** Vertical menu layout. */
class VerticalMenu2 : public BasicMenu {
public:
    /** Build an empty menu in a rectangle. */
    VerticalMenu2(Sint32 x, Sint32 y, Sint32 w, Sint32 h,
                  Sint32 just_x, Sint32 just_y, Sint32 spacing);
    /** Destroy the menu; its items stay. */
    ~VerticalMenu2();
    /** Lay out the items and highlight the selected one. */
    void activate();
    /** Draw the arrows and the items. */
    void draw();
    /** Update every item. */
    void update();
    /** Pass left and right to the selected item; up and down move the highlight. */
    void processPress(Sint32 press);
    /** Add an item at the end. */
    void addItem(VMenuItem *item);

    Sint32 JustX;
    Sint32 JustY;
    Sint32 Spacing;
};

/** Scrolling menu layout. */
class ScrollingMenu2 : public BasicMenu {
public:
    /** Build an empty menu in a rectangle. */
    ScrollingMenu2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 just_x,
                   Sint32 slide_amount);
    /** Destroy the menu; its items stay. */
    ~ScrollingMenu2();
    /** Lay out the items and highlight the selected one. */
    void activate();
    /** Draw the arrows and the items. */
    void draw();
    /** Scroll toward the selected item and update every item. */
    void update();
    /** Pass left and right to the selected item; up and down move the highlight. */
    void processPress(Sint32 press);
    /** Add an item at the end. */
    void addItem(VMenuItem *item);

    Sint32 JustX;
    Sint32 RY[MaxMenuItems];
    Sint32 ArrowSlide;
    Sint32 Top;
    Sint32 Bottom;
};

/** Base wrapper that drives one menu from pad input. */
class MenuWrapper : public CClass {
public:
    /** Read the pad and move the menu; does nothing here. */
    virtual void HandleInput() {}
    /** Report whether the menu accepted or canceled input; returns nothing here. */
    virtual bool TestComplete() {}
    /** Return the identifier that TestComplete recorded. */
    virtual Sint32 GetHighlightedId();

    BasicMenu *Menu;
    Sint32 HighlightedId;
};

/** Complete text menu system. */
class TextMenuWrapper : public MenuWrapper {
public:
    /** Build a text menu from parallel label and identifier arrays. */
    TextMenuWrapper(char *const *string_list, Sint32 *id_list, Sint32 num_items,
                    char *font_name, bool use_scrolling_menu);
    /** Destroy the items and the menu. */
    ~TextMenuWrapper();
    /** Read the pad, move the menu and update it. */
    void HandleInput();
    /** Test for Start, X or Triangle, and record the choice. */
    bool TestComplete();

    TextMenuProperties Props;
    VMenuItem *ItemList[32];
    Sint32 NumItems;
};

#endif // MENU_INC_H
