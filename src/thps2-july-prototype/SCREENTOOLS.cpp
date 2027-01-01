// SCREENTOOLS.cpp -- Front-end screen elements: the base element, element
// lists, text and sprites.

#include "TYPES.h"
#include "SCREENTOOLS.h"
#include "CSUPER.h"
#include "M3D.h"
#include "PSXFILE.h"
#include "PSXREGION.h"
#include "SPOOL.h"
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

/** Turn in each frame of a skater on show, and of a model without animation. */
enum { CharacterTurnSpeed = 30, ItemTurnSpeed = 60 };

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
 * Load a model and show it turning, with its first animation if it has any.
 *
 * @param pName      Name of the model file.
 * @param pCamera    Camera to draw it with.
 * @param pViewport  Part of the screen to draw it in.
 * @param pLight     Its light.
 * @param x          Place of the model in the scene, as are y and z.
 */
M3dScreenElement::M3dScreenElement(char *pName, SCamera *pCamera, SViewport *pViewport, SLight *pLight, Sint32 x, Sint32 y, Sint32 z)
    : ScreenElement(0, 0, StartAtHome, StartAtHome)
{
    mRegion = Spool_PSX(pName, FILE_PSX, 0, SMALLHEAP);
    Spool_Sync();
    mpSuper = 0;
    mpItem = 0;
    if (PSXRegion[mRegion].IsSuper)
    {
        mpSuper = new CSuper;
        mpSuper->mpLight = pLight;
        mpSuper->InitItem(pName);
        mpSuper->SetAnimSpeed(CSuper::AnimationFrameUnit);
        TimeScale = NormalTimeScale;
        mpSuper->CycleAnim(0, 1);
        mpSuper->mPos.vx = x << FRACBITS;
        mpSuper->mPos.vy = y << FRACBITS;
        mpSuper->mPos.vz = z << FRACBITS;
    }
    else
    {
        mpItem = new CItem;
        mpItem->mpLight = pLight;
        mpItem->InitItem(pName);
        mpItem->mPos.vx = x << FRACBITS;
        mpItem->mPos.vy = y << FRACBITS;
        mpItem->mPos.vz = z << FRACBITS;
    }
    mpCamera = pCamera;
    mpViewport = pViewport;
    mTurnSpeed = ItemTurnSpeed;
}

/** Unload the model. */
M3dScreenElement::~M3dScreenElement()
{
    ClearRegion(mRegion, 1, 0);
    PSXRegion[mRegion].Filename[0] = 0;
    delete mpSuper;
    delete mpItem;
}

/** Turn the model. */
void M3dScreenElement::update()
{
    if (mpSuper)
    {
        mpSuper->mAngles.vy += CharacterTurnSpeed;
        // Keeps all bits of the angle, so it does nothing.
        mpSuper->mAngles.vy &= 0xFFFF;
    }
    else
    {
        mpItem->mAngles.vy += mTurnSpeed;
        mpItem->mAngles.vy &= AngleMask;
    }
}

/** Draw the model unless the element is hidden or still waiting. */
void M3dScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mDelay > 0 || mHide) return;

    M3d_RenderSetup(mpCamera, mpViewport, pDoubleBuffer->OrderingTable);
    if (mpSuper)
    {
        M3d_BuildTransform(mpSuper);
        M3d_Render(mpSuper);
    }
    else
    {
        M3d_Render(mpItem);
    }
    M3d_RenderCleanup();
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
