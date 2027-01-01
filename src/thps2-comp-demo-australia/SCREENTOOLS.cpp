// SCREENTOOLS.cpp -- Front-end screen elements: the base element, element
// lists, text and sprites.

#include "TYPES.h"
#include "SCREENTOOLS.h"
#include "FONTTOOLS.h"

#include "IMAGE.h"

#include "MEM.h"
#include <STRINGS.H>

/**
 * Create an element with its home and starting screen positions, visible and with no delay.
 *
 * @param homeX  Screen X the element moves toward and rests at.
 * @param homeY  Y, counted from MenuTop, that the element moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting Y, counted from MenuTop, or StartAtHome.
 */
ScreenElement::ScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
{
    mHomeX = homeX;
    mHomeY = homeY;
    if (screenX == StartAtHome)
    {
        mScreenX = homeX;
    }
    else
    {
        mScreenX = screenX;
    }
    if (screenY == StartAtHome)
    {
        mScreenY = mHomeY;
    }
    else
    {
        mScreenY = screenY;
    }
    mDrawFirst = 0;
    mHide = 0;
    mDelay = 0;
}

/**
 * Destroy a screen element; the base element has nothing to release.
 */
ScreenElement::~ScreenElement()
{
}

/**
 * Report the width of an element that does not measure itself.
 *
 * @return Always -1.
 */
Sint32 ScreenElement::width()
{
    return -1;
}

/**
 * Move the element's screen position toward its home position.
 *
 * While mDelay is positive it only counts down. Otherwise each coordinate
 * moves a quarter of its remaining distance (half when the quarter is zero)
 * and snaps home once within one pixel; mAtHome records whether both are home.
 */
void ScreenElement::update()
{
    if (mDelay > 0)
    {
        mDelay--;
        return;
    }

    Sint32 distX = mHomeX - mScreenX;
    if (distX >= -1 && distX <= 1)
    {
        mScreenX = mHomeX;
    }
    else
    {
        Sint32 add = distX >> 2;
        if (add == 0)
        {
            add = distX >> 1;
        }
        mScreenX += add;
    }

    Sint32 distY = mHomeY - mScreenY;
    if (distY >= -1 && distY <= 1)
    {
        mScreenY = mHomeY;
    }
    else
    {
        Sint32 add = distY >> 2;
        if (add == 0)
        {
            add = distY >> 1;
        }
        mScreenY += add;
    }

    if (mScreenY == mHomeY && mScreenX == mHomeX)
    {
        mAtHome = true;
    }
    else
    {
        mAtHome = false;
    }
}

/**
 * Content-changed notification; the base element does nothing.
 */
void ScreenElement::refresh()
{
}

/**
 * Move the element straight to its home X, leaving its Y alone.
 */
void ScreenElement::SnapToHomeX()
{
    mScreenX = mHomeX;
}

/**
 * Return the element's current screen X coordinate.
 *
 * @return Screen X the element is drawn at, before any parent offset.
 */
Sint32 ScreenElement::GetScreenX()
{
    return mScreenX;
}

/**
 * Return the element's current Y coordinate, counted from MenuTop.
 *
 * @return Y the element is drawn at, counted from MenuTop, before any parent offset.
 */
Sint32 ScreenElement::GetScreenY()
{
    return mScreenY;
}

/**
 * Create an empty list with room for MAX_SCREEN_SLOTS elements.
 *
 * @param homeX  Screen X the list moves toward and rests at.
 * @param homeY  Y, counted from MenuTop, that the list moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting Y, counted from MenuTop, or StartAtHome.
 */
