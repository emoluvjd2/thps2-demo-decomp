// MENU.h -- menu items, menus and menu wrappers.
#ifndef MENU_INC_H
#define MENU_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "PROMPTSCREENELEMENT.h"

/** Directions a menu understands. */
enum EMenuPress { PressNone = -1, PressLeft = 0, PressRight = 1, PressUp = 2, PressDown = 3 };

/** Number of items a menu has room for. */
const Sint32 MaxMenuItems = 96;

/** Result of a menu when no item is highlighted, or when it was canceled. */
enum { NoMenuItem = -1 };

/** Identifier of the title of a menu. A TextMenuWrapper leaves half a line free below it. */
enum { MenuTitleId = -1 };

/** Vertical blanks from one flash of the arrows around a chosen line to the next. */
enum { ArrowBlinkPeriod = 60 };

/** Frames from one blink of the arrows beside the equipment, and beside a level, to the next. */
enum { ArrowBlinkTime = 40 };

/** Read a direction from one pad, or from both for BothPads. */
Sint32 Menu_GetPress(Sint32 pad);
/** Read a direction from the first pad, or from the second when it has none. */
Sint32 Menu_GetAnyPress(void);

/** Base menu item. */
class MenuItem : public CClass
{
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
    /** Handle a press that is not for the menu; does nothing here. */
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
    /** Frames until a newly highlighted item has shrunk to its normal size. */
    Sint32 PulseCounter;
    /** Shrink back while PulseCounter runs out, instead of staying large. */
    bool UsePulse;
};

/** Menu item with horizontal justification. */
class VMenuItem : public MenuItem
{
public:
    /** Build an item that can be added to a menu. */
    VMenuItem(Sint32 id);

    Sint32 JustX;
};

/** Base menu container with a fixed item array. */
class BasicMenu : public CClass
{
public:
    /** Destroy the menu; its items stay. */
    virtual ~BasicMenu() {}
    /** Set the arrows beside the selected item. */
    virtual void setArrows(SlicedImage2 *left, SlicedImage2 *right, Sint32 spacing);
    /** Lay out the items and highlight the selected one; each kind of menu has its own way. */
    virtual void activate() {}
    /** Darken the screen behind the menu if it is shaded. */
    virtual void draw();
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
    /** Highlight the first item that can be selected. */
    void resetMenu();

    /** Darken the screen behind the menu. */
    bool Shaded;
    SlicedImage2 *LeftArrow;
    SlicedImage2 *RightArrow;
    Sint32 ArrowSpace;
    VMenuItem *Item[MaxMenuItems];
    /** Slot for the next item, which is the number of items so far. */
    Sint32 HighestSlot;
    Sint32 Selected;
    Sint32 X;
    Sint32 Y;
    Sint32 W;
    Sint32 H;
    /** Given to every item as its own UsePulse. */
    bool UsePulse;
};

/** Font and color configuration shared by a menu's text items. */
class TextMenuProperties : public CClass
{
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
class TextMenuItem : public VMenuItem
{
public:
    /** Build an item with a label. */
    TextMenuItem(Sint32 id, const char *text, TextMenuProperties &properties);
    /** Destroy the item. */
    ~TextMenuItem();
    /** Set the top left corner of the item. */
    void setXY(Sint32 x, Sint32 y);
    /** Draw the label in the color of its state. */
    void draw();
    /** Change the label and measure it. */
    virtual void setText(const char *text);

    char Text[32];
    TextMenuProperties *TheProperties;
};

/** Text item with up to four strings in columns; arrows blink at the second. */
class ColumnTextMenuItem : public TextMenuItem
{
public:
    /** Build an item with several columns, all empty but the first. */
    ColumnTextMenuItem(Sint32 id, const char *text, TextMenuProperties &properties, Sint32 numColumns, Sprite2 *pLeftArrow, Sprite2 *pRightArrow);
    /** Destroy the item. */
    ~ColumnTextMenuItem();
    /** Draw the columns, and the arrows while the item is highlighted. */
    void draw();
    /** Set the text, the place and the styling of one column. */
    virtual void setText(const char *text, Sint32 column, Sint32 columnOffset, TextMenuProperties *pProperties);

    char mpText[4][32];
    Sint32 mOffsetX[4];
    Sint32 mNumColumns;
    TextMenuProperties *mpProperties[4];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
};

/** Text item with a number that left and right change. */
class NumberMenuItem : public ColumnTextMenuItem
{
public:
    /** Make the item with its first value, its limits and the arrows beside it. */
    NumberMenuItem(Sint32 id, const char *text, Sint32 value, Sint32 minimum, Sint32 maximum, Sint32 x, TextMenuProperties &properties, TextMenuProperties *valueProperties,
                   Sprite2 *leftArrow, Sprite2 *rightArrow);
    /** Destroy the item. */
    ~NumberMenuItem();
    /** Change the number on left and right. */
    void processPress(Sint32 press);
    /** Go on changing the number while left or right is held down. The name is a best guess. */
    void updateRepeat();
    /** Return the number. */
    Sint32 getValue();

