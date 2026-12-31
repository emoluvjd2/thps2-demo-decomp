// SCREENTOOLS.cpp -- Front-end screen elements: the base element, element
// lists, text and sprites.

#include "TYPES.h"
#include "SCREENTOOLS.h"
#include "FONTTOOLS.h"

#include "IMAGE.h"

#include "MEM.h"
#include "GAMETYPES.h"
#include "PDOUBLEBUFFER.h"
#include "MAIN.h"
#include "PAD.h"
#include "DB.h"
#include "GPUCODES.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>
#include <STRINGS.H>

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
 * @param justY  Vertical justification for the sprite image.
 * @param justX  Horizontal justification for the sprite image.
 */
SpriteScreenElement::SpriteScreenElement(char *pFileName, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sint32 justY, Sint32 justX)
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
 * Start laying out a screen, with the tool off and the first element of the screen chosen.
 *
 * @param pList  Screen whose elements can be moved.
 */
ScreenLayoutTool::ScreenLayoutTool(ScreenElementList *pList)
{
    mpList = pList;
    mpCurrent = mpList->mpItem[0];
    mActive = false;
}

/**
 * Destroy the tool; the screen belongs to somebody else.
 */
ScreenLayoutTool::~ScreenLayoutTool()
{
}

/**
 * Turn the tool on or off with L2 while L1 is held, choose the next element with R1 or the
 * one before with L1, and let the pad move the chosen element.
 *
 * While the tool is on, no other part of the screen sees a button being pressed.
 *
 * @param pFont  Font that the place of the element is written in.
 */
void ScreenLayoutTool::update(Font *pFont)
{
    if (Pad[0].LeftTwo.Triggered)
    {
        if (Pad[0].LeftOne.Pressed)
        {
            mActive = !mActive;
            Pad[0].LeftOne.Triggered = false;
        }
        Pad[0].LeftTwo.Triggered = false;
    }
    if (mActive)
    {
        if (Pad[0].RightOne.Triggered)
        {
            mpCurrent->mHide = 0;
            Pad[0].RightOne.Triggered = false;
            Next();
        }
        if (Pad[0].LeftOne.Triggered)
        {
            mpCurrent->mHide = 0;
            Pad[0].LeftOne.Triggered = false;
            Previous();
        }
        mpCurrent->MoveWithPad(pFont);
        Pad_ClearTriggers(&Pad[0]);
    }
}

/**
 * Choose the next element of the screen, and the first one after the last.
 */
void ScreenLayoutTool::Next()
{
    bool found = false;
    mpCurrent = mpList->NextElement(mpCurrent, &found);
    if (mpCurrent == NULL) mpCurrent = mpList->mpItem[0];
}

/**
 * Choose the element before the current one, and the last one before the first.
 */
void ScreenLayoutTool::Previous()
{
    bool found = false;
    mpCurrent = mpList->PreviousElement(mpCurrent, &found);
    if (mpCurrent == NULL)
    {
        ScreenElement *pLast = mpList->mpItem[0];
        while (true)
        {
            bool foundLast = false;
            mpCurrent = mpList->NextElement(pLast, &foundLast);
            if (mpCurrent == NULL) break;
            pLast = mpCurrent;
        }
        mpCurrent = pLast;
    }
}

/**
 * Move the whole list with the pad, as if it were a single element.
 *
 * @param pFont  Font that the place of the list is written in.
 */
void ScreenElementList::MoveWithPad(Font *pFont)
{
    ScreenElement::MoveWithPad(pFont);
}

/**
 * Return the element after another one. The list itself comes first, then its elements. The name is a best guess.
 *
 * @param pCurrent  Element to look for.
 * @param pFound    Set once the element has been passed.
 * @return Element after it, or NULL if the list has none.
 */
ScreenElement *ScreenElementList::NextElement(ScreenElement *pCurrent, bool *pFound)
{
    if (*pFound) return this;
    if (pCurrent == this) *pFound = true;
    for (Sint32 i = 0; i < mCount; i++)
    {
        ScreenElement *pNext = mpItem[i]->NextElement(pCurrent, pFound);
        if (pNext != NULL) return pNext;
    }
    return NULL;
}

/**
 * Return the element before another one. The elements come before the list itself, from the last to the first. The name is a best guess.
 *
 * @param pCurrent  Element to look for.
 * @param pFound    Set once the element has been passed.
 * @return Element before it, or NULL if the list has none.
 */
ScreenElement *ScreenElementList::PreviousElement(ScreenElement *pCurrent, bool *pFound)
{
    for (Sint32 i = mCount - 1; i >= 0; i--)
    {
        ScreenElement *pPrevious = mpItem[i]->PreviousElement(pCurrent, pFound);
        if (pPrevious != NULL) return pPrevious;
    }
    if (*pFound) return this;
    if (pCurrent == this) *pFound = true;
    return NULL;
}

/**
 * Move the home of the element by a pixel with the directional buttons and write
 * its place. The element blinks while it stays where it is.
 *
 * @param pFont  Font that the place is written in.
 */
void ScreenElement::MoveWithPad(Font *pFont)
{
    /** Frames of one blink of the element, and those of them in which it shows. */
    enum { BlinkFrames = 20, BlinkShownFrames = 10 };
    static Sint32 blinkTimer = 0;
    char text[32];

    blinkTimer++;
    mHide = blinkTimer > BlinkShownFrames;
    if (blinkTimer >= BlinkFrames) blinkTimer = 0;
    if (Pad[0].Left.Pressed)
    {
        mHomeX--;
        mHide = 0;
        blinkTimer = 0;
    }
    if (Pad[0].Right.Pressed)
    {
        mHomeX++;
        mHide = 0;
        blinkTimer = 0;
    }
    if (Pad[0].Up.Pressed)
    {
        mHomeY--;
        mHide = 0;
        blinkTimer = 0;
    }
    if (Pad[0].Down.Pressed)
    {
        mHomeY++;
        mHide = 0;
        blinkTimer = 0;
    }
    sprintf(text, "%d %d", mHomeX, mHomeY);
    pFont->draw(100, 20, text, 0);
}

/**
 * Return this element if the one looked for has just been passed.
 *
 * @param pCurrent  Element to look for.
 * @param pFound    Set if this is the element looked for.
 * @return This element, or NULL if the search goes on.
 */
ScreenElement *ScreenElement::NextElement(ScreenElement *pCurrent, bool *pFound)
{
    if (*pFound) return this;
    if (pCurrent == this) *pFound = true;
    return NULL;
}

/**
 * Return this element if the one looked for has just been passed, going backward.
 *
 * @param pCurrent  Element to look for.
 * @param pFound    Set if this is the element looked for.
 * @return This element, or NULL if the search goes on.
 */
ScreenElement *ScreenElement::PreviousElement(ScreenElement *pCurrent, bool *pFound)
{
    if (*pFound) return this;
    if (pCurrent == this) *pFound = true;
    return NULL;
}

/**
 * Create an empty test list. The names of this class are a best guess.
 *
 * @param homeX  Screen X the list moves toward and rests at.
 * @param homeY  Screen Y the list moves toward and rests at.
 * @param screenX  Starting screen X, or StartAtHome.
 * @param screenY  Starting screen Y, or StartAtHome.
 */
TestElementList::TestElementList(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
}

/**
 * Print the home X of every element.
 */
void TestElementList::PrintHomes()
{
    for (Sint32 i = 0; i < mCount; i++)
        printf("mHomeX[%d] = %d\n", i, mpItem[i]->mHomeX);
}

/**
 * Delete the elements of the list.
 */
TestElementList::~TestElementList()
{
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
