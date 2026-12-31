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
struct SkaterNameScreenElement;
struct VideoScreenElement;

/** The whole screen. */
struct LevelSelectScreen : ScreenElementList
{
    /** Build the screen for the game mode that was chosen. */
    LevelSelectScreen();
    /** Release the background and the layout tool. */
    ~LevelSelectScreen();
    /** Draw the elements and the background. */
    void draw();
    /** Handle the pads and move everything on. */
    void update();
    /** Does nothing. */
    void refresh();
    /** Step to the next or previous level and show it. */
    void ChangeLevel(Sint32 dir);
    /** Tell whether the player is done, and with which result. */
    bool isDone(Sint32 *return_value);

    LevelNameScreenElement *mpLevelName;
    GlobeScreenElement *mpGlobe;
    VideoScreenElement *mpVideo;
    GoalScreenElement *mpGoal;
    Sprite2 *mpBackground;
    Font mFont1;
    Font mFont2;
    ScreenLayoutTool *mpLayoutTool;
};

/** Picture and name of a player's skater. */
struct SkaterNameScreenElement : ScreenElementList
{
    /** Show the skater of the first or second player. */
    SkaterNameScreenElement(bool secondPlayer, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** The list of elements releases the picture and the names. */
    ~SkaterNameScreenElement();

    enum { NamePartLength = 20 };

    SpriteScreenElement *mpFace;
    TextScreenElement *mpFirstName;
    TextScreenElement *mpLastName;
    Font mFont;
    char mNameString1[NamePartLength];
    char mNameString2[NamePartLength];
};

/** Globe that turns to the level, with a crosshair over the place. */
struct GlobeScreenElement : ScreenElement
{
    /** Load the globe and turn it to the highlighted level. */
    GlobeScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Remove the globe and the crosshair. */
    ~GlobeScreenElement();
    /** Set the level to turn to. */
    void SetLevel(Sint32 level);
    /** Draw the globe and the crosshair. */
    void draw(Sint32 x, Sint32 y);
    /** Turn the globe and move the crosshair a step nearer to the level. */
    void update();
    /** Move the globe in its box, the crosshair or the whole element with the pad. */
    void MoveWithPad(Font *pFont);

    Item mGlobeItem;
    Sint32 mGlobeRegion;
    Sprite2 *mpCrosshair;
    Sint32 mCrossY;
    Sint32 mTargetCrossY;
    Sint32 mGlobeRot;
    Sint32 mTargetGlobeRot;
};

/** Names of the park and the city of a level, side by side. */
struct LevelNameScreenElement : ScreenElementList
{
    /** Build both labels off the screen. */
    LevelNameScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Destroy the element with both labels. */
    ~LevelNameScreenElement();
    /** Send the labels off the screen, to come back with the names of a level. */
    void SetLevel(Sint32 level);
    /** Move the labels, and change the names once both are off the screen. */
    void update();

    TextScreenElement *mpPark;
    TextScreenElement *mpCity;
    Font mFont1;
    Font mFont2;
    Sint32 mOriginalHomeX;
    Sint32 mSpacing;
    Sint32 mLevel;
    Sint32 mTargetLevel;
    /** What the labels do: come in with new names, stay, or leave the screen. */
    enum { NAMES_ENTER = 0, NAMES_STILL = 1, NAMES_LEAVE = 2 };
    Sint32 mState;
};

#endif // LEVELSELECTSCREEN_INC_H
