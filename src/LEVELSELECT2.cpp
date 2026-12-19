// LEVELSELECT2.cpp -- Level select screen and its skater-name, globe, level-name, video and goal screen elements
// Object: LEVELSELECT2.CPP, text 0x8007FC88-0x80081FCC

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

// Systems used by the level-selection screen.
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
#include "M3DINIT.h"
#include "MAIN.h"
#include "RFRONT.h"
#include "PACK.h"
#include "UTILS.h"
#include <STDIO.H>
#include "PROMPTSCREENELEMENT.h"
#include "CAREERSCREENELEMENT.h"
#include "PDOUBLEBUFFER.h"

// Forward declarations.
struct CBit;
struct CGlow;
struct CSpecialDisplay;
struct CFlatBit;
struct Font;
struct TextEffect;
struct FontManager;
struct RailPoint;
struct SCardHead;
struct SCamera;
struct STexWibVertInfo;
struct SViewport;
struct SColCache;
struct SLineInfo;
struct STexWibItemInfo;
struct SBlockHeader;
struct ControllerData;
struct SDoubleBuffer;

struct GoalScreenElement;
struct GlobeScreenElement;
struct LevelNameScreenElement;
struct LevelSelectScreen;
struct NameScreenElement;
struct PromptScreenElement;
struct CareerScreenElement;
struct SkaterNameScreenElement;
struct SlicedImage2;
struct Sprite2;
struct VideoScreenElement;

// Types

/** Complete level-selection screen and its child elements. */
struct LevelSelectScreen : ScreenElementList {
    LevelSelectScreen();
    ~LevelSelectScreen();
    void draw();
    void update();
    void refresh();
    bool isDone(int *return_value);

    struct LevelNameScreenElement *mpLevelName;
    struct GlobeScreenElement *mpGlobe;
    struct VideoScreenElement *mpVideo;
    struct GoalScreenElement *mpGoal;
    struct Sprite2 *mBackground;
    Font mFont1;
    Font mFont2;
};

/** One- or two-player skater portrait/name row. */
struct SkaterNameScreenElement : ScreenElementList {
    SkaterNameScreenElement(bool secondPlayer,
                            int homeX, int homeY, int screenX, int screenY);
    ~SkaterNameScreenElement();

    struct SpriteScreenElement *mpFace;
    struct TextScreenElement *mpName;
    Font mFont;
};

/** Globe preview and its crosshair overlay. */
struct GlobeScreenElement : ScreenElement {
    GlobeScreenElement(int, int, int, int);
    ~GlobeScreenElement();
    void SetLevel(int level);
    void draw(int x, int y);
    void update();

    struct Item mGlobeItem;
    int mGlobeRegion;
    struct Sprite2 *mpCrosshair;
    int mCrossY;
    int mTargetCrossY;
    int mGlobeRot;
    int mTargetGlobeRot;
};

/** Composite park/city label with its two local fonts. */
struct LevelNameScreenElement : ScreenElementList {
    LevelNameScreenElement(int, int, int, int);
    ~LevelNameScreenElement();
    void SetLevel(int level);
    void update();

    struct TextScreenElement *mpPark;
    struct TextScreenElement *mpCity;
    Font mFont1;
    Font mFont2;
    int mOriginalHomeX;
    int mSpacing;
    int mLevel;
    int mTargetLevel;
    int mState;
};

/** Animated text row used by the level and city labels. */
struct NameScreenElement : TextScreenElement {
    NameScreenElement(char *, Font *, int, int, int, int);
    ~NameScreenElement();
    void update();
};

/** Video preview, mask sprites, playback state, and textured quad. */
struct VideoScreenElement : ScreenElementList {
    VideoScreenElement(int homeX, int homeY, int screenX, int screenY);
    ~VideoScreenElement();
    void SetLevel(int level);
    void draw(int x, int y);
    void update();

    int mLevel;
    int mNewLevel;
    int mState;
    int mCount;
    int mVideoVramX;
    int mVideoVramY;
    int mVideoW;
    int mVideoH;
    POLY_FT4 *mVideoPoly;
    struct Sprite2 (*mVideoSprite[2]);
    int mVideoOffsX;
    int mVideoOffsY;
};

/** Goal selector and its eight streamed goal-image sprites. */
struct GoalScreenElement : ScreenElement {
    GoalScreenElement(int, int, int, int);
    ~GoalScreenElement();
    void SetLevel(int level, int dir);
    void draw(int x, int y);
    void update();

    int mW;
    int mH;
    int mState;
    int mLevel;
    int mLastLevel;
    int mTargetLevel;
    int mFreeLastCount;
    struct Sprite2 (*mpSprite[15]);
    int mSpoolID[15];
    int mGoalOffsX;
    int mGoalOffsY;
    int mLeavingX;
    int mLeavingDir;
    int mNextDir;
};

enum {
    LevelSelectLevelCount = 8,
};

