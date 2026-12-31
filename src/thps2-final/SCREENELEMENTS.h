// Names, amounts, career totals and initials on the front end's screens.
#ifndef SCREENELEMENTS_INC_H
#define SCREENELEMENTS_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "SCREENTOOLS.h"

/** Text that slides to its place. */
struct NameScreenElement : TextScreenElement
{
    /** Put up a text that starts at one place and slides to its home. */
    NameScreenElement(char *pString, Font *pFont, bool fast, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Destroy the text. */
    ~NameScreenElement();
    /** Move the text by a part of the way that is left. */
    void update();

    /** Each step covers the distance left, shifted right by this. */
    Sint32 mShift;
};

/** Animated amount of money. */
struct ScoreScreenElement : ScreenElementList
{
    /** Show an amount, which counts up from 0. */
    ScoreScreenElement(Sint32 value, Font *pFont, Sint32 x, Sint32 y);
    /** Destroy the amount and its text. */
    ~ScoreScreenElement();
    /** Set the amount to move to, at most 999,999. */
    void setValue(Sint32 value);
    /** Draw the amount with digits of one width. */
    void draw(Sint32 x, Sint32 y);
    /** Move the amount shown halfway to its target. A negative target shows dashes. */
    void update();

    Sint32 mTargetValue;
    Sint32 mValue;
    TextScreenElement *mpScoreElement;
    Font *mpFont;
};

/** Career totals and earned-medal display for the selected skater. */
struct CareerScreenElement : ScreenElementList
{
    /** Show the career of the chosen skater. */
    CareerScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Destroy the medals and the list. */
    ~CareerScreenElement();
    /** Draw the medal won in each competition, then the amounts. */
    void draw(Sint32 x, Sint32 y);
    /** Show the earnings and cash of the chosen skater. */
    void update();

    ScreenElement *mpMedalIcons[3];
};

/** Three initials, spaced evenly. */
struct InitialsScreenElement : ScreenElementList
{
    /** Show three initials, all A. */
    InitialsScreenElement(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Destroy the initials. */
    ~InitialsScreenElement();
    /** Show other initials. */
    void setInitials(char first, char second, char third);

    TextScreenElement *mpInitial[3];
};

#endif // SCREENELEMENTS_INC_H
