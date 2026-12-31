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
    /** Move the screen-space X coordinate directly to its home position. */
    virtual void SnapToHomeX();
    /** Move the screen-space Y coordinate directly to its home position. */
    virtual void SnapToHomeY();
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
    SpriteScreenElement(char *pFileName, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sint32 justX, Sint32 justY);
    /** Delete the sprite. */
    ~SpriteScreenElement();
    /** Draw the sprite. */
    void draw(Sint32 x, Sint32 y);
    /** Return the width of the sprite on the screen. */
    Sint32 width();

    Sprite2 *mSprite;
};

/** Elements a list has room for. */
const Sint32 MAX_SCREEN_SLOTS = 32;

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
    /** Move the list and its elements to their home columns at once. */
    void SnapToHomeX();
    /** Move the list and its elements to their home heights at once. */
    void SnapToHomeY();

    ScreenElement *mpItem[MAX_SCREEN_SLOTS];
    Sint32 mCount;
};

/** Draw a line over the screen. */
void DrawLine(Sint32 x0, Sint32 y0, Sint32 x1, Sint32 y1, Sint32 color);

#endif // SCREENTOOLS_INC_H
