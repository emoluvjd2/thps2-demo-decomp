// SCREENTOOLS.H -- Front-end screen elements: the base element, element
// lists, text and sprites.
#ifndef SCREENTOOLS_INC_H
#define SCREENTOOLS_INC_H

#include "globals.h"
#include "FONTTOOLS.h"
#include "FRONTPRE.h"

struct Sprite2;

/** Base drawable of the front-end screen hierarchy. */
struct ScreenElement : CClass {
    ScreenElement(int homeX, int homeY, int screenX, int screenY);
    ~ScreenElement();
    /** Advance this element toward its home position. */
    virtual void update();
    /** Draw this element at the supplied parent offset. */
    virtual void draw(int x, int y) = 0;
    /** Return this element's drawable width. */
    virtual int width();
    /** Notify this element that its displayed content changed. */
    virtual void refresh();
    /** Return the current screen-space X coordinate. */
    int GetScreenX();
    /** Return the current screen-space Y coordinate. */
    int GetScreenY();
    /** Move the screen-space X coordinate directly to its home position. */
    void SnapToHomeX();

    int mHomeX;
    int mHomeY;
    int mDrawFirst;
    int mHide;
    int mDelay;
    bool mAtHome;
    int mScreenX;
    int mScreenY;
};

/** Text-bearing screen element. */
struct TextScreenElement : ScreenElement {
    TextScreenElement(char *text, Font *font,
                      int homeX, int homeY, int screenX, int screenY);
    ~TextScreenElement();
    void draw(int x, int y);
    int width();
    /** Replace the owned display string with a copy of the supplied text. */
    void setString(char *text);

    char *mpString;
    Font *mpFont;
};

/** Sprite-bearing screen element. */
struct SpriteScreenElement : ScreenElement {
    SpriteScreenElement(char *fileName, int homeX, int homeY,
                        int screenX, int screenY, int justY, int justX);
    ~SpriteScreenElement();
    void draw(int x, int y);
    int width();

    Sprite2 *mSprite;
};

/** Fixed-capacity element list used by composite front-end screens. */
struct ScreenElementList : ScreenElement {
    ScreenElementList(int homeX, int homeY, int screenX, int screenY);
    ~ScreenElementList();
    void update();
    void draw(int x, int y);
    /** Add one element to the first unused list slot. */
    void addItem(ScreenElement *element);

    ScreenElement *mpItem[16];
    int mCount;
};

#endif // SCREENTOOLS_INC_H
