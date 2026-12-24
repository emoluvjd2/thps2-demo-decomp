// MENU.H -- menu items, menus and menu wrappers.
#ifndef MENU_INC_H
#define MENU_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"

/** Base menu item. */
class MenuItem : public CClass {
public:
    MenuItem(Sint32 id);
    ~MenuItem();
    virtual void setXY(Sint32 x, Sint32 y) {}
    virtual void draw() {}
    virtual void setHighlightState(bool highlight_state);
    virtual void setItemState(Sint32 state);
    virtual void processPress(Sint32 press);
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
    VMenuItem(Sint32 id);

    Sint32 JustX;
};

/** Base menu container with a fixed item array. */
class BasicMenu : public CClass {
public:
    virtual ~BasicMenu() {}
    virtual void setArrows(SlicedImage2 *left, SlicedImage2 *right, Sint32 spacing);
    virtual void activate() {}
    virtual void draw() {}
    virtual void update() {}
    virtual void processPress(Sint32 press) {}
    virtual void addItem(VMenuItem *item) {}
    Sint32 getHighlighted();
    void setHighlighted(Sint32 id);

    SlicedImage2 *LeftArrow;
    SlicedImage2 *RightArrow;
    Sint32 ArrowSpace;
    VMenuItem *Item[16];
    Sint32 HighestSlot;
    Sint32 Selected;
    Sint32 X;
    Sint32 Y;
    Sint32 W;
    Sint32 H;
};

/** Font and colour configuration shared by a menu's text items. */
class TextMenuProperties : public CClass {
public:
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
    TextMenuItem(Sint32 id, const char *text, TextMenuProperties &properties);
    ~TextMenuItem();
    void setXY(Sint32 x, Sint32 y);
    void draw();

    char Text[32];
    TextMenuProperties *TheProperties;
};

/** Unselectable title line. */
class TitleMenuItem : public TextMenuItem {
public:
    TitleMenuItem(Sint32 id, const char *text, TextMenuProperties &properties);
    void draw();
};

/** Item that cycles through several text options. */
class SelectMenuItem : public VMenuItem {
public:
    ~SelectMenuItem();
    void setXY(Sint32 x, Sint32 y);
    void draw();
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
    VerticalMenu2(Sint32 x, Sint32 y, Sint32 width, Sint32 height,
                  Sint32 justX, Sint32 justY, Sint32 spacing);
    ~VerticalMenu2();
    void activate();
    void draw();
    void update();
    void processPress(Sint32 press);
    void addItem(VMenuItem *item);

    Sint32 JustX;
    Sint32 JustY;
    Sint32 Spacing;
};

/** Scrolling menu layout. */
class ScrollingMenu2 : public BasicMenu {
public:
    ScrollingMenu2(Sint32 x, Sint32 y, Sint32 width, Sint32 height, Sint32 justX,
                   Sint32 slideAmount);
    ~ScrollingMenu2();
    void activate();
    void draw();
    void update();
    void processPress(Sint32 press);
    void addItem(VMenuItem *item);

    Sint32 JustX;
    Sint32 RY[16];
    Sint32 ArrowSlide;
    Sint32 Top;
    Sint32 Bottom;
};

/** Base wrapper that drives one menu from pad input. */
class MenuWrapper : public CClass {
public:
    virtual ~MenuWrapper() {}
    virtual void HandleInput() {}
    /** Report whether the menu accepted or cancelled input. */
    virtual bool TestComplete() {}
    virtual Sint32 GetHighlightedId();

    BasicMenu *Menu;
    Sint32 HighlightedId;
};

/** Complete text menu system. */
class TextMenuWrapper : public MenuWrapper {
public:
    /** Build a text menu from parallel label and identifier arrays. */
    TextMenuWrapper(char *const *strings, Sint32 *ids, Sint32 count,
                    char *fontName, bool useScrollingMenu);
    ~TextMenuWrapper();
    void HandleInput();
    bool TestComplete();

    TextMenuProperties Props;
    VMenuItem *ItemList[32];
    Sint32 NumItems;
};

#endif // MENU_INC_H
