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
    ScreenElement(s32 homeX, s32 homeY, s32 screenX, s32 screenY);
    ~ScreenElement();
    /** Advance this element toward its home position. */
    virtual void update();
    /** Draw this element at the supplied parent offset. */
    virtual void draw(s32 x, s32 y) = 0;
    /** Return this element's drawable width. */
    virtual s32 width();
    /** Notify this element that its displayed content changed. */
    virtual void refresh();
    /** Return the current screen-space X coordinate. */
    s32 GetScreenX();
    /** Return the current screen-space Y coordinate. */
    s32 GetScreenY();
    /** Move the screen-space X coordinate directly to its home position. */
    void SnapToHomeX();

    s32 mHomeX;
    s32 mHomeY;
    s32 mDrawFirst;
    s32 mHide;
    s32 mDelay;
    bool mAtHome;
    s32 mScreenX;
    s32 mScreenY;
};

/** Text-bearing screen element. */
struct TextScreenElement : ScreenElement {
    TextScreenElement(char *text, Font *font,
                      s32 homeX, s32 homeY, s32 screenX, s32 screenY);
    ~TextScreenElement();
    void draw(s32 x, s32 y);
    s32 width();
    /** Replace the owned display string with a copy of the supplied text. */
    void setString(char *text);

    char *mpString;
    Font *mpFont;
};

/** Sprite-bearing screen element. */
struct SpriteScreenElement : ScreenElement {
    SpriteScreenElement(char *fileName, s32 homeX, s32 homeY,
                        s32 screenX, s32 screenY, s32 justY, s32 justX);
    ~SpriteScreenElement();
    void draw(s32 x, s32 y);
    s32 width();

    Sprite2 *mSprite;
};

/** Fixed-capacity element list used by composite front-end screens. */
struct ScreenElementList : ScreenElement {
    ScreenElementList(s32 homeX, s32 homeY, s32 screenX, s32 screenY);
    ~ScreenElementList();
    void update();
    void draw(s32 x, s32 y);
    /** Add one element to the first unused list slot. */
    void addItem(ScreenElement *element);

    ScreenElement *mpItem[16];
    s32 mCount;
};

#endif // SCREENTOOLS_INC_H
