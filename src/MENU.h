// MENU.H -- menu items, menus and menu wrappers.
#ifndef MENU_INC_H
#define MENU_INC_H

#include "globals.h"
#include "FONTTOOLS.h"

struct SlicedImage2;

/** Base menu item. */
class MenuItem : public CClass {
public:
    MenuItem(int id);
    ~MenuItem();
    virtual void setXY(int x, int y) {}
    virtual void draw() {}
    virtual void setHighlightState(bool highlight_state);
    virtual void setItemState(int state);
    virtual void processPress(int press);
    virtual void update();

    int ID;
    bool Selectable;
    bool Choosable;
    bool Highlighted;
    int InternalState;
    int W;
    int H;
    int X;
    int Y;
};

/** Menu item with horizontal justification. */
class VMenuItem : public MenuItem {
public:
    VMenuItem(int id);

    int JustX;
};

/** Base menu container with a fixed item array. */
class BasicMenu : public CClass {
public:
    virtual ~BasicMenu() {}
    virtual void setArrows(SlicedImage2 *left, SlicedImage2 *right, int spacing);
    virtual void activate() {}
    virtual void draw() {}
    virtual void update() {}
    virtual void processPress(int press) {}
    virtual void addItem(VMenuItem *item) {}
    int getHighlighted();
    void setHighlighted(int id);

    SlicedImage2 *LeftArrow;
    SlicedImage2 *RightArrow;
    int ArrowSpace;
    VMenuItem *Item[16];
    int HighestSlot;
    int Selected;
    int X;
    int Y;
    int W;
    int H;
};

/** Font and colour configuration shared by a menu's text items. */
class TextMenuProperties : public CClass {
public:
    TextMenuProperties();

    Font TheFont;
    int BigScale;
    int NormalScale;
    int SelectedR;
    int SelectedG;
    int SelectedB;
    int NormalR;
    int NormalG;
    int NormalB;
    int GrayR;
    int GrayG;
    int GrayB;
};

/** Text-based menu item. */
class TextMenuItem : public VMenuItem {
public:
    TextMenuItem(int id, const char *text, TextMenuProperties &properties);
    ~TextMenuItem();
    void setXY(int x, int y);
    void draw();

    char Text[32];
    TextMenuProperties *TheProperties;
};

/** Unselectable title line. */
class TitleMenuItem : public TextMenuItem {
public:
    TitleMenuItem(int id, const char *text, TextMenuProperties &properties);
    void draw();
};

/** Item that cycles through several text options. */
class SelectMenuItem : public VMenuItem {
public:
    ~SelectMenuItem();
    void setXY(int x, int y);
    void draw();
    void processPress(int press);

    bool AmHighlighted;
    char Option[6][32];
    int NumOptions;
    int Spacing;
    TextMenuProperties *TheProperties;
    int SmallW;
};

/** Vertical menu layout. */
class VerticalMenu2 : public BasicMenu {
public:
    VerticalMenu2(int x, int y, int width, int height,
                  int justX, int justY, int spacing);
    ~VerticalMenu2();
    void activate();
    void draw();
    void update();
    void processPress(int press);
    void addItem(VMenuItem *item);

    int JustX;
    int JustY;
    int Spacing;
};

/** Scrolling menu layout. */
class ScrollingMenu2 : public BasicMenu {
public:
    ScrollingMenu2(int x, int y, int width, int height, int justX,
                   int slideAmount);
    ~ScrollingMenu2();
    void activate();
    void draw();
    void update();
    void processPress(int press);
    void addItem(VMenuItem *item);

    int JustX;
    int RY[16];
    int ArrowSlide;
    int Top;
    int Bottom;
};

/** Base wrapper that drives one menu from pad input. */
class MenuWrapper : public CClass {
public:
    virtual ~MenuWrapper() {}
    virtual void HandleInput() {}
    /** Report whether the menu accepted or cancelled input. */
    virtual bool TestComplete() {}
    virtual int GetHighlightedId();

    BasicMenu *Menu;
    int HighlightedId;
};

/** Complete text menu system. */
class TextMenuWrapper : public MenuWrapper {
public:
    /** Build a text menu from parallel label and identifier arrays. */
    TextMenuWrapper(char *const *strings, int *ids, int count,
                    char *fontName, bool useScrollingMenu);
    ~TextMenuWrapper();
    void HandleInput();
    bool TestComplete();

    TextMenuProperties Props;
    VMenuItem *ItemList[32];
    int NumItems;
};

#endif // MENU_INC_H