/** Globe preview viewport and the pointer to it. */
static SViewport CreateViewport1 = {
    342, 120, 171, 0,
    10, 30000, 3413, 0,
    0, 0,
};
static SViewport *pViewport = &CreateViewport1;

/** Level currently highlighted on the level-select screen. */
static int SelectedLevel = 0;

// Externals

/**
 * Return the low 16 bits of a screen coordinate.
 *
 * @param value  Screen coordinate held in an int.
 * @return The coordinate's low 16 bits.
 */
static inline Uint16 LevelSelect_LowHalf(const int &value)
{
    return value;
}

// Functions

/**
 * Run the level-select frame loop and return the player's choice.
 *
 * Loads the four screen fonts for the screen's lifetime and blanks the sky
 * colour while it runs.
 *
 * Address:   0x8007FC88
 * LevelSelect2_Main(void)
 *
 * @return Index of the accepted level, or -1 when the player backs out.
 */
int LevelSelect2_Main(void)
{
    unsigned int oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();
    FontManager::LoadFont(
        "mainf.fnt");
    FontManager::LoadFont(
        "s2font2.fnt");
    FontManager::LoadFont(
        "s2font1.fnt");
    FontManager::LoadFont(
        "ingame1.fnt");

    LevelSelectScreen *pScreen = new LevelSelectScreen;

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    int return_value = -1;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        if (pScreen->isDone(&return_value) != 0)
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
        while (Vblanks < GStartTime + 2u)
        {
        }
        Db_DisplayDraw();
        PollHost();
    }

    FontManager::UnloadFont(
        "mainf.fnt");
    FontManager::UnloadFont(
        "s2font2.fnt");
    FontManager::UnloadFont(
        "s2font1.fnt");
    FontManager::UnloadFont(
        "ingame1.fnt");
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
 *
 * Address:   0x8007FE74
 * LevelSelectScreen::LevelSelectScreen(void)
 */
LevelSelectScreen::LevelSelectScreen()
    : ScreenElementList(0, 0, -1, -1)
{

    Sprite2 *sprite = new Sprite2(
        "s2bgd3.bmp",
        1, 0, 0);
    mBackground = sprite;

    FontManager::GetFont(
        "mainf.fnt");
    Font *sourceFont = FontManager::GetFont(
        "s2font2.fnt");
    mFont2 = *sourceFont;

    mFont2.JustX = 0;
    mFont2.JustY = 3;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;
    mFont2.SpaceY = 0;
    mFont2.Scale = 0x1000;

    PromptScreenElement *pPromptElement[3];
    PromptScreenElement *item = new PromptScreenElement(
        "s2prmpt4.bmp",
        "select",
        &mFont2, 115, 220, -1, 260);
    pPromptElement[0] = item;

    item = new PromptScreenElement(
        "s2prmpt1.bmp",
        "accept",
        &mFont2, 228, 220, -1, 260);
    pPromptElement[1] = item;

    item = new PromptScreenElement(
        "s2prmpt2.bmp",
        "back",
        &mFont2, 333, 220, -1, 260);
    pPromptElement[2] = item;

    int i = 0;
    do
    {
        addItem(
            pPromptElement[i]);
        i++;
    } while (i < 3);

    if (FrontEnd2_GameMode == 1)
    {
        CareerScreenElement *item = new CareerScreenElement(&mFont2, 244, 133, 512, 133);
        addItem(
            item);
    }

    if (FrontEnd2_GameMode == 1)
    {
        SkaterNameScreenElement *item2 = new SkaterNameScreenElement(false, 427, 119, 640, 119);
        addItem(item2);
    }
    else if (FrontEnd2_TwoPlayer != 0)
    {
        SkaterNameScreenElement *item2 = new SkaterNameScreenElement(false, 427, 126, 640, -1);
        addItem(item2);

        item2 = new SkaterNameScreenElement(true, 427, 180, 640, -1);
        addItem(item2);
    }
    else
    {
        SkaterNameScreenElement *item2 = new SkaterNameScreenElement(false, 427, 180, 640, 180);
        addItem(item2);
    }

    {
        GlobeScreenElement *item = new GlobeScreenElement(367, 70, -1, -1);
        mpGlobe = item;
        addItem(item);
    }

    {
        LevelNameScreenElement *item = new LevelNameScreenElement(56, 35, -1, -1);
        mpLevelName = item;
        addItem(item);
    }

    {
        VideoScreenElement *item = new VideoScreenElement(61, 126, -128, 126);
        mpVideo = item;
        addItem(item);
    }

    {
        GoalScreenElement *item = new GoalScreenElement(65, 46, -1, -1);
        mpGoal = item;
        addItem(item);
    }
}

/**
 * Release the background sprite; the element list releases the child elements.
 *
 * Address:   0x800802DC
 * LevelSelectScreen::~LevelSelectScreen()
 */
LevelSelectScreen::~LevelSelectScreen()
{
    delete mBackground;
}

