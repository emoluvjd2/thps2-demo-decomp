// SCREENTOOLS.H -- Front-end screen elements: the base element, element
// lists, text and sprites.
#ifndef SCREENTOOLS_INC_H
#define SCREENTOOLS_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"

/** Starting place of a ScreenElement that is at home from the start. */
enum { StartAtHome = -1 };

/** Base drawable of the front-end screen hierarchy. */
struct ScreenElement : CClass
{
    /** Create an element at a starting position with a home to move to. */
    ScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Destroy the element. */
    ~ScreenElement();
    /** Advance this element toward its home position. */
    virtual void update();
    /** Draw this element at the supplied parent offset. */
    virtual void draw(Sint32 x, Sint32 y) = 0;
    /** Return the width of the element, or -1 when it has none of its own. */
    virtual Sint32 width();
    /** Notify this element that its displayed content changed. */
    virtual void refresh();
    /**
     * Move the element with the pad and write its place; for the people who lay out the screens.
     * Its name and those of the next two functions are a best guess.
     */
    virtual void MoveWithPad(Font *pFont);
    /** Return the element after another one in the order of the lists. */
    virtual ScreenElement *NextElement(ScreenElement *pCurrent, bool *pFound);
    /** Return the element before another one in the order of the lists. */
    virtual ScreenElement *PreviousElement(ScreenElement *pCurrent, bool *pFound);
    /** Move the screen-space X coordinate directly to its home position. */
    void SnapToHomeX();
    /** Return the current screen-space X coordinate. */
    Sint32 GetScreenX();
    /** Return the current screen-space Y coordinate. */
    Sint32 GetScreenY();

    Sint32 mHomeX;
    Sint32 mHomeY;
    /** Draw it into the background of the first player's picture, behind the panel. */
    Sint32 mDrawFirst;
    Sint32 mHide;
    /** Frames until it appears and starts to move. */
    Sint32 mDelay;
    /** Whether it had arrived at the last update; not set before the first. */
    bool mAtHome;
    Sint32 mScreenX;
    Sint32 mScreenY;
};

/** Text-bearing screen element. */
struct TextScreenElement : ScreenElement
{
    /** Create an element with its own copy of the text. */
    TextScreenElement(char *pString, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Free the copy of the text. */
    ~TextScreenElement();
    /** Draw the text in the element's font. */
    void draw(Sint32 x, Sint32 y);
    /** Return the width of the text in the element's font. */
    Sint32 width();
    /** Replace the owned display string with a copy of the supplied text. */
    void setString(char *pString);

    char *mpString;
    Font *mpFont;
};

/** Sprite-bearing screen element. */
struct SpriteScreenElement : ScreenElement
{
    /** Create an element that shows a picture from a file. */
    SpriteScreenElement(char *pFileName, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sint32 justY, Sint32 justX);
    /** Delete the sprite. */
    ~SpriteScreenElement();
    /** Draw the sprite. */
    void draw(Sint32 x, Sint32 y);
    /** Return the width of the sprite on the screen. */
    Sint32 width();

    Sprite2 *mSprite;
};

/** Elements a list has room for. */
const Sint32 MAX_SCREEN_SLOTS = 16;

/** Fixed-capacity element list used by composite front-end screens. */
struct ScreenElementList : ScreenElement
{
    /** Create an empty list. */
    ScreenElementList(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the elements of the list. */
    ~ScreenElementList();
    /** Update every element, then move the list toward its home. */
    void update();
    /** Draw every element relative to the place of the list. */
    void draw(Sint32 x, Sint32 y);
    /** Add one element to the first unused list slot. */
    void addItem(ScreenElement *pScreenElement);
    /** Move the list with the pad and write its place; for the people who lay out the screens. */
    void MoveWithPad(Font *pFont);
    /** Return the element after another one in the order of the lists. */
    ScreenElement *NextElement(ScreenElement *pCurrent, bool *pFound);
    /** Return the element before another one in the order of the lists. */
    ScreenElement *PreviousElement(ScreenElement *pCurrent, bool *pFound);

    ScreenElement *mpItem[MAX_SCREEN_SLOTS];
    Sint32 mCount;
};

/**
 * A list that can print where its elements stand. Nothing makes one. Apart from
 * its destructor and the text that it prints, this class is a best guess.
 */
struct TestElementList : ScreenElementList
{
    /** Create an empty list. */
    TestElementList(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Delete the elements of the list. */
    ~TestElementList();
    /** Print the home X of every element. */
    void PrintHomes();
};

/** Moves the elements of a screen with the pad, to find good places for them. Its names are a best guess. */
class ScreenLayoutTool : public CClass
{
public:
    /** Start with the first element of a screen. */
    ScreenLayoutTool(ScreenElementList *pList);
    /** The tool owns nothing. */
    ~ScreenLayoutTool();
    /** Turn the tool on or off, choose an element and move it. */
    void update(Font *pFont);
    /** Choose the next element. */
    void Next();
    /** Choose the element before. */
    void Previous();

    /** Never used. */
    Sint32 mUnused;
    ScreenElement *mpCurrent;
    ScreenElementList *mpList;
    Sint32 mActive;
};

/** Draw a line over the screen. */
void DrawLine(Sint32 x0, Sint32 y0, Sint32 x1, Sint32 y1, Sint32 color);

#endif // SCREENTOOLS_INC_H
