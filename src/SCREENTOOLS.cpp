// SCREENTOOLS.cpp -- Front-end screen elements: the base element, element
// lists, text and sprites.
// Object: SCREENTOOLS.CPP, text 0x8008A4D4-0x8008AC80

#include "SCREENTOOLS.h"
#include "FONTTOOLS.h"
#include "globals.h"

#include "IMAGE.h"

#include "MEM.h"
#include <STRINGS.H>

// Functions

/**
 * Create an element with its home and starting screen positions, visible and with no delay.
 *
 * Address:   0x8008A4D4
 * ScreenElement::ScreenElement(int, int, int, int)
 *
 * @param homeX  Screen X the element moves towards and rests at.
 * @param homeY  Screen Y the element moves towards and rests at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 */
ScreenElement::ScreenElement(int homeX, int homeY, int screenX, int screenY) {
    mHomeX = homeX;
    mHomeY = homeY;
    if (screenX == -1) {
        mScreenX = homeX;
    } else {
        mScreenX = screenX;
    }
    if (screenY == -1) {
        mScreenY = mHomeY;
    } else {
        mScreenY = screenY;
    }
    mDrawFirst = 0;
    mHide = 0;
    mDelay = 0;
}

/**
 * Destroy a screen element; the base element has nothing to release.
 *
 * Address:   0x8008A530
 * ScreenElement::~ScreenElement()
 */
ScreenElement::~ScreenElement() {
}

/**
 * Report the width of an element that does not measure itself.
 *
 * Address:   0x8008A560
 * ScreenElement::width(void)
 *
 * @return Always -1.
 */
int ScreenElement::width() {
    return -1;
}

/**
 * Move the element's screen position towards its home position.
 *
 * While mDelay is positive it only counts down. Otherwise each coordinate
 * moves a quarter of its remaining distance (half when the quarter is zero)
 * and snaps home once within one pixel; mAtHome records whether both are home.
 *
 * Address:   0x8008A568
 * ScreenElement::update(void)
 */
void ScreenElement::update() {
    int v = mDelay;
    if (v > 0) {
        mDelay = v - 1;
    } else {
        // Interpolate X
        int homeX = mHomeX;
        int screenX = mScreenX;
        int distX = homeX - screenX;
        if ((unsigned int)(distX + 1) < 3) {
            mScreenX = homeX;
        } else {
            int add = distX >> 2;
            if (add == 0) {
                add = distX >> 1;
            }
            mScreenX = screenX + add;
        }

        // Interpolate Y
        int homeY = mHomeY;
        int screenY = mScreenY;
        int distY = homeY - screenY;
        if ((unsigned int)(distY + 1) < 3) {
            mScreenY = homeY;
        } else {
            int add = distY >> 2;
            if (add == 0) {
                add = distY >> 1;
            }
            mScreenY = screenY + add;
        }

        // Check if arrived
        if (mScreenY != mHomeY) {
            goto not_at_home;
        }
        if (mScreenX != mHomeX) {
            goto not_at_home;
        }
        mAtHome = true;
        return;
not_at_home:
        mAtHome = false;
    }
}

/**
 * Content-changed notification; the base element does nothing.
 *
 * Address:   0x8008A630
 * ScreenElement::refresh(void)
 */
void ScreenElement::refresh() {
}

/**
 * Move the element straight to its home X, leaving its Y alone.
 *
 * Address:   0x8008A638
 * ScreenElement::SnapToHomeX(void)
 */
void ScreenElement::SnapToHomeX() {
    mScreenX = mHomeX;
}

/**
 * Return the element's current screen X coordinate.
 *
 * Address:   0x8008A644
 * ScreenElement::GetScreenX(void)
 *
 * @return Screen X the element is drawn at, before any parent offset.
 */
int ScreenElement::GetScreenX() {
    return mScreenX;
}

/**
 * Return the element's current screen Y coordinate.
 *
 * Address:   0x8008A650
 * ScreenElement::GetScreenY(void)
 *
 * @return Screen Y the element is drawn at, before any parent offset.
 */
int ScreenElement::GetScreenY() {
    return mScreenY;
}

/**
 * Create an empty list with room for sixteen elements.
 *
 * Address:   0x8008A65C
 * ScreenElementList::ScreenElementList(int, int, int, int)
 *
 * @param homeX  Screen X the list moves towards and rests at.
 * @param homeY  Screen Y the list moves towards and rests at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 */
ScreenElementList::ScreenElementList(
    int homeX, int homeY, int screenX, int screenY)
    : ScreenElement(homeX, homeY, screenX, screenY) {
    int i = 0;
    ScreenElement **ptr = mpItem;
    do {
        *ptr = 0;
        i++;
        ptr++;
    } while (i < 16);
    mCount = 0;
}

/**
 * Delete every element the list holds.
 *
 * Address:   0x8008A6B8
 * ScreenElementList::~ScreenElementList()
 */
ScreenElementList::~ScreenElementList() {
    int i = 0;
    ScreenElement **ptr = mpItem;
    do {
        ScreenElement *item = *ptr;
        delete item;
        i++;
        ptr++;
    } while (i < 16);
}

/**
 * Store an element in the first empty slot; nothing is stored when all sixteen are used.
 *
 * Address:   0x8008A760
 * ScreenElementList::addItem(ScreenElement *)
 *
 * @param pScreenElement  Element to add; the list deletes it when destroyed.
 */
