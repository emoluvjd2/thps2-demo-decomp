// LEVELSELECT2.cpp -- Level select screen and its skater name, globe, level name, video and goal elements

#include "TYPES.h"
#include "M3D.h"
#include "FRONTSCREENS.h"
#include "FRONTEND2STATE.h"
#include "GAMEFMV.h"
#include "SCREENTOOLS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include "globals.h"
#include "PSXREGION.h"
#include <LIBGPU.H>
#include "SPOOLER.h"
#include "SCAMERA.h"
#include "SVIEWPORT.h"
#include "PAD.h"

#include "DB.h"
#include "STATS.h"
#include "SPOOL.h"
#include "PAL.h"
#include "FRONTEND2.h"
#include "FILEIO.h"
#include "MEM.h"
#include "M3DMATHS.h"
#include "IMAGE.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "M3DINIT.h"
#include "MAIN.h"
#include "RFRONT.h"
#include "PACK.h"
#include "UTILS.h"
#include <STDIO.H>
#include "PROMPTSCREENELEMENT.h"
#include "CAREERSCREENELEMENT.h"
#include "PDOUBLEBUFFER.h"
#include "ANGLE.h"

/** The level-selection screen and its elements. */
struct LevelSelectScreen : ScreenElementList {
    /** Build the screen for the game mode that was chosen. */
    LevelSelectScreen();
    /** Destroy the background. */
    ~LevelSelectScreen();
    /** Draw the elements and the background. */
    void draw();
    /** Step to another level on Left and Right, then update the elements. */
    void update();
    /** Does nothing. */
    void refresh();
    /** Return whether a level was accepted or the player went back. */
    bool isDone(Sint32 *return_value);

    struct LevelNameScreenElement *mpLevelName;
    struct GlobeScreenElement *mpGlobe;
    struct VideoScreenElement *mpVideo;
    struct GoalScreenElement *mpGoal;
    Sprite2 *mBackground;
    Font mFont1;
    Font mFont2;
};

/** Portrait and name of the skater of one player. */
struct SkaterNameScreenElement : ScreenElementList {
    /** Build the element for the first or the second player. */
    SkaterNameScreenElement(bool secondPlayer,
                            Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Destroy the element with its portrait and name. */
    ~SkaterNameScreenElement();

    SpriteScreenElement *mpFace;
    TextScreenElement *mpName;
    Font mFont;
};

/** Globe that turns to the level, with a crosshair over the place. */
struct GlobeScreenElement : ScreenElement {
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

    Item mGlobeItem;
    Sint32 mGlobeRegion;
    Sprite2 *mpCrosshair;
    Sint32 mCrossY;
    Sint32 mTargetCrossY;
    Sint32 mGlobeRot;
    Sint32 mTargetGlobeRot;
};

/** Names of the park and the city of a level, side by side. */
struct LevelNameScreenElement : ScreenElementList {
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

/** Text that slides faster than other elements do, for a park or a city. */
struct NameScreenElement : TextScreenElement {
    /** Build a label. */
    NameScreenElement(char *pString, Font *pFont,
                      Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Destroy the label. */
    ~NameScreenElement();
    /** Move the label half of the way to its home. */
    void update();
};

/** Video of a level in a small window, or a still picture while none plays. */
struct VideoScreenElement : ScreenElementList {
    /** Load the still pictures and make room for the video. */
    VideoScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Release the pictures and the room for the video. */
    ~VideoScreenElement();
    /** Set the level to show next. */
    void SetLevel(Sint32 level);
    /** Draw the video or a still picture, and the window around it. */
    void draw(Sint32 x, Sint32 y);
    /** Start, play and stop the video. */
    void update();

