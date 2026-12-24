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
    MenuItem(s32 id);
    ~MenuItem();
    virtual void setXY(s32 x, s32 y) {}
    virtual void draw() {}
    virtual void setHighlightState(bool highlight_state);
    virtual void setItemState(s32 state);
    virtual void processPress(s32 press);
    virtual void update();

    s32 ID;
    bool Selectable;
    bool Choosable;
    bool Highlighted;
    s32 InternalState;
    s32 W;
    s32 H;
    s32 X;
    s32 Y;
};

/** Menu item with horizontal justification. */
class VMenuItem : public MenuItem {
public:
    VMenuItem(s32 id);

    s32 JustX;
};

/** Base menu container with a fixed item array. */
class BasicMenu : public CClass {
public:
    virtual ~BasicMenu() {}
    virtual void setArrows(SlicedImage2 *left, SlicedImage2 *right, s32 spacing);
    virtual void activate() {}
    virtual void draw() {}
    virtual void update() {}
    virtual void processPress(s32 press) {}
    virtual void addItem(VMenuItem *item) {}
    s32 getHighlighted();
    void setHighlighted(s32 id);

    SlicedImage2 *LeftArrow;
    SlicedImage2 *RightArrow;
    s32 ArrowSpace;
    VMenuItem *Item[16];
    s32 HighestSlot;
    s32 Selected;
    s32 X;
    s32 Y;
    s32 W;
    s32 H;
};

/** Font and colour configuration shared by a menu's text items. */
class TextMenuProperties : public CClass {
public:
    TextMenuProperties();

    Font TheFont;
    s32 BigScale;
    s32 NormalScale;
    s32 SelectedR;
    s32 SelectedG;
    s32 SelectedB;
    s32 NormalR;
    s32 NormalG;
    s32 NormalB;
    s32 GrayR;
    s32 GrayG;
    s32 GrayB;
};

/** Text-based menu item. */
class TextMenuItem : public VMenuItem {
public:
    TextMenuItem(s32 id, const char *text, TextMenuProperties &properties);
    ~TextMenuItem();
    void setXY(s32 x, s32 y);
    void draw();

    char Text[32];
    TextMenuProperties *TheProperties;
};

/** Unselectable title line. */
class TitleMenuItem : public TextMenuItem {
public:
    TitleMenuItem(s32 id, const char *text, TextMenuProperties &properties);
    void draw();
};

/** Item that cycles through several text options. */
class SelectMenuItem : public VMenuItem {
public:
    ~SelectMenuItem();
    void setXY(s32 x, s32 y);
    void draw();
    void processPress(s32 press);

    bool AmHighlighted;
    char Option[6][32];
    s32 NumOptions;
    s32 Spacing;
    TextMenuProperties *TheProperties;
    s32 SmallW;
};

/** Vertical menu layout. */
class VerticalMenu2 : public BasicMenu {
public:
    VerticalMenu2(s32 x, s32 y, s32 width, s32 height,
                  s32 justX, s32 justY, s32 spacing);
    ~VerticalMenu2();
    void activate();
    void draw();
    void update();
    void processPress(s32 press);
    void addItem(VMenuItem *item);

    s32 JustX;
    s32 JustY;
    s32 Spacing;
};

/** Scrolling menu layout. */
class ScrollingMenu2 : public BasicMenu {
public:
    ScrollingMenu2(s32 x, s32 y, s32 width, s32 height, s32 justX,
                   s32 slideAmount);
    ~ScrollingMenu2();
    void activate();
    void draw();
    void update();
    void processPress(s32 press);
    void addItem(VMenuItem *item);

    s32 JustX;
    s32 RY[16];
    s32 ArrowSlide;
    s32 Top;
    s32 Bottom;
};

/** Base wrapper that drives one menu from pad input. */
class MenuWrapper : public CClass {
public:
    virtual ~MenuWrapper() {}
    virtual void HandleInput() {}
    /** Report whether the menu accepted or cancelled input. */
    virtual bool TestComplete() {}
    virtual s32 GetHighlightedId();

    BasicMenu *Menu;
    s32 HighlightedId;
};

/** Complete text menu system. */
class TextMenuWrapper : public MenuWrapper {
public:
    /** Build a text menu from parallel label and identifier arrays. */
    TextMenuWrapper(char *const *strings, s32 *ids, s32 count,
                    char *fontName, bool useScrollingMenu);
    ~TextMenuWrapper();
    void HandleInput();
    bool TestComplete();

    TextMenuProperties Props;
    VMenuItem *ItemList[32];
    s32 NumItems;
};

#endif // MENU_INC_H
