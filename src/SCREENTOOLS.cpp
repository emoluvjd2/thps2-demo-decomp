// SCREENTOOLS.cpp -- Front-end screen elements: the base element, element
// lists, text and sprites.

#include "TYPES.h"
#include "SCREENTOOLS.h"
#include "FONTTOOLS.h"

#include "IMAGE.h"

#include "MEM.h"
#include <STRINGS.H>

// Functions

/**
 * Create an element with its home and starting screen positions, visible and with no delay.
 *
 * @param homeX  Screen X the element moves towards and rests at.
 * @param homeY  Screen Y the element moves towards and rests at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 */
ScreenElement::ScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) {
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
 */
ScreenElement::~ScreenElement() {
}

/**
 * Report the width of an element that does not measure itself.
 *
 * @return Always -1.
 */
Sint32 ScreenElement::width() {
    return -1;
}

/**
 * Move the element's screen position towards its home position.
 *
 * While mDelay is positive it only counts down. Otherwise each coordinate
 * moves a quarter of its remaining distance (half when the quarter is zero)
 * and snaps home once within one pixel; mAtHome records whether both are home.
 */
void ScreenElement::update() {
    if (mDelay > 0) {
        mDelay--;
    } else {
        // Interpolate X
        Sint32 distX = mHomeX - mScreenX;
        if (distX >= -1 && distX <= 1) {
            mScreenX = mHomeX;
        } else {
            Sint32 add = distX >> 2;
            if (add == 0) {
                add = distX >> 1;
            }
            mScreenX += add;
        }

        // Interpolate Y
        Sint32 distY = mHomeY - mScreenY;
        if (distY >= -1 && distY <= 1) {
            mScreenY = mHomeY;
        } else {
            Sint32 add = distY >> 2;
            if (add == 0) {
                add = distY >> 1;
            }
            mScreenY += add;
        }

        // Check if arrived
        if (mScreenY == mHomeY && mScreenX == mHomeX) {
            mAtHome = true;
        } else {
            mAtHome = false;
        }
    }
}

/**
 * Content-changed notification; the base element does nothing.
 */
void ScreenElement::refresh() {
}

/**
 * Move the element straight to its home X, leaving its Y alone.
 */
void ScreenElement::SnapToHomeX() {
    mScreenX = mHomeX;
}

/**
 * Return the element's current screen X coordinate.
 *
 * @return Screen X the element is drawn at, before any parent offset.
 */
Sint32 ScreenElement::GetScreenX() {
    return mScreenX;
}

/**
 * Return the element's current screen Y coordinate.
 *
 * @return Screen Y the element is drawn at, before any parent offset.
 */
Sint32 ScreenElement::GetScreenY() {
    return mScreenY;
}

/**
 * Create an empty list with room for sixteen elements.
 *
 * @param homeX  Screen X the list moves towards and rests at.
 * @param homeY  Screen Y the list moves towards and rests at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 */
ScreenElementList::ScreenElementList(
    Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElement(homeX, homeY, screenX, screenY) {
    Sint32 i = 0;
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
 */
ScreenElementList::~ScreenElementList() {
    Sint32 i = 0;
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
 * @param pScreenElement  Element to add; the list deletes it when destroyed.
 */
void ScreenElementList::addItem(ScreenElement *pScreenElement) {
    Sint32 i = 0;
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
 */
void ScreenElementList::update() {
    Sint32 count = mCount;
    if (count > 0) {
        Sint32 i = 0;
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
 * @param x  X offset added to the list's screen position.
 * @param y  Y offset added to the list's screen position.
 */
void ScreenElementList::draw(Sint32 x, Sint32 y) {
    if (mHide != 0) return;
    Sint32 count = mCount;
    if (count <= 0) return;
    Sint32 i = 0;
    ScreenElement **ptr = mpItem;
    do {
        ScreenElement *item = *ptr;
        ptr++;
        Sint32 sx = mScreenX + x;
        Sint32 sy = mScreenY + y;
        item->draw(sx, sy);
        count = mCount;
        i++;
    } while (i < count);
}

/**
 * Create a text element that keeps its own copy of the string.
 *
 * @param pString  Text to display (copied into a fresh allocation).
 * @param pFont  Font the text is drawn and measured with.
 * @param homeX  Screen X the element moves towards and rests at.
 * @param homeY  Screen Y the element moves towards and rests at.
 * @param screenX  Starting screen X, or -1 to start at home.
 * @param screenY  Starting screen Y, or -1 to start at home.
 */
TextScreenElement::TextScreenElement(
    char *pString, Font *pFont, Sint32 homeX, Sint32 homeY,
    Sint32 screenX, Sint32 screenY)
    : ScreenElement(homeX, homeY, screenX, screenY) {
    Sint32 len = strlen(pString);
    char *buf = (char *)Mem_New(len + 1, 0, 1);
    mpString = buf;
    strcpy(buf, pString);
    mpFont = pFont;
}

/**
 * Free the element's copy of its text.
 */
TextScreenElement::~TextScreenElement() {
    Mem_Delete(mpString);
}

/**
 * Replace the displayed text, freeing the old copy.
 *
 * @param pString  Replacement text (copied into a fresh allocation).
 */
void TextScreenElement::setString(char *pString) {
    Mem_Delete(mpString);
    Sint32 len = strlen(pString);
    char *buf = (char *)Mem_New(len + 1, 0, 1);
    mpString = buf;
    strcpy(buf, pString);
}

/**
 * Draw the text in the element's font, unless the element is still delayed or hidden.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void TextScreenElement::draw(Sint32 x, Sint32 y) {
    if (mDelay > 0) return;
    if (mHide != 0) return;
    Font *font = mpFont;
    font->draw(mScreenX + x, mScreenY + y, mpString, mDrawFirst);
}

/**
 * Measure the element's text in its font.
 *
 * @return Rendered width of the string in the element's font.
 */
Sint32 TextScreenElement::width() {
    return mpFont->width(mpString);
}

/**
 * Create a sprite element, loading its sprite in 64-pixel slices and setting
 * its justification.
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
    char *pFileName, Sint32 homeX, Sint32 homeY,
    Sint32 screenX, Sint32 screenY, Sint32 justY, Sint32 justX)
    : ScreenElement(homeX, homeY, screenX, screenY) {
    Sprite2 *sprite = new Sprite2(pFileName, 1, 64, 64);
    mSprite = sprite;
    mSprite->JustY = justY;
    mSprite->JustX = justX;
}

/**
 * Delete the element's sprite.
 */
SpriteScreenElement::~SpriteScreenElement() {
    delete mSprite;
}

/**
 * Draw the sprite, unless the element is still delayed or hidden.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void SpriteScreenElement::draw(Sint32 x, Sint32 y) {
    if (mDelay > 0) return;
    if (mHide != 0) return;
    Sprite2 *sprite = mSprite;
    Sint32 sx = mScreenX + x;
    Sint32 sy = mScreenY + y;
    Sint32 scale = mDrawFirst;
    sprite->draw(sx, sy, scale);
}

/**
 * Return the on-screen width of the element's sprite.
 *
 * @return Sprite width in screen pixels.
 */
Sint32 SpriteScreenElement::width() {
    return mSprite->screenWidth();
}