    Sint32 mLevel;
    /** Level to change to, or NoNewLevel. */
    Sint32 mNewLevel;
    /** What happens to the video. */
    enum {
        /** The pictures of the levels are being loaded. */
        INITIALIZE_VIDEO = 0,
        STARTING_VIDEO = 1,
        /** Two frames pass before it is shown. */
        SWITCHING_TO_VIDEO_DISPLAY = 2,
        PLAYING_VIDEO = 3,
        /** It ends, and that of another level comes next. */
        STOPPING_VIDEO = 4
    };
    Sint32 mState;
    /** Frames to wait before the video may start, then before it is shown. */
    Sint32 mCount;
    Sint32 mVideoVramX;
    Sint32 mVideoVramY;
    Sint32 mVideoW;
    Sint32 mVideoH;
    POLY_FT4 *mVideoPoly;
    Sprite2 *mVideoSprite[2];
    Sint32 mVideoOffsX;
    Sint32 mVideoOffsY;
};

/** Picture of each level; the old one grows and slides away. */
struct GoalScreenElement : ScreenElement {
    /** Make the pictures and start to load them. */
    GoalScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY);
    /** Destroy the pictures and stop loading. */
    ~GoalScreenElement();
    /** Set the level to show next and the side the old picture leaves to. */
    void SetLevel(Sint32 level, Sint32 dir);
    /** Draw the picture, and the one that is leaving. */
    void draw(Sint32 x, Sint32 y);
    /** Take over pictures that have loaded and move the one that is leaving. */
    void update();

    Sint32 mW;
    Sint32 mH;
    /** What the pictures do. */
    enum {
        STOPPED = 0,
        /** The picture of the level before slides away. */
        SWITCHING = 1,
        /** It has gone; its place in video memory is given back soon. */
        WAIT_FOR_UNPACK = 2
    };
    Sint32 mState;
    Sint32 mLevel;
    Sint32 mLastLevel;
    /** Level to change to, or NoNewLevel. */
    Sint32 mTargetLevel;
    Sint32 mFreeLastCount;
    /** Room for more levels than there are. */
    enum { MaxGoalPictures = 15 };
    Sprite2 *mpSprite[MaxGoalPictures];
    Sint32 mSpoolID[MaxGoalPictures];
    Sint32 mGoalOffsX;
    Sint32 mGoalOffsY;
    Sint32 mLeavingX;
    Sint32 mLeavingDir;
    Sint32 mNextDir;
};

/** Number of levels on the screen. */
const Sint32 LevelSelectLevelCount = 8;

/** Where the skaters' names are shown, and where they come in from. */
enum { ShownSkaterX = 427, EnteringSkaterX = 640 };

/** Where the names of the park and the city wait, left and right of the screen. */
enum { HiddenParkX = -262, HiddenCityX = SCREENWIDTH + 10 };

/** The globe is drawn in a box that reaches this far from its center. */
enum { GlobeHalfWidth = 65, GlobeHalfHeight = 40 };

/** This close to their place the globe and the crosshair jump to it. */
enum { SnapDistance = 3 };

/** Size of the video of a level. */
enum { VideoWidth = 176, VideoHeight = 48 };

/** Stands for no level to change to. */
enum { NoNewLevel = -1 };

/** Globe preview viewport and the pointer to it. */
static SViewport CreateViewport1 = {
    342, 120, 171, 0,
    DefaultHither, DefaultYon, FullViewTanHalf, 0,
    0, 0,
};
static SViewport *pViewport = &CreateViewport1;

/** Level currently highlighted on the level-select screen. */
static Sint32 SelectedLevel = 0;

/**
 * Run the level-select frame loop and return the player's choice.
 *
 * Loads the four screen fonts for the screen's lifetime and blanks the sky
 * color while it runs.
 *
 * @return Index of the accepted level, or MENU_BACK when the player backs out.
 */
Sint32 LevelSelect2_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("ingame1.fnt");

    LevelSelectScreen *pScreen = new LevelSelectScreen;

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 return_value = MENU_BACK;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        if (pScreen->isDone(&return_value))
        {
            break;
        }
        GStartTime = Vblanks;
        Db_FlipClear();
        CalcPolyBufferEnd();
        Pad_Update();

        pScreen->update();
        pScreen->draw();
        DrawSync(0);
        Pause(1);
        while (Vblanks < GStartTime + NormalFrameBlanks)
        {
        }
        Db_DisplayDraw();
        PollHost();
    }

    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("ingame1.fnt");
    Db_SkyColor = oldSkyColor;

    delete pScreen;

    return return_value;
}

/**
 * Construct the level-select screen: background, button prompts, skater names,
 * globe, level name, video preview and goal image.
 *
 * Career mode also adds the career element and shows one skater name; a
 * two-player game shows both players' skaters.
 */
