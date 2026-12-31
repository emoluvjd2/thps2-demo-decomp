// The lines of the credits: text, pictures, and the places where a song starts.
#ifndef CREDITSLINE_INC_H
#define CREDITSLINE_INC_H

#include "TYPES.h"
#include "CCLASS.h"

struct Font;
struct Sprite2;

/** Column in the middle of the screen. */
enum { ScreenMiddle = 256 };

/** One line of the credits.  It knows its place on the whole roll. */
struct CreditsLine : CClass
{
    /** Distance from the top of the roll. */
    Sint32 mY;
    Sint32 mHeight;

    ~CreditsLine();
    /** Place the line and return its height. */
    Sint32 setup(Sint32 y);
    /** Draw the line with the roll moved up by a number of lines. */
    virtual void draw(Sint32 scroll);
};

/** A line of text. */
struct CreditsTextLine : CreditsLine
{
    char mText[52];
    Font *mpFont;

    /** The two fonts of the credits, a small one and a large one. */
    static Font sTextFont;
    static Font sHeadingFont;

    CreditsTextLine(char *pText, Font *pFont);
    ~CreditsTextLine();
    void draw(Sint32 scroll);
};

/** A picture. */
struct CreditsBitmapLine : CreditsLine
{
    Sprite2 *mpSprite;

    CreditsBitmapLine(char *pFileName);
    ~CreditsBitmapLine();
    void draw(Sint32 scroll);
};

/** A line that is not seen.  A song starts when it reaches the screen. */
struct CreditsMusicLine : CreditsLine
{
    enum { WAITING, FADING, PLAYING };

    Sint32 mGroup;
    Sint32 mChannel;
    Sint32 mState;

    static bool sAmPlayingASong;

    CreditsMusicLine(Sint32 group, Sint32 channel);
    void draw(Sint32 scroll);
};

#endif // CREDITSLINE_INC_H
