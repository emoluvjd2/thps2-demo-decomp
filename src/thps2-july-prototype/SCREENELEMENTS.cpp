// SCREENELEMENTS.cpp -- Names, amounts, career totals and button prompts on the
// front end's screens. The name of the file is a best guess.

#include "TYPES.h"
#include "SCREENELEMENTS.h"
#include "PROMPTSCREENELEMENT.h"
#include "CAREER.h"
#include "FRONT.h"
#include "IMAGE.h"
#include "PLAYERS.h"
#include "STATS.h"
#include <STDIO.H>
#include <STRINGS.H>

/** Pixels from the medal of one competition to the next. */
enum { MedalSpacing = 68 };

/** Pixels between the picture of a button and its text. */
enum { PROMPT_SPACING = 4 };

/**
 * Build an animated amount of money, which starts at 0.
 *
 * @param value  Amount to move to.
 * @param pFont  Font of the amount.
 * @param x      Home X of the amount within its parent.
 * @param y      Home Y of the amount within its parent.
 */
ScoreScreenElement::ScoreScreenElement(Sint32 value, Font *pFont, Sint32 x, Sint32 y) : ScreenElementList(x, y, StartAtHome, StartAtHome)
{
    char newString[32];
    ScreenElement *item[1];

    mValue = 0;
    mTargetValue = value;
    mpFont = pFont;
    sprintf(newString, "$%6d", 0);

    item[0] = new TextScreenElement(newString, pFont, 0, 0, StartAtHome, StartAtHome);
    addItem(item[0]);
    mpScoreElement = (TextScreenElement *)item[0];
}

/** Destroy the amount and its text. */
ScoreScreenElement::~ScoreScreenElement()
{
}

/** Set the amount to move to, at most MaxShownCash. */
void ScoreScreenElement::setValue(Sint32 value)
{
    if (value > MaxShownCash) value = MaxShownCash;
    mTargetValue = value;
}

/**
 * Draw the amount with digits of one width.
 *
 * @param x Horizontal offset added to the row's screen position.
 * @param y Vertical offset added to the row's screen position.
 */
void ScoreScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 oldFixedWidth = mpFont->FixedWidth;
    mpFont->FixedWidth = 1;
    ScreenElementList::draw(x, y);
    mpFont->FixedWidth = oldFixedWidth;
}

/**
 * Move the amount shown halfway to the target, or onto it from one away. A
 * negative target shows dashes.
 */
void ScoreScreenElement::update()
{
    Sint32 diff = mTargetValue - mValue;

    mValue += diff >> 1;
    if (diff >= -1 && diff <= 1) mValue = mTargetValue;

    char newString[32];
    if (mTargetValue >= 0)
        sprintf(newString, "$%6d", mValue);
    else
        sprintf(newString, "$   ---", mValue);
    mpScoreElement->setString(newString);
    ScreenElement::update();
}

/**
 * Build the summary of the chosen skater's career: earnings and cash over
 * their background, and the three medals.
 *
 * @param pFont    Font of the amounts.
 * @param homeX    Screen X to rest at.
 * @param homeY    Screen Y to rest at.
 * @param screenX  Starting screen X, or StartAtHome to start at home.
 * @param screenY  Starting screen Y, or StartAtHome to start at home.
 */
CareerScreenElement::CareerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    ScreenElement *item[3];

    item[0] = new ScoreScreenElement(0, pFont, 166, 14);
    addItem(item[0]);
    item[1] = new ScoreScreenElement(0, pFont, 166, 26);
    addItem(item[1]);
    item[2] = new SpriteScreenElement("s2win4.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    addItem(item[2]);
    mpMedalIcons[0] = new SpriteScreenElement("s2medal1.bmp", 58, 33, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    mpMedalIcons[1] = new SpriteScreenElement("s2medal2.bmp", 58, 33, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    mpMedalIcons[2] = new SpriteScreenElement("s2medal3.bmp", 58, 33, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
}

/** Destroy the medals and the list. */
CareerScreenElement::~CareerScreenElement()
{
    delete mpMedalIcons[0];
    delete mpMedalIcons[1];
    delete mpMedalIcons[2];
}

/**
 * Draw the medal won in each competition, then the background and amounts.
 *
 * @param x  Horizontal offset of the parent.
 * @param y  Vertical offset of the parent.
 */
void CareerScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 competition = 0;

    for (Sint32 i = 0; i < NUMLEVELS; i++)
    {
        if (Levels[i].isCompetition)
        {
            Uint16 goals = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID())->GoalMask[i];
            if (goals & GOLD_MEDAL_MASK)
                mpMedalIcons[0]->draw(mScreenX + x + competition * MedalSpacing, mScreenY + y);
            else if (goals & SILVER_MEDAL_MASK)
                mpMedalIcons[1]->draw(mScreenX + x + competition * MedalSpacing, mScreenY + y);
            else if (goals & BRONZE_MEDAL_MASK)
                mpMedalIcons[2]->draw(mScreenX + x + competition * MedalSpacing, mScreenY + y);
            competition++;
        }
    }
    for (Sint32 i = 0; i < mCount; i++)
        mpItem[i]->draw(mScreenX + x, mScreenY + y);
}

/** Show the chosen skater's earnings and cash. */
void CareerScreenElement::update()
{
    SCharacterProgress *progress = Career_GetCharacterProgress(FrontEnd2_SkaterManager.GetSkaterID());

    ((ScoreScreenElement *)mpItem[0])->setValue(progress->CareerEarnings);
    ((ScoreScreenElement *)mpItem[1])->setValue(progress->Cash);
    ScreenElementList::update();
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
 * Build a text that slides to its place.
 *
 * @param pString  Text to show.
 * @param pFont    Font of the text.
 * @param fast     Whether each step covers half of the way, not a quarter.
 * @param homeX    Screen X to rest at.
 * @param homeY    Screen Y to rest at.
 * @param screenX  Starting screen X, or StartAtHome to start at home.
 * @param screenY  Starting screen Y, or StartAtHome to start at home.
 */
NameScreenElement::NameScreenElement(char *pString, Font *pFont, bool fast, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : TextScreenElement(pString, pFont, homeX, homeY, screenX, screenY)
{
    mShift = fast ? 1 : 2;
}

/** Destroy the text. */
NameScreenElement::~NameScreenElement()
{
}

/**
 * Move the text toward its home position by a half or a quarter of the way that
 * is left, as mShift says. A positive mDelay only counts down.
 */
void NameScreenElement::update()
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
        Sint32 add = distX >> mShift;
        if (add == 0) add = distX >> 1;
        mScreenX += add;
    }

    Sint32 distY = mHomeY - mScreenY;
    if (distY == 0)
    {
        mScreenY = mHomeY;
    }
    else
    {
        Sint32 add = distY >> mShift;
        // Half of the way across is taken for half of the way down, a mistake of the
        // original: the text can stop up to three pixels above its place.
        if (add == 0) add = distX >> 1;
        mScreenY += add;
    }

    if (mScreenY == mHomeY && mScreenX == mHomeX)
        mAtHome = true;
    else
        mAtHome = false;
}