LevelSelectScreen::LevelSelectScreen()
    : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mBackground = new Sprite2("s2bgd3.bmp", 1, 0, 0);

    // Nothing is done with this font.
    FontManager::GetFont("mainf.fnt");
    mFont2 = *FontManager::GetFont("s2font2.fnt");

    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;
    mFont2.SpaceY = 0;
    mFont2.Scale = NormalTextScale;

    PromptScreenElement *pPromptElement[3];
    pPromptElement[0] = new PromptScreenElement(
        "s2prmpt4.bmp", "select", &mFont2, 115, PromptY, StartAtHome, HiddenPromptY);
    pPromptElement[1] = new PromptScreenElement(
        "s2prmpt1.bmp", "accept", &mFont2, 228, PromptY, StartAtHome, HiddenPromptY);
    pPromptElement[2] = new PromptScreenElement(
        "s2prmpt2.bmp", "back", &mFont2, 333, PromptY, StartAtHome, HiddenPromptY);

    for (Sint32 i = 0; i < 3; i++)
    {
        addItem(pPromptElement[i]);
    }

    if (FrontEnd2_GameMode == GAME_CAREER)
    {
        ScreenElement *item = new CareerScreenElement(&mFont2, 244, 133, 512, 133);
        addItem(item);
    }

    if (FrontEnd2_GameMode == GAME_CAREER)
    {
        SkaterNameScreenElement *item2 = new SkaterNameScreenElement(false, ShownSkaterX, 119, EnteringSkaterX, 119);
        addItem(item2);
    }
    else if (FrontEnd2_TwoPlayer != 0)
    {
        SkaterNameScreenElement *item2 = new SkaterNameScreenElement(false, ShownSkaterX, 126, EnteringSkaterX, StartAtHome);
        addItem(item2);

        item2 = new SkaterNameScreenElement(true, ShownSkaterX, 180, EnteringSkaterX, StartAtHome);
        addItem(item2);
    }
    else
    {
        SkaterNameScreenElement *item2 = new SkaterNameScreenElement(false, ShownSkaterX, 180, EnteringSkaterX, 180);
        addItem(item2);
    }

    mpGlobe = new GlobeScreenElement(367, 70, StartAtHome, StartAtHome);
    addItem(mpGlobe);

    mpLevelName = new LevelNameScreenElement(56, 35, StartAtHome, StartAtHome);
    addItem(mpLevelName);

    mpVideo = new VideoScreenElement(61, 126, -128, 126);
    addItem(mpVideo);

    mpGoal = new GoalScreenElement(65, 46, StartAtHome, StartAtHome);
    addItem(mpGoal);
}

/**
 * Release the background sprite; the element list releases the child elements.
 */
LevelSelectScreen::~LevelSelectScreen()
{
    delete mBackground;
}

/**
 * Draw the child elements, then the full-screen background.
 */
void LevelSelectScreen::draw()
{
    ScreenElementList::draw(0, 0);
    mBackground->draw(0, 0, 1);
}

/**
 * Step the highlighted level when Left or Right is triggered on the first
 * controller, wrapping around the eight levels, and pass it to the child
 * elements.
 */
void LevelSelectScreen::update()
{
    if (Pad[0].Left.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE3, NormalSoundVolume, 0);
        Pad[0].Left.Triggered = 0;
        SelectedLevel--;
        if (SelectedLevel < 0)
        {
            SelectedLevel = LevelSelectLevelCount - 1;
        }

        mpLevelName->SetLevel(SelectedLevel);
        mpGlobe->SetLevel(SelectedLevel);
        mpVideo->SetLevel(SelectedLevel);
        mpGoal->SetLevel(SelectedLevel, 1);
    }

    if (Pad[0].Right.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE3, NormalSoundVolume, 0);
        Pad[0].Right.Triggered = 0;
        SelectedLevel++;
        if (SelectedLevel >= LevelSelectLevelCount)
        {
            SelectedLevel = 0;
        }

        mpLevelName->SetLevel(SelectedLevel);
        mpGlobe->SetLevel(SelectedLevel);
        mpVideo->SetLevel(SelectedLevel);
        mpGoal->SetLevel(SelectedLevel, 0);
    }

    ScreenElementList::update();
}

