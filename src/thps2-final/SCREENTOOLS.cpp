// SCREENTOOLS.cpp -- Front-end screen elements: the base element, element
// lists, text and sprites.

#include "TYPES.h"
#include "SCREENTOOLS.h"
#include "PROMPTSCREENELEMENT.h"
#include "FONTTOOLS.h"

#include "IMAGE.h"

#include "MEM.h"
#include "GAMETYPES.h"
#include "PDOUBLEBUFFER.h"
#include "MAIN.h"
#include "DB.h"
#include "GPUCODES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STRINGS.H>

/** Space between the picture of a button and the text of its prompt. */
enum { PROMPT_SPACING = 4 };

/**
 * Create an element with its home and starting screen positions, visible and with no delay.
 *
 * @param homeX  Screen X the element moves toward and rests at.
 * @param homeY  Screen Y the element moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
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
 * Move the element to its home height at once.
 */
void ScreenElement::SnapToHomeY()
{
    mScreenY = mHomeY;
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
 * Return the element's current screen Y coordinate.
 *
 * @return Screen Y the element is drawn at, before any parent offset.
 */
Sint32 ScreenElement::GetScreenY()
{
    return mScreenY;
}

/**
 * Create an empty list with room for MAX_SCREEN_SLOTS elements.
 *
 * @param homeX  Screen X the list moves toward and rests at.
 * @param homeY  Screen Y the list moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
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
 * Move the list and its elements to their home columns at once.
 */
void ScreenElementList::SnapToHomeX()
{
    ScreenElement::SnapToHomeX();
    for (Sint32 i = 0; i < mCount; i++)
        mpItem[i]->SnapToHomeX();
}

/**
 * Move the list and its elements to their home heights at once.
 */
void ScreenElementList::SnapToHomeY()
{
    ScreenElement::SnapToHomeY();
    for (Sint32 i = 0; i < mCount; i++)
        mpItem[i]->SnapToHomeY();
}

/**
 * Create a text element that keeps its own copy of the string.
 *
 * @param pString  Text to display (copied into a fresh allocation).
 * @param pFont  Font the text is drawn and measured with.
 * @param homeX  Screen X the element moves toward and rests at.
 * @param homeY  Screen Y the element moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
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
 * @param y  Y offset added to the element's screen position.
 */
void TextScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mDelay > 0) return;
    if (mHide != 0) return;
    mpFont->draw(mScreenX + x, mScreenY + y, mpString, mDrawFirst);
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
 * @param homeY  Screen Y the element moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
 * @param justX  Horizontal justification for the sprite image.
 * @param justY  Vertical justification for the sprite image.
 */
SpriteScreenElement::SpriteScreenElement(char *pFileName, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sint32 justX, Sint32 justY)
    : ScreenElement(homeX, homeY, screenX, screenY)
{
    mSprite = new Sprite2(pFileName, 1, 64, 64);
    mSprite->removeFromMemory();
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
 * @param y  Y offset added to the element's screen position.
 */
void SpriteScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mDelay > 0) return;
    if (mHide != 0) return;
    mSprite->draw(mScreenX + x, mScreenY + y, mDrawFirst);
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

/**
 * Create a prompt: the picture of a button and what it does.
 *
 * @param pFileName  Picture of the button.
 * @param pString  What the button does.
 * @param pFont  Font to draw the text with.
 * @param homeX  Screen X the prompt moves toward and rests at.
 * @param homeY  Screen Y the prompt moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
 */
PromptScreenElement::PromptScreenElement(char *pFileName, char *pString, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    ScreenElement *item[2];
    item[0] = new SpriteScreenElement(pFileName, 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_CENTER);
    addItem(item[0]);
    mpTextElement = new TextScreenElement(pString, pFont, 0, 0, StartAtHome, StartAtHome);
    addItem(mpTextElement);
    mpTextElement->mHomeX = item[0]->mHomeX + item[0]->width() + PROMPT_SPACING;
    mpTextElement->mHomeY += pFont->heightAboveBaseline(pString) >> 1;
    mpTextElement->SnapToHomeX();
}

/**
 * Delete the prompt with its picture and text.
 */
PromptScreenElement::~PromptScreenElement()
{
}

/**
 * Get the width of the picture, the text and the space between them.
 *
 * @return Width in screen pixels.
 */
Sint32 PromptScreenElement::width()
{
    ScreenElement *pTextElement = mpItem[1];
    ScreenElement *pSpriteElement = mpItem[0];
    return pTextElement->width() + pSpriteElement->width() + PROMPT_SPACING;
}

/**
 * Change the text of the prompt.
 *
 * @param pString  What the button does now.
 */
void PromptScreenElement::setString(char *pString)
{
    mpTextElement->setString(pString);
}

/**
 * Draw a line over the screen.
 *
 * @param x0     Screen X of the first end.
 * @param y0     Screen Y of the first end.
 * @param x1     Screen X of the second end.
 * @param y1     Screen Y of the second end.
 * @param color  Color packed as 0x00BBGGRR.
 */
void DrawLine(Sint32 x0, Sint32 y0, Sint32 x1, Sint32 y1, Sint32 color)
{
    LINE_F2 *pLine = (LINE_F2 *)pPoly;
    pPoly = (Uint32 *)(pLine + 1);
    // The line's command goes into the byte above the color.
    *(Uint32 *)&pLine->r0 = (LineF2Code << 24) + color;
    pLine->tag = (sizeof(*pLine) / sizeof(Uint32) - 1) << 24;
    setXY2(pLine, x0, y0, x1, y1);
    addPrim(pDoubleBuffer->PanelOT, pLine);
}