    /** Frames that a direction is held before the number changes again, and from then on. */
    enum { FirstRepeatDelay = 15, RepeatDelay = 3 };

    Sint32 mVal;
    Sint32 mMinVal;
    Sint32 mMaxVal;
    /** Frames until a direction held down changes the number again. */
    Sint32 mLeftRepeat;
    Sint32 mRightRepeat;
};

/** Bar of lights that shows how many are on, those added last flashing, and the rest dimmed. */
class LightBar : public CClass
{
public:
    /** Build a bar with some of its lights on. */
    LightBar(Sint32 id, Sprite2 *pDotsSprite, Sint32 value, Sint32 max_value);
    /** Draw the bar; the lights added last blink. */
    void draw(Sint32 x, Sint32 y);
    /** Set how many lights stay on, and how many are on. */
    void setValues(Sint32 min_value, Sint32 value);

    /** Lights that are on, those of them that stay on, and all lights of the bar. */
    Sint32 mVal;
    Sint32 mMinVal;
    Sint32 mMaxVal;
    Sprite2 *mpDots;
    /** Counts down from PIP_FLASH_TIME, over and over. */
    Sint32 mFlash;
};

/** Item for one skill, with its points on a bar of lights. */
class StatsMenuItem : public LightBar, public TextMenuItem
{
public:
    /** Build the item for one skill. */
    StatsMenuItem(Sint32 id, const char *text, TextMenuProperties &properties, Sprite2 *pDotsSprite, Sint32 value, Sprite2 *pLeftArrow, Sprite2 *pRightArrow);
    /** Destroy the item with its bar and its text. */
    ~StatsMenuItem();
    /** Allocate zeroed storage for an item. */
    static void *operator new(Uint32 size) throw();
    /** Release an item's storage. */
    static void operator delete(void *storage);
    /** Draw the skill's name, its bar and the arrows. */
    void draw();
    /** Sell a point on a left press and buy one on a right press. */
    void processPress(Sint32 press);
    /** Show a new number of points. The name is a best guess. */
    void setValue(Sint32 value);

    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
};

/** Unselectable title line. */
class TitleMenuItem : public TextMenuItem
{
public:
    /** Build a title, with half a line free under it if asked for. */
    TitleMenuItem(Sint32 id, const char *text, TextMenuProperties &properties, bool spaceBelow);
    /** Draw the title in the selected color. */
    void draw();

    /** Height of the text alone. */
    Sint32 TextH;
};

/** Item with a label and several texts on one line, one of which is chosen. */
class SelectMenuItem : public VMenuItem
{
public:
    /** Make the item with copies of its label and texts, and the one chosen first. */
    SelectMenuItem(Sint32 id, TextMenuProperties &properties, const char **option, Sint32 num_options, Sint32 first);
    /** Destroy the item. */
    ~SelectMenuItem();
    /** Move the item. */
    void setXY(Sint32 x, Sint32 y);
    /** Draw the texts, the chosen one lit. */
    void draw();
    /** Choose the text before or after on left and right. */
    void processPress(Sint32 press);

    bool AmHighlighted;
    char Option[6][32];
    Sint32 NumOptions;
    Sint32 Spacing;
    TextMenuProperties *TheProperties;
    /** Nothing uses this one. */
    Sint32 SmallW;

    /** Choices in InternalState of an item whose texts are its label, "On" and "Off". */
    enum { ChoiceOn = 1, ChoiceOff = 2 };
};

/** Vertical menu layout. */
class VerticalMenu2 : public BasicMenu
{
public:
    /** Build an empty menu in a rectangle. */
    VerticalMenu2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 just_x, Sint32 just_y, Sint32 spacing, bool doPulseEffect = false);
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
class ScrollingMenu2 : public BasicMenu
{
public:
    /** Build an empty menu in a rectangle. */
    ScrollingMenu2(Sint32 x, Sint32 y, Sint32 w, Sint32 h, Sint32 just_x, Sint32 slide_amount, Sint32 spacing = 0, bool doPulseEffect = false);
    /** Destroy the menu; its items stay. */
    ~ScrollingMenu2();
    /** Lay out the items and highlight the selected one. */
    void activate();
    /** Draw the arrows and the items that show. */
    void draw();
    /** Scroll toward the selected item and update every item. */
    void update();
    /** Pass left and right to the selected item; up and down move the highlight. */
    void processPress(Sint32 press);
    /** Add an item at the end. */
    void addItem(VMenuItem *item);