/** The level selection has nothing to do when its content changes. */
void LevelSelectScreen::refresh()
{
}

/**
 * Accept the highlighted level when X or Start is triggered, or back out when
 * Triangle is triggered.
 *
 * Only Marseille can be chosen. The other levels play the error sound and keep the
 * screen open.
 *
 * @param return_value Receives the selected level, or MENU_BACK when backing out.
 * @return True once a level is accepted or the player backs out.
 */
bool LevelSelectScreen::isDone(Sint32 *return_value)
{
    if (Pad[0].X.Triggered || Pad[0].Start.Triggered)
    {
        Pad[0].Start.Triggered = 0;
        Pad[0].X.Triggered = 0;
        if (Levels[SelectedLevel].STR != MarseillePreview)
        {
            SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
            return false;
        }
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        *return_value = SelectedLevel;
        return true;
    }
    if (Pad[0].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        *return_value = MENU_BACK;
        return true;
    }
    return false;
}

/**
 * Construct the portrait and name of player one's or player two's skater.
 *
 * Player two's element also shows the versus graphic beside the portrait.
 *
 * @param secondPlayer  True to show the second player's skater.
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
SkaterNameScreenElement::SkaterNameScreenElement(
    bool secondPlayer,
    Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mFont = *FontManager::GetFont("s2font1.fnt");

    mFont.JustX = JUST_RIGHT;
    mFont.JustY = JUST_BOTTOM;
    mFont.R = 128;
    mFont.G = 128;
    mFont.B = 128;
    mFont.Shadow = false;
    mFont.SpaceX = 0;
    mFont.SpaceY = 0;
    mFont.Scale = NormalTextScale;

    if (secondPlayer)
    {
        mpFace = new SpriteScreenElement(Stats[SelectedSkater2].PortraitName,
                0, -32, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        mpName = new TextScreenElement(Stats[SelectedSkater2].Name,
                &mFont, -2, 17, -2, -30);

        SpriteScreenElement *pElement = new SpriteScreenElement("s2versus.bmp",
                -76, -36, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        addItem(pElement);
    }
    else
    {
        mpFace = new SpriteScreenElement(Stats[SelectedSkater].PortraitName,
                0, -32, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
        mpName = new TextScreenElement(Stats[SelectedSkater].Name,
                &mFont, -2, 17, -2, -30);
    }

    addItem(mpFace);
    addItem(mpName);
}

/** The list of elements releases the picture and the names. */
SkaterNameScreenElement::~SkaterNameScreenElement()
{
}

/**
 * Load the globe model and crosshair and turn the globe to the highlighted
 * level.
 *
 * Also resets MikeCamera's rotation and position, sets the fogging parameters
 * and initializes the 3D renderer.
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
GlobeScreenElement::GlobeScreenElement(
    Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElement(homeX, homeY, screenX, screenY)
{
    mGlobeRegion = Spool_PSX("globe", FILE_PSX, 0, BIGHEAP);
    Spool_Sync();

    Item *pItemList = &mGlobeItem;
    pItemList->Flags = 0;
    pItemList->Inquiry = 0;
    pItemList->Position.vx = 0;
    pItemList->Position.vy = 0;
    pItemList->Position.vz = -80 * ONE;
    pItemList->Angles.vx = 0;
    pItemList->Angles.vy = 0;
    pItemList->Angles.vz = 0;
    pItemList->Frame = 0;
    pItemList->TintIndex = 0;
    pItemList->Anim = 0;
    pItemList->Model = 0;
    pItemList->Region = mGlobeRegion;
    pItemList->RGB = DefaultItemRGB;
    pItemList->NextItem = 0;

    M3dMaths_SetIdentityRotation(&MikeCamera->Transform);
    MikeCamera->Position.vx = 0;
    MikeCamera->Position.vy = 0;
    MikeCamera->Position.vz = -300;
    TransMatrix(&MikeCamera->Transform, &MikeCamera->Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    mpCrosshair = new Sprite2("s2crossh.bmp", 1, 0, 0);
    mpCrosshair->JustX = JUST_CENTER;
    mpCrosshair->JustY = JUST_CENTER;

    mGlobeRot = Levels[SelectedLevel].map_loc[0];
    mCrossY = Levels[SelectedLevel].map_loc[1];
    SetLevel(SelectedLevel);
}

/** Throw the globe's model away and release the crosshair. */
GlobeScreenElement::~GlobeScreenElement()
{
    ClearRegion(mGlobeRegion, 1, 0);
    PSXRegion[mGlobeRegion].Filename[0] = 0;
    delete mpCrosshair;
}

