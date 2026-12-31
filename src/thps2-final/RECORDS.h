// Two windows of the options screen: the gap checklist and the high scores.
#ifndef RECORDS_INC_H
#define RECORDS_INC_H

#include "TYPES.h"
#include "CAREER.h"
#include "IMAGE.h"
#include "MENU.h"
#include "PROMPTSCREENELEMENT.h"
#include "SCREENTOOLS.h"
#include "SCREENELEMENTS.h"

struct VideoScreenElement;

/** The gaps of a level: names and points, lighter for the ones found. */
struct GapChecklistWindow : ScreenElementList
{
    /** Build the window for the level played last. */
    GapChecklistWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Free the list, its entries and the arrows. */
    ~GapChecklistWindow();
    /** Make the list again when another level is chosen. */
    void update();
    /** Read the pads, then scroll and draw the list. */
    void draw(Sint32 x, Sint32 y);
    /** Take no buttons. */
    Sint32 handlePress();
    /** Put the entries from first to last in order of their points. */
    void sort_it(Sint32 first, Sint32 last);
    /** Sort the gaps under each heading. */
    void sort();

    /** Number of a heading, which is no gap. */
    enum { HeadingId = -2 };

    Font *mpFont;
    Font mTitleFont;
    Font mPromptFont;
    ScrollingMenu2 *mpMenu;
    VMenuItem *mpMenuItem[MaxMenuItems];
    TextMenuProperties *mFoundProps;
    TextMenuProperties *mHeadingProps;
    TextMenuProperties *mMissingProps;
    /** Level the list is made for, and the one it is to show. */
    Sint32 mCurrentLevel;
    Sint32 mDesiredLevel;
    NameScreenElement *mpLevelName;
    NameScreenElement *mpGapCount;
    /** Set to zero; nothing reads it. */
    Sint32 mUnused;
    VideoScreenElement *mpVideoElement;
    PromptScreenElement *mScrollPrompt;
    PromptScreenElement *mChangePrompt;
    PromptScreenElement *mBackPrompt;
    Sprite2 *mLeftArrow;
    Sprite2 *mRightArrow;
};

/** The high scores of a level. */
struct HighScoreWindow : ScreenElementList
{
    /** Build the window for the level played last. */
    HighScoreWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Free the arrows. */
    ~HighScoreWindow();
    /** Show the scores of the chosen level. */
    void update();
    /** Read the pads and draw the scores. */
    void draw(Sint32 x, Sint32 y);
    /** Take no buttons. */
    Sint32 handlePress();

    Font mInitialsFont;
    Font mNameFont;
    Font mScoreFont;
    Font mTitleFont;
    Font mPromptFont;
    InitialsScreenElement *mpInitialsEntry[NUMHIGHSCORES];
    TextScreenElement *mpNameEntry[NUMHIGHSCORES];
    TextScreenElement *mpScoreEntry[NUMHIGHSCORES];
    /** Level the scores are from, and the one whose scores are to be shown. */
    Sint32 mCurrentLevel;
    Sint32 mDesiredLevel;
    NameScreenElement *mpLevelName;
    /** Set to zero; nothing reads it. */
    Sint32 mUnused;
    VideoScreenElement *mpVideoElement;
    PromptScreenElement *mChangePrompt;
    PromptScreenElement *mBackPrompt;
    Sprite2 *mLeftArrow;
    Sprite2 *mRightArrow;
};

#endif // RECORDS_INC_H
