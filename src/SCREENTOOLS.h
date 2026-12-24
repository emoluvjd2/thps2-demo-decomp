// SCREENTOOLS.H -- Front-end screen elements: the base element, element
// lists, text and sprites.
#ifndef SCREENTOOLS_INC_H
#define SCREENTOOLS_INC_H

#include "TYPES.h"
#include "CCLASS.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"

/** Base drawable of the front-end screen hierarchy. */
struct ScreenElement : CClass {
    ScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~ScreenElement();
    /** Advance this element toward its home position. */
    virtual void update();
    /** Draw this element at the supplied parent offset. */
    virtual void draw(Sint32 x, Sint32 y) = 0;
    /** Return this element's drawable width. */
    virtual Sint32 width();
    /** Notify this element that its displayed content changed. */
    virtual void refresh();
    /** Return the current screen-space X coordinate. */
    Sint32 GetScreenX();
    /** Return the current screen-space Y coordinate. */
    Sint32 GetScreenY();
    /** Move the screen-space X coordinate directly to its home position. */
    void SnapToHomeX();

    Sint32 mHomeX;
    Sint32 mHomeY;
    Sint32 mDrawFirst;
    Sint32 mHide;
    Sint32 mDelay;
    bool mAtHome;
    Sint32 mScreenX;
    Sint32 mScreenY;
};

/** Text-bearing screen element. */
struct TextScreenElement : ScreenElement {
    TextScreenElement(char *text, Font *font,
                      Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~TextScreenElement();
    void draw(Sint32 x, Sint32 y);
    Sint32 width();
    /** Replace the owned display string with a copy of the supplied text. */
    void setString(char *text);

    char *mpString;
    Font *mpFont;
};

/** Sprite-bearing screen element. */
struct SpriteScreenElement : ScreenElement {
    SpriteScreenElement(char *fileName, Sint32 homeX, Sint32 homeY,
                        Sint32 screenX, Sint32 screenY, Sint32 justY, Sint32 justX);
    ~SpriteScreenElement();
    void draw(Sint32 x, Sint32 y);
    Sint32 width();

    Sprite2 *mSprite;
};

/** Fixed-capacity element list used by composite front-end screens. */
struct ScreenElementList : ScreenElement {
    ScreenElementList(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    ~ScreenElementList();
    void update();
    void draw(Sint32 x, Sint32 y);
    /** Add one element to the first unused list slot. */
    void addItem(ScreenElement *element);

    ScreenElement *mpItem[16];
    Sint32 mCount;
};

#endif // SCREENTOOLS_INC_H