/**
 * Turn the globe and move the crosshair a quarter of the way to the level.
 *
 * The globe turns the shorter way around, and its angle stays within one turn.
 */
void GlobeScreenElement::update()
{
    Sint32 diff = mTargetGlobeRot - mGlobeRot;

    mGlobeItem.Angles.vy = mGlobeRot;

    if (diff > HalfTurn)
    {
        mTargetGlobeRot -= FullTurn;
        diff -= FullTurn;
    }
    else if (diff < -HalfTurn)
    {
        mTargetGlobeRot += FullTurn;
        diff += FullTurn;
    }

    if (diff >= -SnapDistance && diff <= SnapDistance)
    {
        mGlobeRot = mTargetGlobeRot;
    }
    mGlobeRot += diff >> 2;

    if (mGlobeRot < 0)
    {
        mGlobeRot += FullTurn;
        mTargetGlobeRot += FullTurn;
    }
    if (mGlobeRot >= FullTurn)
    {
        mGlobeRot -= FullTurn;
        mTargetGlobeRot -= FullTurn;
    }

    diff = mTargetCrossY - mCrossY;
    if (diff >= -SnapDistance && diff <= SnapDistance)
    {
        mCrossY = mTargetCrossY;
    }
    mCrossY += diff >> 2;
    ScreenElement::update();
}

/**
 * Render the globe into a 130 by 80 viewport centered on the element, then draw
 * the crosshair at its current height.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void GlobeScreenElement::draw(Sint32 x, Sint32 y)
{
    pViewport->xL = mScreenX + x - GlobeHalfWidth;
    pViewport->yT = mScreenY + y - GlobeHalfHeight;
    pViewport->xR = mScreenX + x + GlobeHalfWidth;
    pViewport->yB = mScreenY + y + GlobeHalfHeight;

    M3d_RenderSetup(MikeCamera, pViewport, pDoubleBuffer->OrderingTable);
    M3d_Render(&mGlobeItem);
    M3d_RenderCleanup();
    mpCrosshair->draw(mScreenX + x, mScreenY + mCrossY + y, 0);
}

/**
 * Turn the globe to another level.
 *
 * @param level Level that the crosshair is to point at.
 */
void GlobeScreenElement::SetLevel(Sint32 level)
{
    mTargetGlobeRot = Levels[level].map_loc[0];
    mTargetCrossY = Levels[level].map_loc[1];
}

/**
 * Construct the park/city label pair and initialize its two local font styles.
 *
 * The park name is right-justified and the city name left-justified; both
 * start off screen and slide in to show the highlighted level.
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
LevelNameScreenElement::LevelNameScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mFont1 = *FontManager::GetFont("s2font1.fnt");

    mFont1.JustX = JUST_RIGHT;
    mFont1.JustY = JUST_BASELINE;
    mFont1.R = 128;
    mFont1.G = 128;
    mFont1.B = 128;
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = NormalTextScale;
    mFont2 = mFont1;

    mFont2.JustX = JUST_LEFT;
    mSpacing = 20;

    mpPark = new NameScreenElement(Levels[SelectedLevel].pLevelName, &mFont1,
            HiddenParkX, 0, StartAtHome, StartAtHome);
    mpCity = new NameScreenElement(Levels[SelectedLevel].pCityName, &mFont2,
            HiddenCityX, 0, StartAtHome, StartAtHome);

    mOriginalHomeX = mHomeX;
    addItem(mpPark);
    addItem(mpCity);
    SetLevel(SelectedLevel);
}

/** The list of elements releases both names. */
LevelNameScreenElement::~LevelNameScreenElement()
{
}

/**
 * Start the level-name transition to another level.
 *
 * Records the target level, and sends the park and city labels back to
 * their homes off the screen; update shows the new names once both labels are
 * there.
 *
 * @param level Level whose park/city labels should be displayed.
 */