    Sint32 JustX;
    /** Draw a line under every item. */
    bool DrawLines;
    Sint32 RY[MaxMenuItems];
    /** Pixels that the view scrolls in a frame. */
    Sint32 ArrowSlide;
    Sint32 Top;
    Sint32 Bottom;
    Sint32 Spacing;
    /** True once the menu has been fitted to its items. */
    bool Fitted;
};

/** Menu of items in rows and columns. */
class GridMenu : public CClass
{
public:
    /** Build an empty grid centered on a point. */
    GridMenu(Sint32 x, Sint32 y, Sint32 numColumns, Sint32 numRows, Sint32 spacingX, Sint32 spacingY, bool doPulseEffect);
    /** Release the list of items; the items stay. */
    ~GridMenu();
    /** Lay out the items and highlight the selected one. */
    void activate();
    /** Draw every item and darken the screen behind them. */
    void draw();
    /** Move the highlight by one item, around the edges. */
    void processPress(Sint32 press);
    /** Put an item in the next free place, row by row. */
    void addItem(VMenuItem *item);
    /** Return the identifier of the highlighted item, or NoMenuItem. */
    Sint32 getHighlighted();
    /** Highlight the item with an identifier. */
    void setHighlighted(Sint32 id);

    Sint32 mNumColumns;
    Sint32 mNumRows;
    VMenuItem **pItem;
    Sint32 SelectedX;
    Sint32 SelectedY;
    /** Slot for the next item, which is the number of items so far. */
    Sint32 HighestSlot;
    Sint32 X;
    Sint32 Y;
    Sint32 SpacingX;
    Sint32 SpacingY;
    Sint32 JustX;
    Sint32 JustY;
    bool UsePulse;
};

/** What a press did in a name control. */
enum ENameResult { NAME_EDITING = 0, NAME_ENTERED = 1, NAME_CANCELED = 2 };

/** Identifiers of the keys that are no character. */
enum ENameKey { NAMECONTROL_END_ID = -1, NAMECONTROL_DEL_ID = -2, NAMECONTROL_SPACE_ID = -3 };

/** Keys that a NameControl has room for. */
enum { NAMECONTROL_MAXALPHABET = 64 };

/** On-screen keyboard for entering a name. */
class NameControl : public CClass
{
public:
    /** Build the keyboard with the keys asked for. */
    NameControl(Font *font, Sint32 maxLength, Sint32 x, Sint32 y, Sint32 gridX, Sint32 gridY, Sint32 minLength, bool space, bool digits);
    /** Release the keys and their styling. */
    ~NameControl();
    /** Return the name as entered so far. */
    char *GetName();
    /** Start from a name, with the end key highlighted. */
    void SetDefaultName(const char *pName);
    /** Set the line of text shown with the name. */
    void SetHelpText(const char *pText, Sint32 x, Sint32 y);
    /** Draw the name and the keys. */
    void draw();
    /** Move over the keys or use one; returns an ENameResult. */
    Sint32 processPress(Sint32 press);

    char mNameSelected[32];
    Sint32 mCursorPos;
    Sint32 mNamePosX;
    Sint32 mNamePosY;
    /** Letters a name can have, plus one. */
    Sint32 mNumChars;
    GridMenu *mpGridMenu;
    TextMenuItem *mpAlphabetItem[NAMECONTROL_MAXALPHABET];
    TextMenuProperties *mProps;
    Font *mpFont;
    Sint32 MinLength;
    char mHelpText[32];
    Sint32 mHelpPosX;
    Sint32 mHelpPosY;
    Sint32 BlinkTime;
};

/** Base wrapper that drives one menu from pad input. */
class MenuWrapper : public CClass
{
public:
    /** Destroy the wrapper; one with a menu deletes it itself. */
    virtual ~MenuWrapper() {}
    /** Read the pad and move the menu; does nothing here. */
    virtual void HandleInput() {}
    /** Report whether the menu accepted or canceled input; returns nothing here. */
    virtual bool TestComplete() {}
    /** Return the identifier that TestComplete recorded. */
    virtual Sint32 GetHighlightedId();

    BasicMenu *Menu;
    Sint32 HighlightedId;
    /** Pad that drives the menu. */
    Uint8 PadNumber;
};

/** Complete text menu system. */
class TextMenuWrapper : public MenuWrapper
{
public:
    /** Build a text menu from parallel label and identifier arrays. */
    TextMenuWrapper(char *const *string_list, Sint32 *id_list, Sint32 num_items, char *font_name, bool use_scrolling_menu);
    /** Destroy the items and the menu. */
    ~TextMenuWrapper();
    /** Read the pad, move the menu and update it. */
    void HandleInput();
    /** Test for Start, X or Triangle, and record the choice. */
    bool TestComplete();

    TextMenuProperties Props;
    VMenuItem *ItemList[64];
    Sint32 NumItems;
};

#endif // MENU_INC_H
