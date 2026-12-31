// CREDITSLINE.cpp -- The lines of the credits.  The credits module makes them
// and rolls them over the screen.

#include "CREDITSLINE.h"

#include "DBAPI.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "REDBOOK.h"
#include <STDIO.H>

/** Empty lines under each line. */
enum { LineGap = 2 };

/** The fonts of all lines of text. */
Font CreditsTextLine::sTextFont;
Font CreditsTextLine::sHeadingFont;

/** Throw a line away. It has nothing to free. */
CreditsLine::~CreditsLine()
{
}

/** Place the line on the roll and return its height. */
Sint32 CreditsLine::setup(Sint32 y)
{
    mY = y;
    return mHeight;
}

/** A plain line shows nothing. */
void CreditsLine::draw(Sint32 scroll)
{
}

/** Make a line of text.  An empty line is as high as a "W". */
CreditsTextLine::CreditsTextLine(char *pText, Font *pFont)
{
    sprintf(mText, "%s", pText);
    mpFont = pFont;
    if (mText[0] == 0)
    {
        mHeight = pFont->height("W") + LineGap;
    }
    else
    {
        mHeight = pFont->height(mText) + LineGap;
    }
}

/** Throw a line of text away. Its font stays, as other lines use it too. */
CreditsTextLine::~CreditsTextLine()
{
}

/** Draw the text if any of it is on the screen. */
void CreditsTextLine::draw(Sint32 scroll)
{
    Sint32 y = mY - scroll;
    if (y + mHeight > 0 && y < DbFrameBufferHeight)
    {
        mpFont->draw(ScreenMiddle, y, mText, 0);
    }
}

/** Load a picture and center it. */
CreditsBitmapLine::CreditsBitmapLine(char *pFileName)
{
    mpSprite = new Sprite2(pFileName, 1, 0, 0);
    mpSprite->JustX = JUST_CENTER;
    mHeight = mpSprite->screenHeight() + LineGap;
}

/** Free the picture. */
CreditsBitmapLine::~CreditsBitmapLine()
{
    delete mpSprite;
}

/** Draw the picture if any of it is on the screen. */
void CreditsBitmapLine::draw(Sint32 scroll)
{
    Sint32 y = mY - scroll;
    if (y + mHeight > 0 && y < DbFrameBufferHeight)
    {
        mpSprite->draw(ScreenMiddle, y, 0);
    }
}

/** Whether a song of the credits has started. */
bool CreditsMusicLine::sAmPlayingASong = false;

/** Remember which song starts here. */
CreditsMusicLine::CreditsMusicLine(Sint32 group, Sint32 channel)
{
    mGroup = group;
    mChannel = channel;
    mState = WAITING;
    mHeight = 0;
}

/** Fade the song before this one out when the line comes up, then start its own. */
void CreditsMusicLine::draw(Sint32 scroll)
{
    switch (mState)
    {
    case WAITING:
        if (mY - scroll < DbFrameBufferHeight)
        {
            if (sAmPlayingASong)
            {
                Redbook_XABeginFade();
            }
            mState = FADING;
        }
        break;
    case FADING:
        if (Redbook_XAFadeScale == 0 || !sAmPlayingASong)
        {
            Redbook_XAStop();
            Redbook_XAPlay(mGroup, mChannel);
            sAmPlayingASong = true;
            mState = PLAYING;
        }
        break;
    }
}