void LevelNameScreenElement::SetLevel(Sint32 level)
{
    mTargetLevel = level;
    mState = NAMES_LEAVE;
    mpPark->mHomeX = HiddenParkX;
    mpCity->mHomeX = HiddenCityX;
}

/**
 * Advance the level-name transition.
 *
 * First both labels reach their homes off the screen. Then they get the new
 * park and city names and homes mSpacing apart either side of the element, and
 * the element moves so that the park name starts at its original X.
 */
void LevelNameScreenElement::update()
{
    ScreenElementList::update();

    switch (mState)
    {
    case NAMES_ENTER:
        mLevel = mTargetLevel;
        mpPark->mHomeX = -mSpacing >> 1;
        mpCity->mHomeX = mSpacing >> 1;

        mpPark->setString(Levels[mLevel].pLevelName);
        mpCity->setString(Levels[mLevel].pCityName);

        mScreenX = mHomeX = mOriginalHomeX + mpPark->width() + (mSpacing >> 1);
        mState = NAMES_STILL;
        break;

    case NAMES_LEAVE:
        if (mpCity->mAtHome && mpPark->mAtHome)
        {
            mState = NAMES_ENTER;
        }
        break;
    }
}

/**
 * Construct a sliding text label for a park or city name.
 *
 * @param pString  Text to show.
 * @param pFont  Font the text is drawn with.
 * @param homeX  X the label eases toward and rests at.
 * @param homeY  Y the label eases toward and rests at.
 * @param screenX  X the label starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the label starts at, or StartAtHome to start at homeY.
 */