/**
 * Draw the child elements, then the full-screen background.
 *
 * Address:   0x8008036C
 * LevelSelectScreen::draw(void)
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
 *
 * Address:   0x800803B8
 * LevelSelectScreen::update(void)
 */
void LevelSelectScreen::update()
{
    if (Pad[0].Left.Triggered != 0)
    {
        SFX_PlayX(234, 0x2000, 0);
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

    if (Pad[0].Right.Triggered != 0)
    {
        SFX_PlayX(234, 0x2000, 0);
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

/**
 * Refresh hook for the level-select screen; does nothing.
 *
 * Address:   0x800804EC
 * LevelSelectScreen::refresh(void)
 */
void LevelSelectScreen::refresh()
{
}

/**
 * Accept the highlighted level when X or Start is triggered, or back out when
 * Triangle is triggered.
 *
 * A level whose STR entry is not -27 is refused with the error sound and the
 * screen stays open.
 *
 * Address:   0x800804F4
 * LevelSelectScreen::isDone(int *)
 *
 * @param return_value Receives the selected level, or -1 when backing out.
 * @return True once a level is accepted or the player backs out.
 */
bool LevelSelectScreen::isDone(int *return_value)
{
    if (Pad[0].X.Triggered != 0 || Pad[0].Start.Triggered != 0)
    {
        Pad[0].Start.Triggered = 0;
        Pad[0].X.Triggered = 0;
        int sel = SelectedLevel;
        signed char field = Levels[sel].STR;
        if (field != -27)
        {
            SFX_PlayX(146, 0x2000, 0);
            return false;
        }
        SFX_PlayX(145, 0x2000, 0);
        *return_value = SelectedLevel;
        return true;
    }
    if (Pad[0].Triangle.Triggered != 0)
    {
        SFX_PlayX(147, 0x2000, 0);
        Pad[0].Triangle.Triggered = 0;
        *return_value = -1;
        return true;
    }
    return false;
}

/**
 * Construct the portrait and name of player one's or player two's skater.
 *
 * Player two's element also shows the versus graphic beside the portrait.
 *
 * Address:   0x800805E0
 * SkaterNameScreenElement::SkaterNameScreenElement(bool, int, int, int, int)
 *
 * @param secondPlayer  True to show the second player's skater.
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or -1 to start at homeX.
 * @param screenY  Y the element starts at, or -1 to start at homeY.
 */
SkaterNameScreenElement::SkaterNameScreenElement(
    bool secondPlayer,
    int homeX, int homeY, int screenX, int screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{
    Font *font = &mFont;

    Font *sourceFont = FontManager::GetFont(
        "s2font1.fnt");
    mFont = *sourceFont;

    mFont.JustX = 2;
    mFont.JustY = 2;
    mFont.R = 128;
    mFont.G = 128;
    mFont.B = 128;
    mFont.Shadow = false;
    mFont.SpaceX = 0;
    mFont.SpaceY = 0;
    mFont.Scale = 0x1000;

    if (secondPlayer)
    {
        SpriteScreenElement *pElement = new SpriteScreenElement(Stats[SelectedSkater2].PortraitName,
                0, -32, -1, -1, 0, 0);
        mpFace = pElement;

        TextScreenElement *name = new TextScreenElement(Stats[SelectedSkater2].Name,
                font, -2, 17, -2, -30);
        mpName = name;

        SpriteScreenElement *versus = new SpriteScreenElement("s2versus.bmp",
                -76, -36, -1, -1, 0, 0);
        addItem(versus);
    }
    else
    {
        SpriteScreenElement *pElement = new SpriteScreenElement(Stats[SelectedSkater].PortraitName,
                0, -32, -1, -1, 0, 0);
        mpFace = pElement;

        TextScreenElement *name = new TextScreenElement(Stats[SelectedSkater].Name,
                font, -2, 17, -2, -30);
        mpName = name;
    }

    addItem(mpFace);
    addItem(mpName);
}

/**
 * Destroy the skater portrait and name; the element list releases both.
 *
 * Address:   0x800808D8
 * SkaterNameScreenElement::~SkaterNameScreenElement()
 */
SkaterNameScreenElement::~SkaterNameScreenElement()
{
}

/**
 * Load the globe model and crosshair and turn the globe to the highlighted
 * level.
 *
 * Also resets MikeCamera's rotation and position, sets the fogging parameters
 * and initialises the 3D renderer.
 *
 * Address:   0x8008093C
 * GlobeScreenElement::GlobeScreenElement(int, int, int, int)
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or -1 to start at homeX.
 * @param screenY  Y the element starts at, or -1 to start at homeY.
 */
GlobeScreenElement::GlobeScreenElement(
    int homeX, int homeY, int screenX, int screenY)
    : ScreenElement(homeX, homeY, screenX, screenY)
{

    mGlobeRegion = Spool_PSX("globe", 0, 0, 1);
    Spool_Sync();

    Item *pItemList = &mGlobeItem;
    pItemList->Flags = 0;
    pItemList->Inquiry = 0;
    pItemList->Position.vx = 0;
    pItemList->Position.vy = 0;
    pItemList->Position.vz = -0x50000;
    pItemList->Angles.vx = 0;
    pItemList->Angles.vy = 0;
    pItemList->Angles.vz = 0;
    pItemList->Frame = 0;
    pItemList->TintIndex = 0;
    pItemList->Anim = 0;
    pItemList->Model = 0;
    pItemList->Region = mGlobeRegion;
    pItemList->RGB = 0xFF00;
    pItemList->NextItem = 0;

    M3dMaths_SetIdentityRotation(
        &MikeCamera->Transform);
    MikeCamera->Position.vx = 0;
    MikeCamera->Position.vy = 0;
    MikeCamera->Position.vz = -300;
    TransMatrix(
        &MikeCamera->Transform,
        &MikeCamera->Position);
    M3dInit_SetFoggingParams(10, 6000, 0x800);
    M3dInit_InitAtStart();

    Sprite2 *crosshair = new Sprite2(
        "s2crossh.bmp",
        1, 0, 0);
    mpCrosshair = crosshair;
    crosshair->JustX = 1;
    mpCrosshair->JustY = 1;

    int level = SelectedLevel;
    mGlobeRot = Levels[level].map_loc[0];
    mCrossY = Levels[level].map_loc[1];
    SetLevel(level);
}

/**
 * Clear the globe model's region and release the crosshair sprite.
 *
 * Address:   0x80080AB0
 * GlobeScreenElement::~GlobeScreenElement()
 */
GlobeScreenElement::~GlobeScreenElement()
{
    ClearRegion(mGlobeRegion, 1, 0);
    PSXRegion[mGlobeRegion].Filename[0] = 0;
    delete mpCrosshair;

}

/**
 * Ease the globe rotation and crosshair toward their selected-level targets.
 *
 * Address:   0x80080B58
 * GlobeScreenElement::update(void)
 */
void GlobeScreenElement::update()
{
    enum { FullTurn = 4096, HalfTurn = FullTurn / 2 };
    int diff = mTargetGlobeRot - mGlobeRot;

    mGlobeItem.Angles.vy = mGlobeRot;

    if (diff > HalfTurn)
    {
        mTargetGlobeRot = mTargetGlobeRot - FullTurn;
        diff -= FullTurn;
    }
    else if (diff < -HalfTurn)
    {
        mTargetGlobeRot = mTargetGlobeRot + FullTurn;
        diff += FullTurn;
    }

    if (diff >= -3 && diff <= 3)
    {
        mGlobeRot = mTargetGlobeRot;
    }

    int currentRotation = mGlobeRot + (diff >> 2);
    mGlobeRot = currentRotation;
    if (currentRotation < 0)
    {
        mGlobeRot = currentRotation + FullTurn;
        mTargetGlobeRot = mTargetGlobeRot + FullTurn;
    }

    currentRotation = mGlobeRot;
    if (currentRotation >= FullTurn)
    {
        mGlobeRot = currentRotation - FullTurn;
        mTargetGlobeRot = mTargetGlobeRot - FullTurn;
    }

    int crossY = mCrossY;
    int targetCrossY = mTargetCrossY;
    int crossDelta = targetCrossY - crossY;
    if (crossDelta >= -3 && crossDelta <= 3)
    {
        mCrossY = targetCrossY;
        crossY = targetCrossY;
    }
    int crossStep = crossDelta >> 2;
    mCrossY = crossY + crossStep;
    ScreenElement::update();
}

/**
 * Render the globe into a 130 by 80 viewport centred on the element, then draw
 * the crosshair at its current height.
 *
 * Address:   0x80080C54
 * GlobeScreenElement::draw(int, int)
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void GlobeScreenElement::draw(int x, int y)
{
    SViewport *vp = pViewport;

    Uint16 cx1 = LevelSelect_LowHalf(mScreenX);
    vp->xL = (Sint16)(cx1 + x - 65);

    Uint16 cy1 = LevelSelect_LowHalf(mScreenY);
    vp->yT = (Sint16)(cy1 + y - 40);

    Uint16 cx2 = LevelSelect_LowHalf(mScreenX);
    vp->xR = (Sint16)(cx2 + x + 65);

    Uint16 cy2 = LevelSelect_LowHalf(mScreenY);
    SDoubleBuffer *db = pDoubleBuffer;
    vp->yB = (Sint16)(cy2 + y + 40);

    unsigned int *ot = db->OrderingTable;
    M3d_RenderSetup(MikeCamera, vp, ot);
    M3d_Render(&mGlobeItem);
    M3d_RenderCleanup();
    Sprite2 *obj = mpCrosshair;
    int a1 = mScreenX;
    int a2 = mScreenY;
    int crossY = mCrossY;
    obj->draw(a1 + x, a2 + crossY + y, 0);
}

/**
 * Set the globe's target rotation and crosshair Y from the level's map location.
 *
 * Address:   0x80080D2C
 * GlobeScreenElement::SetLevel(int)
 *
 * @param level Level whose globe rotation and crosshair target should be used.
 */
void GlobeScreenElement::SetLevel(int level)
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
 * Address:   0x80080D64
 * LevelNameScreenElement::LevelNameScreenElement(int, int, int, int)
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or -1 to start at homeX.
 * @param screenY  Y the element starts at, or -1 to start at homeY.
 */
LevelNameScreenElement::LevelNameScreenElement(int homeX, int homeY, int screenX, int screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{

    Font *sourceFont = FontManager::GetFont(
        "s2font1.fnt");
    mFont1 = *sourceFont;

    mFont1.JustX = 2;
    mFont1.JustY = 3;
    mFont1.R = 128;
    mFont1.G = 128;
    mFont1.B = 128;
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = 0x1000;
    mFont2 = mFont1;

    mFont2.JustX = 0;
    mSpacing = 20;

    NameScreenElement *park = new NameScreenElement(Levels[SelectedLevel].pLevelName, &mFont1,
            -262, 0, -1, -1);
    mpPark = park;

    NameScreenElement *city = new NameScreenElement(Levels[SelectedLevel].pCityName, &mFont2,
            522, 0, -1, -1);
    mpCity = city;

    mOriginalHomeX = mHomeX;
    addItem(mpPark);
    addItem(mpCity);
    SetLevel(SelectedLevel);

}

/**
 * Destroy the level-name element; the element list releases both labels.
 *
 * Address:   0x80080F88
 * LevelNameScreenElement::~LevelNameScreenElement()
 */
LevelNameScreenElement::~LevelNameScreenElement()
{

}

/**
 * Start the level-name transition to another level.
 *
 * Records the target level, enters state 2 and sends the park and city labels
 * back to their off-screen home X positions (-262 and 522); update shows the
 * new names once both labels are home.
 *
 * Address:   0x80080FF8
 * LevelNameScreenElement::SetLevel(int)
 *
 * @param level Level whose park/city labels should be displayed.
 */
void LevelNameScreenElement::SetLevel(int level)
{
    mTargetLevel = level;
    mState = 2;
    mpPark->mHomeX = -262;
    mpCity->mHomeX = 522;
}

/**
 * Advance the level-name transition.
 *
 * State 2 waits for both labels to reach their off-screen homes. State 0 then
 * sets the new park and city names, gives the labels homes mSpacing apart
 * either side of the element, and moves the element so that the park name
 * starts at the element's original X. State 1 is idle.
 *
 * Address:   0x80081020
 * LevelNameScreenElement::update(void)
 */
void LevelNameScreenElement::update()
{
    ScreenElementList::update();

    switch (mState)
    {
    case 0:
        mLevel = mTargetLevel;
        mpPark->mHomeX = (-mSpacing) >> 1;
        mpCity->mHomeX = mSpacing >> 1;

        mpPark->setString(Levels[mLevel].pLevelName);
        mpCity->setString(Levels[mLevel].pCityName);

        {
            TextScreenElement *park = mpPark;
            int width = park->width();
            int homeX = mOriginalHomeX + width + (mSpacing >> 1);
            mState = 1;
            mHomeX = homeX;
            mScreenX = homeX;
        }
        break;

    case 2:
        if (mpCity->mAtHome != 0)
        {
            if (mpPark->mAtHome != 0)
            {
                mState = 0;
            }
        }
        break;
    }
}

/**
 * Construct a sliding text label for a park or city name.
 *
 * Address:   0x80081174
 * NameScreenElement::NameScreenElement(char *, Font *, int, int, int, int)
 *
 * @param pString  Text to show.
 * @param pFont  Font the text is drawn with.
 * @param homeX  X the label eases toward and rests at.
 * @param homeY  Y the label eases toward and rests at.
 * @param screenX  X the label starts at, or -1 to start at homeX.
 * @param screenY  Y the label starts at, or -1 to start at homeY.
 */
NameScreenElement::NameScreenElement(
    char *pString, Font *pFont,
    int homeX, int homeY, int screenX, int screenY)
    : TextScreenElement(pString, pFont, homeX, homeY, screenX, screenY)
{
}

/**
 * Destroy the name label; it has no cleanup of its own.
 *
 * Address:   0x800811C0
 * NameScreenElement::~NameScreenElement()
 */
NameScreenElement::~NameScreenElement()
{

}

/**
 * Move the label half of the remaining way toward its home position, snapping
 * home within one pixel, and record whether it is home.
 *
 * While mDelay is positive it only counts the delay down.
 *
 * Address:   0x80081214
 * NameScreenElement::update(void)
 */
void NameScreenElement::update()
{
    int distX;
    int distY;

    if (0 < mDelay)
    {
        mDelay -= 1;
        return;
    }

    distX = mHomeX - mScreenX;
    if ((unsigned int)(distX + 1) < 3)
    {
        mScreenX = mHomeX;
    }
    else
    {
        int add = distX >> 1;
        mScreenX += add;
    }

    distY = mHomeY - mScreenY;
    if ((unsigned int)(distY + 1) < 3)
    {
        mScreenY = mHomeY;
    }
    else
    {
        int add = distY >> 1;
        mScreenY += add;
    }

    if ((mScreenY == mHomeY) &&
        (mScreenX == mHomeX))
    {
        mAtHome = true;
        return;
    }

    mAtHome = false;
}

/**
 * Build the level preview element tree and initialize playback state.
 *
 * Loads the two still images shown while no video is displayed, adds the
 * s2win5.bmp window sprite, reserves a 176 by 48 VRAM area for the video, and
 * builds the textured quad that shows it.
 *
 * Address:   0x800812C4
 * VideoScreenElement::VideoScreenElement(int, int, int, int)
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or -1 to start at homeX.
 * @param screenY  Y the element starts at, or -1 to start at homeY.
 */
VideoScreenElement::VideoScreenElement(int homeX, int homeY, int screenX, int screenY)
    : ScreenElementList(homeX, homeY, screenX, screenY)
{

    {
        Sprite2 *sprite = new Sprite2("mar.bmp", 1, 0, 0);
        mVideoSprite[0] = sprite;
    }

    {
        Sprite2 *sprite = new Sprite2(
            "levna.bmp",
            1, 0, 0);
        mVideoSprite[1] = sprite;
    }

    {
        SpriteScreenElement *item = new SpriteScreenElement("s2win5.bmp",
                0, 0, -1, -1, 0, 0);
        addItem(item);
    }

    mVideoW = 176;
    mVideoH = 48;
    Pack_Pack(0, 176, 48,
              &mVideoVramX, &mVideoVramY, 16, 0, 0);

    {
        POLY_FT4 *videoPoly = (POLY_FT4 *)Mem_New(sizeof(POLY_FT4), 1, 1);
        mVideoPoly = videoPoly;
        setlen(videoPoly, 9);
        mVideoPoly->code = 44;
        mVideoPoly->r0 = 128;
        mVideoPoly->g0 = 128;
        mVideoPoly->b0 = 128;
        mVideoPoly->u0 = mVideoVramX & 0x3F;
        mVideoPoly->v0 = mVideoVramY;
        mVideoPoly->u1 = (Uint8)(mVideoW +
                              (mVideoVramX & 0x3F));
        mVideoPoly->v1 = mVideoVramY;
        mVideoPoly->u2 = mVideoVramX & 0x3F;
        {
            Uint8 videoY = mVideoVramY;
            Uint8 videoH = mVideoH;
            mVideoPoly->v2 = (Uint8)(videoH + videoY);
        }
        mVideoPoly->u3 = (Uint8)(mVideoW +
                              (mVideoVramX & 0x3F));
        {
            Uint8 videoY = mVideoVramY;
            Uint8 videoH = mVideoH;
            mVideoPoly->v3 = (Uint8)(videoH + videoY);
        }

        mVideoPoly->code = (Uint8)(mVideoPoly->code & 0xFD);
        mVideoPoly->code = (Uint8)(mVideoPoly->code & 0xFE);

        Uint8 *videoBytes = (Uint8 *)mVideoPoly;
        int level = SelectedLevel;
        int tpage = (mVideoVramY & 0x100) >> 4;
        int xPage = ((mVideoVramX & 0x3FF) >> 6) | 0x100;
        tpage |= xPage;
        tpage |= ((Uint16)mVideoVramY & 0x200) << 2;
        ((POLY_FT4 *)videoBytes)->tpage = tpage;

        mLevel = level;
    }

    mNewLevel = -1;
    mState = 0;
    mCount = 32;
    mVideoOffsX = 10;
    mVideoOffsY = 19;
}

/**
 * Release the still images, the video quad and the video's VRAM area.
 *
 * Address:   0x80081548
 * VideoScreenElement::~VideoScreenElement()
 */
VideoScreenElement::~VideoScreenElement()
{
    delete mVideoSprite[0];
    delete mVideoSprite[1];
    Mem_Delete(mVideoPoly);
    Pack_Unpack(mVideoVramX, mVideoVramY);

}

/**
 * Draw the level preview video quad or placeholder sprite, copy the ready
 * frame into VRAM, then draw child elements.
 *
 * Address:   0x80081604
 * VideoScreenElement::draw(int, int)
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void VideoScreenElement::draw(int x, int y)
{
    int video_x = mScreenX + x + mVideoOffsX;
    int video_y = mScreenY + y + mVideoOffsY;

    if ((unsigned int)(mState - 3) < 2)
    {
        SDoubleBuffer *db = pDoubleBuffer;
        mVideoPoly->x0 = video_x;
        mVideoPoly->y0 = video_y;
        mVideoPoly->x1 = (Sint16)(mVideoW + video_x);
        mVideoPoly->y1 = video_y;
        mVideoPoly->x2 = video_x;
        mVideoPoly->y2 = (Sint16)(mVideoH + video_y);
        mVideoPoly->x3 = (Sint16)(mVideoW + video_x);
        mVideoPoly->y3 = (Sint16)(mVideoH + video_y);

        unsigned int *panelOT = db->PanelOT;
        mVideoPoly->tag =
            (mVideoPoly->tag & 0xFF000000) | (*panelOT & 0x00FFFFFF);
        unsigned int *panelOT2 = db->PanelOT;
        *panelOT2 =
            (*panelOT2 & 0xFF000000) |
            ((unsigned int)mVideoPoly & 0x00FFFFFF);
    }
    else
    {
        SLevel *table = Levels;
        int level = mLevel;
        SLevel *entry = &table[level];
        signed char movie = entry->STR;
        typedef void (*DrawFunction)(Sprite2 *, int, int, int);
        if (movie == -27)
        {
            Sprite2 *sprite = mVideoSprite[0];
            sprite->draw(video_x, video_y, 0);
        }
        else
        {
            Sprite2 *sprite = mVideoSprite[1];
            sprite->draw(video_x, video_y, 0);
        }
    }

    if (mState == 2)
    {
        if (mCount == 0)
        {
            RECT r;
            SDoubleBuffer *db = pDoubleBuffer;
            r.x = video_x;
            Uint16 videoW = mVideoW;
            Uint16 videoH = mVideoH;
            Uint16 topY = db->Top;
            r.w = videoW;
            r.h = videoH;
            r.y = (Sint16)(topY + video_y);
            MoveImage(
                &r, mVideoVramX, mVideoVramY);
            mState = 3;
        }
    }

    ScreenElementList::draw(x, y);
}

/**
 * Advance the level-preview state machine: wait for the preload spooler,
 * start, sync and stop FMV playback, and swap levels.
 *
 * Address:   0x80081804
 * VideoScreenElement::update(void)
 */
void VideoScreenElement::update()
{
    switch (mState)
    {
    case 0:
    {
        int count = mCount;
        if (count != 0)
        {
            count--;
            mCount = count;
            if (count != 0)
            {
                break;
            }
        }
        if (Spooler::SpoolMgr->IsSetDone())
        {
            mState = 1;
        }
        break;
    }
    case 1:
    {
        int level = mLevel;
        SLevel *table = Levels;
        signed char movie = table[level].STR;
        if (movie != 0)
        {
            GameFMV_SetStartTrack(movie);
            int videoX = (Uint16)mVideoVramX;
            int videoW = (Uint16)mVideoW;
            int videoY = (Uint16)mVideoVramY;
            GameFMV_StartX = videoX;
            GameFMV_EndX = videoX + videoW;
            GameFMV_StartY = videoY;
            GameFMV_StartFMV(1);
        }
        mState = 2;
        mCount = 2;
        break;
    }
    case 2:
        mCount = mCount - 1;
        break;
    case 3:
        GameFMV_SyncFMV(1);
        if (mNewLevel != -1)
        {
            mState = 4;
        }
        break;
    case 4:
    {
        int level = mLevel;
        SLevel *table = Levels;
        signed char movie = table[level].STR;
        if (movie != 0)
        {
            GameFMV_StopFMV();
        }
        int newLevel = mNewLevel;
        mNewLevel = -1;
        mState = 1;
        mLevel = newLevel;
        break;
    }
    }
    ScreenElementList::update();
}

/**
 * Queue a new level preview.
 *
 * Address:   0x80081998
 * VideoScreenElement::SetLevel(int)
 *
 * @param level Level whose preview should be queued.
 */
void VideoScreenElement::SetLevel(int level)
{
    mNewLevel = level;
}

/**
 * Create a goal-image sprite for each of the eight levels and start streaming
 * their images.
 *
 * Every sprite starts from s2levl00.bmp; only the highlighted level's sprite
 * is packed into VRAM. The per-level images s2levl01.bmp onward are queued on
 * the spooler in the order Spooler::OrderHelper gives for the highlighted
 * level.
 *
 * Address:   0x800819A0
 * GoalScreenElement::GoalScreenElement(int, int, int, int)
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or -1 to start at homeX.
 * @param screenY  Y the element starts at, or -1 to start at homeY.
 */
GoalScreenElement::GoalScreenElement(int homeX, int homeY, int screenX, int screenY)
    : ScreenElement(homeX, homeY, screenX, screenY)
{

    unsigned int size = FileIO_Open(
        "s2levl00.bmp");
    unsigned char *bmpBuf = (unsigned char *)Mem_New(size, 1, 1);
    FileIO_Load(bmpBuf);
    FileIO_Sync();

    {
        int i = 0;
        do
        {
            Sprite2 *sprite = new Sprite2(bmpBuf, 0, 0, 0);
            mpSprite[i] = sprite;
            mpSprite[i]->JustX = 1;
            mpSprite[i]->JustY = 1;
            i++;
        } while (i < LevelSelectLevelCount);
    }

    Mem_Delete(bmpBuf);

    int i = 0;
    int level = SelectedLevel;
    mLevel = level;
    mpSprite[level]->pack();
    mW = mpSprite[mLevel]->screenWidth();
    mH = mpSprite[mLevel]->screenHeight();
    mGoalOffsY = mH >> 1;
    mState = 0;
    mTargetLevel = -1;
    mFreeLastCount = 0;
    mGoalOffsX = mW >> 1;

    Spooler::SpoolMgr->Reset();

    int order[LevelSelectLevelCount];
    Spooler::OrderHelper(order, 8, SelectedLevel);

    char name[16];
    do
    {
        int num = order[i];
        sprintf(name,
                "s2levl0%d.bmp",
                num % 9 + 1);
        mSpoolID[num] = Spooler::SpoolMgr->AddFile(name, 0);
        i++;
    } while (i < LevelSelectLevelCount);

    Spooler::SpoolMgr->Spooool();
}

/**
 * Destroy goal sprites and reset the front-end preload spooler.
 *
 * Address:   0x80081BB4
 * GoalScreenElement::~GoalScreenElement()
 */
GoalScreenElement::~GoalScreenElement()
{
    int i = 0;
    Sprite2 **ptr = mpSprite;
    do
    {
        delete *ptr;
        i++;
        ptr++;
    } while (i < LevelSelectLevelCount);
    Spooler::SpoolMgr->Reset();

}

/**
 * Poll the eight goal-image spools, install completed sprite data, and advance
 * the outgoing-goal scale/slide state machine.
 *
 * Address:   0x80081C6C
 * GoalScreenElement::update(void)
 */
void GoalScreenElement::update()
{
    Spooler::SpoolMgr->Update();

    for (int i = 0; i < LevelSelectLevelCount; i++)
    {
        if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i]))
        {
            unsigned char *theData = (unsigned char *)Spooler::SpoolMgr->GetFile(mSpoolID[i]);
            Sprite2 *sprite = mpSprite[i];
            sprite->setData(theData);
            Mem_Delete(theData);
        }
    }

    switch (mState)
    {
    case 0:
        if (mTargetLevel != -1)
        {
            int newLevel = mTargetLevel;
            int oldLevel = mLevel;
            mLevel = newLevel;
            mTargetLevel = -1;
            mLastLevel = oldLevel;
            mpSprite[newLevel]->pack();
            mLeavingX = 0;
            mState = 1;
            mLeavingDir = mNextDir;
        }
        break;

    case 1:
    {
        mpSprite[mLastLevel]->Scale += 400;

        int scale_offs = ((mpSprite[mLastLevel]->Scale * mW) >> 13)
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
            mState = 2;
        }
        break;
    }

    case 2:
        if (mFreeLastCount != 0)
        {
            mFreeLastCount--;
            if (mFreeLastCount == 0)
            {
                mpSprite[mLastLevel]->Scale = 0x1000;
                mpSprite[mLastLevel]->unpack();
                mState = 0;
            }
        }
        break;
    }

    ScreenElement::update();
}

/**
 * Draw the current level's goal image, and the outgoing one while it slides
 * away, between two clipping-box changes.
 *
 * The clipping box is set to 512 by 256 from the screen origin before the
 * images and to the element's own mW by mH area after them.
 *
 * Address:   0x80081EC8
 * GoalScreenElement::draw(int, int)
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void GoalScreenElement::draw(int x, int y)
{
    SetClippingBox2(0, 0, 512, 256);
    if (mState == 1)
    {
        int sx = mScreenX;
        int offsetX = mGoalOffsX;
        int offsetX2 = mLeavingX;
        int idx = mLastLevel;
        int sy = mScreenY;
        sx = sx + x + offsetX + offsetX2;
        Sprite2 *item = mpSprite[idx];
        int offsetY = mGoalOffsY;
        sy = sy + y + offsetY;
        item->draw(sx, sy, 0);
    }
    int sx2 = mScreenX;
    int offsetX3 = mGoalOffsX;
    int idx3 = mLevel;
    int sy2 = mScreenY;
    sx2 = sx2 + x + offsetX3;
    Sprite2 *item2 = mpSprite[idx3];
    int offsetY2 = mGoalOffsY;
    sy2 = sy2 + y + offsetY2;
    item2->draw(sx2, sy2, 0);
    int clipW = mW;
    int clipH = mH;
    int cx = mScreenX;
    int cy = mScreenY;
    SetClippingBox2(cx + x, cy + y, clipW, clipH);
}

/**
 * Queue a change to another level's goal image; does nothing when level is
 * already current.
 *
 * Address:   0x80081FCC
 * GoalScreenElement::SetLevel(int, int)
 *
 * @param level Level whose goal list should replace the current one.
 * @param dir  Direction the outgoing image slides: 1 to the right, 0 to the left.
 */
void GoalScreenElement::SetLevel(int level, int dir)
{
    if (level != mLevel)
    {
        mNextDir = dir * 2 - 1;
        mTargetLevel = level;
    }
}
