// The screen that picks a level, and what it shows.
#ifndef LEVELSELECTSCREEN_INC_H
#define LEVELSELECTSCREEN_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"
#include "IMAGE.h"
#include "MENU.h"
#include "SCREENTOOLS.h"
#include "SCENE.h"
#include "SVIEWPORT.h"

struct GlobeScreenElement;
struct GoalScreenElement;
struct LevelNameScreenElement;
struct NameScreenElement;
struct ParkLoader;
struct SkaterNameScreenElement;
struct VideoScreenElement;
struct CareerScreenElement;
struct CustomParkMenu;
struct PromptScreenElement;

/** The whole screen. */
struct LevelSelectScreen : ScreenElementList
{
    /** Build the screen for the mode of the game that was chosen. */
    LevelSelectScreen();
    /** Release the prompts, the background and the screen that loads parks. */
    ~LevelSelectScreen();
    /** Draw the screen, or the screen that loads parks in its place. */
    void draw();
    /** Handle the pads and move everything on. */
    void update();
    /** Does nothing. */
    void refresh();
    /** Step to the next or previous level that may be shown, and show it. */
    void rotateLevel(Sint32 dir);
    /** Tell whether the player is done, and with which result. */
    bool isDone(Sint32 *return_value);

    enum { PROMPT_SELECT = 0, PROMPT_ACCEPT = 1, PROMPT_BACK = 2, PROMPT_VIEW_GOALS = 3, PROMPT_PARK_SELECT = 4, NUM_PROMPTS = 5 };

    /** Which part of the screen the pads work on. */
    enum { STATE_LEVELS = 0, STATE_PARK_MENU = 1, STATE_LOAD_PARK = 2 };

    /** Where the skaters' names go to make room for the park menu. */
    enum { HiddenSkaterX = 700 };

    SkaterNameScreenElement *mpSkater1;
    SkaterNameScreenElement *mpSkater2;
    Sint32 mSkaterX;
    PromptScreenElement *mpPrompt[NUM_PROMPTS];
    LevelNameScreenElement *mpLevelName;
    GlobeScreenElement *mpGlobe;
    VideoScreenElement *mpVideo;
    GoalScreenElement *mpGoal;
    CustomParkMenu *mpParkMenu;
    /** How much of the level the skater has done, in the career. */
    PromptScreenElement *mpPercentDone;
    Sprite2 *mpBackground;
    /** Never used. */
    Font mFont1;
    /** For the prompts. */
    Font mFont2;
    Font mParkMenuFont;
    /** For what the skater has earned in the career. */
    Font mCareerFont;
    Sint32 mState;
    ParkLoader *mpParkLoader;
    bool mDone;
    Sint32 mResult;
};

/** Picture and name of a player's skater. */
struct SkaterNameScreenElement : ScreenElementList
{
    /** Show the skater of the first or second player. */
    SkaterNameScreenElement(bool secondPlayer, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** The list of elements releases the picture and the names. */
    ~SkaterNameScreenElement();
    /** Copy the part of a name that goes on one line and return how much of the name that is. */
    Sint32 copyNamePart(char *pPart, const char *pName, bool lastPart);

    enum { NamePartLength = 20, MaxShownLetters = 9 };

    SpriteScreenElement *mpFace;
    TextScreenElement *mpFirstName;
    TextScreenElement *mpLastName;
    Font mFont;
    char mNameString1[NamePartLength];
    char mNameString2[NamePartLength];
};

/** The globe, with a crosshair over the place of the level. */
struct GlobeScreenElement : ScreenElement
{
    /** Load the globe and turn it to the chosen level. */
    GlobeScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Release the globe and the crosshair. */
    ~GlobeScreenElement();
    /** Turn the globe to another level. */
    void SetLevel(Sint32 level);
    /** Draw the globe, and the crosshair when the level is on it. */
    void draw(Sint32 x, Sint32 y);
    /** Turn the globe and move the crosshair toward the level. */
    void update();

    /** Height of the crosshair for a level that is nowhere on the globe. */
    enum { NO_PLACE = -1 };

    Item mGlobeItem;
    Sint32 mGlobeRegion;
    Sprite2 *mpCrosshair;
    Sint32 mCrossY;
    Sint32 mTargetCrossY;
    Sint32 mGlobeRot;
    Sint32 mTargetGlobeRot;
    SViewport mViewport;
};

/** The names of the level and its city, which slide apart when they change. */
struct LevelNameScreenElement : ScreenElementList
{
    /** Show the names of the chosen level and its city. */
    LevelNameScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** The list of elements releases both names. */
    ~LevelNameScreenElement();
    /** Change to the names of another level. */
    void SetLevel(Sint32 level);
    /** Move the names, and put up the new ones when both have left the screen. */
    void update();
    /** Show a new name of the player's own park. */
    void refreshNames();

    /** Where the change of the names has got to. */
    enum { NAMES_ENTER = 0, NAMES_STILL = 1, NAMES_LEAVE = 2 };

    NameScreenElement *mpPark;
    NameScreenElement *mpCity;
    Font mFont;
    Sint32 mSpacing;
    Sint32 mLevel;
    Sint32 mTargetLevel;
    Sint32 mState;
};

#endif // LEVELSELECTSCREEN_INC_H