NameScreenElement::NameScreenElement(
    char *pString, Font *pFont,
    Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : TextScreenElement(pString, pFont, homeX, homeY, screenX, screenY)
{
}

/** Destroy the text. */
NameScreenElement::~NameScreenElement()
{
}

/**
 * Move the label half of the remaining way toward its home position, snapping
 * home within one pixel, and record whether it is home.
 *
 * While mDelay is positive it only counts the delay down.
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
        Sint32 add = distX >> 1;
        mScreenX += add;
    }

    Sint32 distY = mHomeY - mScreenY;
    if (distY >= -1 && distY <= 1)
    {
        mScreenY = mHomeY;
    }
    else
    {
        Sint32 add = distY >> 1;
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
 * Load the still pictures and make room for the video.
 *
 * Marseille has a picture of its own and the other levels share one. The video
 * gets an area of its size in video memory and a textured rectangle
 * that shows it.
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
VideoScreenElement::VideoScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mVideoSprite[0] = new Sprite2("mar.bmp", 1, 0, 0);
    mVideoSprite[1] = new Sprite2("levna.bmp", 1, 0, 0);

    SpriteScreenElement *item = new SpriteScreenElement("s2win5.bmp",
            0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    addItem(item);

    mVideoW = VideoWidth;
    mVideoH = VideoHeight;
    Pack_Pack(PackInPage, VideoWidth, VideoHeight, &mVideoVramX, &mVideoVramY, 16, PackAnywhere, 0);

    mVideoPoly = (POLY_FT4 *)Mem_New(sizeof(POLY_FT4), BIGHEAP, 1);
    setPolyFT4(mVideoPoly);
    setRGB0(mVideoPoly, 128, 128, 128);
    setUVWH(mVideoPoly, mVideoVramX & (PageWidth - 1), mVideoVramY & (PageSize - 1), mVideoW, mVideoH);
    setSemiTrans(mVideoPoly, 0);
    setShadeTex(mVideoPoly, 0);
    mVideoPoly->tpage = getTPage(Texture16Bit, TransAverage, mVideoVramX, mVideoVramY);

    mLevel = SelectedLevel;
    mNewLevel = NoNewLevel;
    mState = INITIALIZE_VIDEO;
    mCount = 32;
    mVideoOffsX = 10;
    mVideoOffsY = 19;
}

/**
 * Release the still images, the video quad and the video's VRAM area.
 */
VideoScreenElement::~VideoScreenElement()
{
    delete mVideoSprite[0];
    delete mVideoSprite[1];
    Mem_Delete(mVideoPoly);
    Pack_Unpack(mVideoVramX, mVideoVramY);
}

/**
 * Draw the video, or the still picture of the level while none plays, and the
 * window around it.
 *
 * Two frames after a video has started, the still picture is copied from the
 * screen into the area of the video, so that it stays until the first picture
 * of the video.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void VideoScreenElement::draw(Sint32 x, Sint32 y)
{
    Sint32 video_x = mScreenX + x + mVideoOffsX;
    Sint32 video_y = mScreenY + y + mVideoOffsY;

    if (mState == PLAYING_VIDEO || mState == STOPPING_VIDEO)
    {
        setXYWH(mVideoPoly, video_x, video_y, mVideoW, mVideoH);
        addPrim(pDoubleBuffer->PanelOT, mVideoPoly);
    }
    else if (Levels[mLevel].STR == MarseillePreview)
    {
        mVideoSprite[0]->draw(video_x, video_y, 0);
    }
    else
    {
        mVideoSprite[1]->draw(video_x, video_y, 0);
    }

    if (mState == SWITCHING_TO_VIDEO_DISPLAY && mCount == 0)
    {
        RECT r;
        r.x = video_x;
        r.y = pDoubleBuffer->Top + video_y;
        r.w = mVideoW;
        r.h = mVideoH;
        MoveImage(&r, mVideoVramX, mVideoVramY);
        mState = PLAYING_VIDEO;
    }

    ScreenElementList::draw(x, y);
}

/**
 * Start, play and stop the video.
 *
 * The video starts once the pictures of the levels have loaded. After two frames
 * it is shown and plays until another level is chosen; then it stops and that
 * level's video starts.
 */
void VideoScreenElement::update()
{
    switch (mState)
    {
    case INITIALIZE_VIDEO:
        if (mCount == 0 || --mCount == 0)
        {
            if (Spooler::SpoolMgr->IsSetDone())
            {
                mState = STARTING_VIDEO;
            }
        }
        break;
    case STARTING_VIDEO:
        if (Levels[mLevel].STR)
        {
            GameFMV_SetStartTrack(Levels[mLevel].STR);
            GameFMV_StartX = mVideoVramX;
            GameFMV_EndX = mVideoVramX + mVideoW;
            GameFMV_StartY = mVideoVramY;
            GameFMV_StartFMV(1);
        }
        mState = SWITCHING_TO_VIDEO_DISPLAY;
        mCount = 2;
        break;
    case SWITCHING_TO_VIDEO_DISPLAY:
        mCount--;
        break;
    case PLAYING_VIDEO:
        GameFMV_SyncFMV(1);
        if (mNewLevel != NoNewLevel)
        {
            mState = STOPPING_VIDEO;
        }
        break;
    case STOPPING_VIDEO:
        if (Levels[mLevel].STR)
        {
            GameFMV_StopFMV();
        }
        mLevel = mNewLevel;
        mNewLevel = NoNewLevel;
        mState = STARTING_VIDEO;
        break;
    }
    ScreenElementList::update();
}

/**
 * Show another level.
 *
 * @param level Level whose movie comes next.
 */
void VideoScreenElement::SetLevel(Sint32 level)
{
    mNewLevel = level;
}

/**
 * Make a picture for each of the eight levels and start to load them.
 *
 * Every picture starts as s2levl00.bmp, and only that of the highlighted level
 * goes into video memory. The pictures of the levels, s2levl01.bmp and on, are
 * loaded in the order in which the player is likely to reach them.
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
GoalScreenElement::GoalScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY)
    : ScreenElement(homeX, homeY, screenX, screenY)
{
    Uint8 *bmpBuf = (Uint8 *)Mem_New(FileIO_Open("s2levl00.bmp"), BIGHEAP, 1);
    FileIO_Load(bmpBuf);
    FileIO_Sync();

    for (Sint32 i = 0; i < LevelSelectLevelCount; i++)
    {
        mpSprite[i] = new Sprite2(bmpBuf, 0, 0, 0);
        mpSprite[i]->JustX = JUST_CENTER;
        mpSprite[i]->JustY = JUST_CENTER;
    }

    Mem_Delete(bmpBuf);

    mLevel = SelectedLevel;
    mpSprite[mLevel]->pack();
    mW = mpSprite[mLevel]->screenWidth();
    mH = mpSprite[mLevel]->screenHeight();
    mGoalOffsX = mW >> 1;
    mGoalOffsY = mH >> 1;
    mState = STOPPED;
    mTargetLevel = NoNewLevel;
    mFreeLastCount = 0;

    Spooler::SpoolMgr->Reset();

    Sint32 order[LevelSelectLevelCount];
    Spooler::OrderHelper(order, LevelSelectLevelCount, SelectedLevel);

    char name[16];
    for (Sint32 i = 0; i < LevelSelectLevelCount; i++)
    {
        Sint32 num = order[i];
        sprintf(name, "s2levl0%d.bmp", num % 9 + 1);
        mSpoolID[num] = Spooler::SpoolMgr->AddFile(name, 0);
    }

    Spooler::SpoolMgr->Spooool();
}

/**
 * Destroy the pictures and stop loading.
 */
GoalScreenElement::~GoalScreenElement()
{
    for (Sint32 i = 0; i < LevelSelectLevelCount; i++)
    {
        delete mpSprite[i];
    }
    Spooler::SpoolMgr->Reset();
}

/**
 * Take over the pictures that have loaded and change to another level.
 *
 * When a new level is asked for, the old picture grows and slides away faster
 * and faster. Two frames after it has left its box it is taken out of video
 * memory.
 */
void GoalScreenElement::update()
{
    Spooler::SpoolMgr->Update();

    for (Sint32 i = 0; i < LevelSelectLevelCount; i++)
    {
        if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i]))
        {
            Uint8 *theData = (Uint8 *)Spooler::SpoolMgr->GetFile(mSpoolID[i]);
            mpSprite[i]->setData(theData);
            Mem_Delete(theData);
        }
    }

    switch (mState)
    {
    case STOPPED:
        if (mTargetLevel != NoNewLevel)
        {
            mLastLevel = mLevel;
            mLevel = mTargetLevel;
            mTargetLevel = NoNewLevel;
            mpSprite[mLevel]->pack();
            mLeavingX = 0;
            mLeavingDir = mNextDir;
            mState = SWITCHING;
        }
        break;

    case SWITCHING:
    {
        mpSprite[mLastLevel]->Scale += 400;

        Sint32 scale_offs = ((mpSprite[mLastLevel]->Scale * mW) >> 13)
            + (mW >> 1);
        mLeavingX += mLeavingDir;

        if (mLeavingDir > 0)
        {
            mLeavingDir += (mLeavingDir >> 1) + 1;
        }
        else
        {
            mLeavingDir += (mLeavingDir >> 1) - 1;
        }

        if (scale_offs < mLeavingX || mLeavingX < -scale_offs)
        {
            mFreeLastCount = 2;
            mState = WAIT_FOR_UNPACK;
        }
        break;
    }

    case WAIT_FOR_UNPACK:
        if (mFreeLastCount != 0)
        {
            mFreeLastCount--;
            if (mFreeLastCount == 0)
            {
                mpSprite[mLastLevel]->Scale = ONE;
                mpSprite[mLastLevel]->unpack();
                mState = STOPPED;
            }
        }
        break;
    }

    ScreenElement::update();
}

/**
 * Draw the picture of the level, and the old one while it slides away.
 *
 * What is added later is drawn first: the pictures are clipped to the element's own
 * area, and what follows them has the whole frame buffer again.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void GoalScreenElement::draw(Sint32 x, Sint32 y)
{
    SetClippingBox2(0, 0, SCREENWIDTH, DbFrameBufferHeight);
    if (mState == SWITCHING)
    {
        mpSprite[mLastLevel]->draw(mScreenX + x + mGoalOffsX + mLeavingX,
                                   mScreenY + y + mGoalOffsY, 0);
    }
    mpSprite[mLevel]->draw(mScreenX + x + mGoalOffsX, mScreenY + y + mGoalOffsY, 0);
    SetClippingBox2(mScreenX + x, mScreenY + y, mW, mH);
}

/**
 * Show another level; nothing happens when it is already shown.
 *
 * @param level Level whose picture comes next.
 * @param dir Where the present picture flies to: 1 to the right, 0 to the left.
 */
void GoalScreenElement::SetLevel(Sint32 level, Sint32 dir)
{
    if (level != mLevel)
    {
        mNextDir = dir * 2 - 1;
        mTargetLevel = level;
    }
}