ScreenElementList::ScreenElementList(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElement(homeX, homeY, screenX, screenY)
{
    for (Sint32 i = 0; i < MAX_SCREEN_SLOTS; i++)
        mpItem[i] = 0;
    mCount = 0;
}

/**
 * Delete every element the list holds.
 */
ScreenElementList::~ScreenElementList()
{
    for (Sint32 i = 0; i < MAX_SCREEN_SLOTS; i++)
        delete mpItem[i];
}

/**
 * Store an element in the first empty slot; nothing is stored when all its slots are used.
 *
 * @param pScreenElement  Element to add; the list deletes it when destroyed.
 */
void ScreenElementList::addItem(ScreenElement *pScreenElement)
{
    for (Sint32 i = 0; i < MAX_SCREEN_SLOTS; i++)
    {
        if (mpItem[i] == 0)
        {
            mpItem[i] = pScreenElement;
            mCount++;
            return;
        }
    }
}

/**
 * Update every element in the list, then move the list itself toward home.
 */
void ScreenElementList::update()
{
    for (Sint32 i = 0; i < mCount; i++)
        mpItem[i]->update();
    ScreenElement::update();
}

/**
 * Draw every element relative to the list's screen position, unless the list is hidden.
 *
 * @param x  X offset added to the list's screen position.
 * @param y  Y offset added to the list's screen position.
 */
void ScreenElementList::draw(Sint32 x, Sint32 y)
{
    if (mHide != 0) return;
    for (Sint32 i = 0; i < mCount; i++)
        mpItem[i]->draw(mScreenX + x, mScreenY + y);
}

/**
 * Create a text element that keeps its own copy of the string.
 *
 * @param pString  Text to display (copied into a fresh allocation).
 * @param pFont  Font the text is drawn and measured with.
 * @param homeX  Screen X the element moves toward and rests at.
 * @param homeY  Y, counted from MenuTop, that the element moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting Y, counted from MenuTop, or StartAtHome.
 */
TextScreenElement::TextScreenElement(char *pString, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElement(homeX, homeY, screenX, screenY)
{
    mpString = (char *)Mem_New(strlen(pString) + 1, SMALLHEAP, 1);
    strcpy(mpString, pString);
    mpFont = pFont;
}

/**
 * Free the element's copy of its text.
 */
TextScreenElement::~TextScreenElement()
{
    Mem_Delete(mpString);
}

/**
 * Replace the displayed text, freeing the old copy.
 *
 * @param pString  Replacement text (copied into a fresh allocation).
 */
void TextScreenElement::setString(char *pString)
{
    Mem_Delete(mpString);
    mpString = (char *)Mem_New(strlen(pString) + 1, SMALLHEAP, 1);
    strcpy(mpString, pString);
}

/**
 * Draw the text in the element's font, unless the element is still delayed or hidden.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position, counted from MenuTop.
 */
void TextScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mDelay > 0) return;
    if (mHide != 0) return;
    mpFont->draw(mScreenX + x, mScreenY + y + MenuTop, mpString, mDrawFirst);
}

/**
 * Measure the element's text in its font.
 *
 * @return Rendered width of the string in the element's font.
 */
Sint32 TextScreenElement::width()
{
    return mpFont->width(mpString);
}

/**
 * Create a sprite element, loading its sprite in 64-pixel slices and setting
 * its justification.
 *
 * @param pFileName  Sprite image file name.
 * @param homeX  Screen X the element moves toward and rests at.
 * @param homeY  Y, counted from MenuTop, that the element moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting Y, counted from MenuTop, or StartAtHome.
 * @param justY  Vertical justification for the sprite image.
 * @param justX  Horizontal justification for the sprite image.
 */
SpriteScreenElement::SpriteScreenElement(char *pFileName, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sint32 justY, Sint32 justX)
    : ScreenElement(homeX, homeY, screenX, screenY)
{
    mSprite = new Sprite2(pFileName, 1, 64, 64);
    mSprite->JustY = justY;
    mSprite->JustX = justX;
}

/**
 * Delete the element's sprite.
 */
SpriteScreenElement::~SpriteScreenElement()
{
    delete mSprite;
}

/**
 * Draw the sprite, unless the element is still delayed or hidden.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position, counted from MenuTop.
 */
void SpriteScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mDelay > 0) return;
    if (mHide != 0) return;
    mSprite->draw(mScreenX + x, mScreenY + y + MenuTop, mDrawFirst);
}

/**
 * Return the on-screen width of the element's sprite.
 *
 * @return Sprite width in screen pixels.
 */
Sint32 SpriteScreenElement::width()
{
    return mSprite->screenWidth();
}