void ScreenElementList::addItem(ScreenElement *pScreenElement) {
    int i = 0;
    ScreenElement **ptr = mpItem;
    do {
        if (*ptr == 0) {
            *ptr = pScreenElement;
            mCount = mCount + 1;
            return;
        }
        i++;
        ptr++;
    } while (i < 16);
}

/**
 * Update every element in the list, then move the list itself towards home.
 *
 * Address:   0x8008A7A4
 * ScreenElementList::update(void)
 */
void ScreenElementList::update() {
    int count = mCount;
    if (count > 0) {
        int i = 0;
        ScreenElement **ptr = mpItem;
        do {
            ScreenElement *item = *ptr;
            item->update();
            ptr++;
            count = mCount;
            i++;
        } while (i < count);
    }
    ScreenElement::update();
}

/**
 * Draw every element relative to the list's screen position, unless the list is hidden.
 *
 * Address:   0x8008A824
 * ScreenElementList::draw(int, int)
 *
 * @param x  X offset added to the list's screen position.
 * @param y  Y offset added to the list's screen position.
 */
void ScreenElementList::draw(int x, int y) {
    if (mHide != 0) return;
    int count = mCount;
    if (count <= 0) return;
    int i = 0;
    ScreenElement **ptr = mpItem;
    do {
        ScreenElement *item = *ptr;
        ptr++;
        int sx = mScreenX + x;
        int sy = mScreenY + y;
        item->draw(sx, sy);
        count = mCount;
        i++;
    } while (i < count);
}

/**
 * Create a text element that keeps its own copy of the string.
 *
 * Address:   0x8008A8CC
 * TextScreenElement::TextScreenElement(char *, Font *, int, int, int, int)
 *
 * @param pString  Text to display (copied into a fresh allocation).
 * @param pFont  Font the text is drawn and measured with.
 * @param homeX  Screen X the element moves towards and rests at.
 * @param homeY  Screen Y the element moves towards and rests at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 */
TextScreenElement::TextScreenElement(
    char *pString, Font *pFont, int homeX, int homeY,
    int screenX, int screenY)
    : ScreenElement(homeX, homeY, screenX, screenY) {
    int len = strlen(pString);
    char *buf = (char *)Mem_New(len + 1, 0, 1);
    mpString = buf;
    strcpy(buf, pString);
    mpFont = pFont;
}

/**
 * Free the element's copy of its text.
 *
 * Address:   0x8008A958
 * TextScreenElement::~TextScreenElement()
 */
TextScreenElement::~TextScreenElement() {
    Mem_Delete(mpString);
}

/**
 * Replace the displayed text, freeing the old copy.
 *
 * Address:   0x8008A9B8
 * TextScreenElement::setString(char *)
 *
 * @param pString  Replacement text (copied into a fresh allocation).
 */
void TextScreenElement::setString(char *pString) {
    Mem_Delete(mpString);
    int len = strlen(pString);
    char *buf = (char *)Mem_New(len + 1, 0, 1);
    mpString = buf;
    strcpy(buf, pString);
}

/**
 * Draw the text in the element's font, unless the element is still delayed or hidden.
 *
 * Address:   0x8008AA14
 * TextScreenElement::draw(int, int)
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void TextScreenElement::draw(int x, int y) {
    if (mDelay > 0) return;
    if (mHide != 0) return;
    Font *font = mpFont;
    font->draw(mScreenX + x, mScreenY + y, mpString, mDrawFirst);
}

/**
 * Measure the element's text in its font.
 *
 * Address:   0x8008AA84
 * TextScreenElement::width(void)
 *
 * @return Rendered width of the string in the element's font.
 */
int TextScreenElement::width() {
    return mpFont->width(mpString);
}

/**
 * Create a sprite element, loading its sprite in 64-pixel slices and setting
 * its justification.
 *
 * Address:   0x8008AAB0
 * SpriteScreenElement::SpriteScreenElement(char *, int, int, int, int, int, int)
 *
 * @param pFileName  Sprite image file name.
 * @param homeX  Screen X the element moves towards and rests at.
 * @param homeY  Screen Y the element moves towards and rests at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 * @param justY  Vertical justification for the sprite image.
 * @param justX  Horizontal justification for the sprite image.
 */
SpriteScreenElement::SpriteScreenElement(
    char *pFileName, int homeX, int homeY,
    int screenX, int screenY, int justY, int justX)
    : ScreenElement(homeX, homeY, screenX, screenY) {
    Sprite2 *sprite = new Sprite2(pFileName, 1, 64, 64);
    mSprite = sprite;
    mSprite->JustY = justY;
    mSprite->JustX = justX;
}

/**
 * Delete the element's sprite.
 *
 * Address:   0x8008AB48
 * SpriteScreenElement::~SpriteScreenElement()
 */
SpriteScreenElement::~SpriteScreenElement() {
    delete mSprite;
}

/**
 * Draw the sprite, unless the element is still delayed or hidden.
 *
 * Address:   0x8008ABC0
 * SpriteScreenElement::draw(int, int)
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void SpriteScreenElement::draw(int x, int y) {
    if (mDelay > 0) return;
    if (mHide != 0) return;
    Sprite2 *sprite = mSprite;
    int sx = mScreenX + x;
    int sy = mScreenY + y;
    int scale = mDrawFirst;
    sprite->draw(sx, sy, scale);
}

/**
 * Return the on-screen width of the element's sprite.
 *
 * Address:   0x8008AC2C
 * SpriteScreenElement::width(void)
 *
 * @return Sprite width in screen pixels.
 */
int SpriteScreenElement::width() {
    return mSprite->screenWidth();
}
