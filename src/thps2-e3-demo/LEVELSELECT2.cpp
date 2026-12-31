// LEVELSELECT2.cpp -- The level selection: a turning globe, the name, movie and
// goals of a level, the skaters who are going to play, and the menu for the
// player's own park. It is a code module of its own.

#include "LEVELSELECT2.h"
#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>
#include "CAREER.h"
#include "DB.h"
#include "EDITORGLOBAL.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "GAMEFMV.h"
#include "LEVELEDITOR.h"
#include "IMAGE.h"
#include "LOADINGSCREEN.h"
#include "LOCALTXT.h"
#include "M3D.h"
#include "M3DINIT.h"
#include "M3DMATHS.h"
#include "MAIN.h"
#include "MENU.h"
#include "PACK.h"
#include "PAD.h"
#include "PAL.h"
#include "PDOUBLEBUFFER.h"
#include "PROMPTSCREENELEMENT.h"
#include "PSXREGION.h"
#include "RELOC.h"
#include "SCAMERA.h"
#include "SCENE.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "SPOOL.h"
#include "SPOOLER.h"
#include "STATS.h"
#include "SVIEWPORT.h"
#include "UTILS.h"
#include "LEVELSELECTSCREEN.h"
#include "SCREENELEMENTS.h"
#include "LEVELPREVIEW.h"
#include "MEM.h"
#include "FRONTSCREENS.h"
#include "FILEIO.h"
#include "SOUNDLEVELS.h"
#include "RFRONT.h"
#include "CAREERSCREENELEMENT.h"
#include "ANGLE.h"
#include "EQUIPSEL.h"

/** Where the skaters' names are shown, and where they come in from. */
enum { ShownSkaterX = 427, EnteringSkaterX = 640 };

/** Where the names of the park and the city wait, left and right of the screen. */
enum { HiddenParkX = -262, HiddenCityX = SCREENWIDTH + 10 };

/** The globe is drawn in a box that reaches this far from its center. */
enum { GlobeHalfWidth = 65, GlobeHalfHeight = 40 };

/** How far the globe moves in its box at a press while the screen is laid out. */
const Sint32 GlobeStep = 20 * ONE;

/** This close to their place the globe and the crosshair jump to it. */
enum { SnapDistance = 3 };

/** Text scale of the skaters' names. */
enum { NameTextScale = 0xE00 };

static void LevelSelect2_CleanUp(void);

/** Stands for no level to change to. */
enum { NoTargetLevel = -1 };

/** Size of a level's movie, and the frames to wait before it is started and shown. */
enum { LEVEL_MOVIE_WIDTH = 176, LEVEL_MOVIE_HEIGHT = 48, MOVIE_START_DELAY = 32, MOVIE_SHOW_DELAY = 2 };

/** How much larger the picture that leaves gets in each frame. */
enum { LeavingScaleStep = 400 };

/** Globe preview viewport and the pointer to it. */
static SViewport CreateViewport1 = {342, 120, 171, 0, DefaultHither, DefaultYon, FullViewTanHalf, 0, 0, 0};

static SViewport *pViewport = &CreateViewport1;

/** Level currently highlighted on the level-select screen. */
Sint32 SelectedLevel = LEVEL_SCHOOL;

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

    RECT screen;
    setRECT(&screen, SCREENWIDTH, 0, SCREENWIDTH, 256);
    ClearImage(&screen, 128, 0, 0);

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
 * Tell whether a level can be played. The demo leaves the Hangar, Venice Beach
 * and the Bullring out, unless the cheat for all levels is on.
 */
bool IsLevelOpen(Sint32 level)
{
    // Best guess: nothing fills this in or reads it.
    Sint32 closedLevels[3];

    if (Cheat_LevelSelect) return true;
    if (level == LEVEL_HANGAR || level == LEVEL_VENICE || level == LEVEL_BULLRING) return false;
    return true;
}

/**
 * Construct the level-select screen: background, button prompts, skater names,
 * globe, level name, video preview and goal image.
 *
 * Career mode also adds the career element and shows one skater name; a
 * two-player game shows both players' skaters.
 */
LevelSelectScreen::LevelSelectScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    Spooler::SpoolMgr->Reset();

    mpBackground = new Sprite2("s2bgd3.bmp", 1, 0, 0);
    mpBackground->removeFromMemory();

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
    pPromptElement[0] = new PromptScreenElement("s2prmpt4.bmp", "select", &mFont2, 115, PromptY, StartAtHome, HiddenPromptY);
    pPromptElement[1] = new PromptScreenElement("s2prmpt1.bmp", "accept", &mFont2, 228, PromptY, StartAtHome, HiddenPromptY);
    pPromptElement[2] = new PromptScreenElement("s2prmpt2.bmp", "back", &mFont2, 333, PromptY, StartAtHome, HiddenPromptY);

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
        SkaterNameScreenElement *item2 = new SkaterNameScreenElement(false, ShownSkaterX, 118, EnteringSkaterX, StartAtHome);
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

    mpLayoutTool = new ScreenLayoutTool(this);
    Spooler::SpoolMgr->Spooool();
}

/**
 * Release the background sprite; the element list releases the child elements.
 */
LevelSelectScreen::~LevelSelectScreen()
{
    delete mpBackground;
    delete mpLayoutTool;
}

/**
 * Draw the child elements, then the full-screen background.
 */
void LevelSelectScreen::draw()
{
    ScreenElementList::draw(0, 0);
    mpBackground->draw(0, 0, 1);
}

/**
 * Step the highlighted level when Left or Right is triggered on the first
 * controller, wrapping around the eight levels, and pass it to the child
 * elements.
 */
void LevelSelectScreen::update()
{
    mpLayoutTool->update(&mFont2);

    if (Pad[0].Left.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE3, NormalSoundVolume, 0);
        Pad[0].Left.Triggered = 0;
        ChangeLevel(-1);
    }
    if (Pad[0].Right.Triggered)
    {
        SFX_PlayX(SND_MENUCHANGE3, NormalSoundVolume, 0);
        Pad[0].Right.Triggered = 0;
        ChangeLevel(1);
    }

    ScreenElementList::update();
}

/** The level selection has nothing to do when its content changes. */
void LevelSelectScreen::refresh()
{
}

/**
 * Step to the next or previous level and show it. The name is a best guess.
 *
 * @param dir  1 for the next level, -1 for the previous one.
 */
void LevelSelectScreen::ChangeLevel(Sint32 dir)
{
    SelectedLevel += dir;
    if (SelectedLevel >= NUM_LEVEL_VIDEOS)
        SelectedLevel = 0;
    else if (SelectedLevel < 0)
        SelectedLevel = NUM_LEVEL_VIDEOS - 1;

    mpLevelName->SetLevel(SelectedLevel);
    mpGlobe->SetLevel(SelectedLevel);
    mpVideo->SetLevel(SelectedLevel);
    mpGoal->SetLevel(SelectedLevel, dir < 0);
}

/**
 * Accept the highlighted level when X or Start is triggered, or back out when
 * Triangle is triggered.
 *
 * A level that is not open plays the error sound and keeps the screen open.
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
        if (IsLevelOpen(SelectedLevel))
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            *return_value = SelectedLevel;
            return true;
        }
        SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        return false;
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
 * Show the picture of a player's skater over the name on two lines. The second
 * player's skater has the versus picture beside it.
 *
 * @param secondPlayer  True for the skater of the second player.
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
SkaterNameScreenElement::SkaterNameScreenElement(bool secondPlayer, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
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
    mFont.Scale = NameTextScale;

    Sint32 skater;
    if (secondPlayer)
        skater = SelectedSkater2;
    else
        skater = SelectedSkater;

    char name[40];
    sprintf(name, "%s", Stats[skater].Name);
    Sint32 length = 0;
    while (name[length] != ' ')
        length++;
    name[length++] = 0;
    sprintf(mNameString1, "%s", name);
    sprintf(mNameString2, "%s", &name[length]);

    mpFace = new SpriteScreenElement(Stats[skater].PortraitName, 0, -32, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    mpFirstName = new TextScreenElement(mNameString1, &mFont, -2, 4, -2, -20);
    mpLastName = new TextScreenElement(mNameString2, &mFont, -2, 14, -2, -30);

    if (secondPlayer) addItem(new SpriteScreenElement("s2versus.bmp", -76, -45, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP));
    addItem(mpFace);
    addItem(mpLastName);
    addItem(mpFirstName);
}

/** The list of elements releases the picture and the names. */
SkaterNameScreenElement::~SkaterNameScreenElement()
{
}

/**
 * Load the globe and the crosshair, set up the camera that looks at the globe,
 * and turn the globe to the chosen level.
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
GlobeScreenElement::GlobeScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElement(homeX, homeY, screenX, screenY)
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
    mpCrosshair->removeFromMemory();
    mpCrosshair->JustX = JUST_CENTER;
    mpCrosshair->JustY = JUST_CENTER;

    mGlobeRot = Levels[SelectedLevel].map_loc[0];
    mCrossY = Levels[SelectedLevel].map_loc[1];
    SetLevel(SelectedLevel);
}

/**
 * Throw the globe's model away and release the crosshair.
 */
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
 * Move the globe with the pad while the screen is laid out. With Circle held the
 * directional buttons move the globe in its box; with Square held, up and down
 * move the crosshair, left and right turn the globe. The new values are printed.
 * Without them the pad moves the whole element.
 *
 * @param pFont  Font that the place of the element is written in.
 */
void GlobeScreenElement::MoveWithPad(Font *pFont)
{
    Item *pItem = &mGlobeItem;

    if (Pad[0].Circle.Pressed && Pad[0].Up.Pressed)
    {
        Pad[0].Up.Pressed = 0;
        pItem->Position.vy -= GlobeStep;
        printf("Globe at vy,vz = %d,%d\n", pItem->Position.vy >> 12, pItem->Position.vz >> 12);
    }
    if (Pad[0].Circle.Pressed && Pad[0].Down.Pressed)
    {
        Pad[0].Down.Pressed = 0;
        pItem->Position.vy += GlobeStep;
        printf("Globe at vy,vz = %d,%d\n", pItem->Position.vy >> 12, pItem->Position.vz >> 12);
    }
    if (Pad[0].Circle.Pressed && Pad[0].Left.Pressed)
    {
        Pad[0].Left.Pressed = 0;
        pItem->Position.vz -= GlobeStep;
        printf("Globe at vy,vz = %d,%d\n", pItem->Position.vy >> 12, pItem->Position.vz >> 12);
    }
    if (Pad[0].Circle.Pressed && Pad[0].Right.Pressed)
    {
        Pad[0].Right.Pressed = 0;
        pItem->Position.vz += GlobeStep;
        printf("Globe at vy,vz = %d,%d\n", pItem->Position.vy >> 12, pItem->Position.vz >> 12);
    }

    if (Pad[0].Square.Pressed && Pad[0].Up.Pressed)
    {
        Pad[0].Up.Pressed = 0;
        mTargetCrossY--;
        printf("cursor at 0,%d\n", mTargetCrossY);
    }
    if (Pad[0].Square.Pressed && Pad[0].Down.Pressed)
    {
        Pad[0].Down.Pressed = 0;
        mTargetCrossY++;
        printf("cursor at 0,%d\n", mTargetCrossY);
    }
    if (Pad[0].Square.Pressed && Pad[0].Right.Pressed)
    {
        Pad[0].Right.Pressed = 0;
        mTargetGlobeRot = (mTargetGlobeRot + 6) & (FullTurn - 1);
        printf("Angle is %d\n", mTargetGlobeRot);
    }
    if (Pad[0].Square.Pressed && Pad[0].Left.Pressed)
    {
        Pad[0].Left.Pressed = 0;
        mTargetGlobeRot = (mTargetGlobeRot - 6) & (FullTurn - 1);
        printf("Angle is %d\n", mTargetGlobeRot);
    }

    Pad[0].Left.Triggered = 0;
    Pad[0].Right.Triggered = 0;
    ScreenElement::MoveWithPad(pFont);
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
LevelNameScreenElement::LevelNameScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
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

    mpPark = new NameScreenElement(Levels[SelectedLevel].pLevelName, &mFont1, true, HiddenParkX, 0, StartAtHome, StartAtHome);
    mpCity = new NameScreenElement(Levels[SelectedLevel].pCityName, &mFont2, false, HiddenCityX, 0, StartAtHome, StartAtHome);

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
 * Load the next file of the screen and advance the level-name transition.
 *
 * First both labels reach their homes off the screen. Then they get the new
 * park and city names and homes mSpacing apart either side of the element, and
 * the element moves so that the park name starts at its original X.
 */
void LevelNameScreenElement::update()
{
    Spooler::SpoolMgr->Update();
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

/**
 * Build the movie window and ask for the still pictures of all levels.
 *
 * Every picture starts as s2rend01.bmp until its own file is loaded; only the
 * chosen level's picture is put into video memory. A place of 176 by 48 there
 * is kept for the movie.
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
VideoScreenElement::VideoScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    Uint32 size = FileIO_Open("s2rend01.bmp");
    Uint8 *bmpBuf = (Uint8 *)Mem_New(size, BIGHEAP, 1);
    FileIO_Load(bmpBuf);
    FileIO_Sync();

    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
        mVideoSprite[i] = new Sprite2(bmpBuf, 1, 64, 64);

    Mem_Delete(bmpBuf);

    addItem(new SpriteScreenElement("s2win5.bmp", 0, 0, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP));

    mVideoW = LEVEL_MOVIE_WIDTH;
    mVideoH = LEVEL_MOVIE_HEIGHT;
    Pack_Pack(PackInPage, LEVEL_MOVIE_WIDTH, LEVEL_MOVIE_HEIGHT, &mVideoVramX, &mVideoVramY, 16, PackAnywhere, 0);

    mVideoPoly = (POLY_FT4 *)Mem_New(sizeof(POLY_FT4), BIGHEAP, 1);
    setPolyFT4(mVideoPoly);
    setRGB0(mVideoPoly, 128, 128, 128);
    setUV4(mVideoPoly,
           mVideoVramX & 0x3F,
           mVideoVramY & 0xFF,
           mVideoW + (mVideoVramX & 0x3F),
           mVideoVramY & 0xFF,
           mVideoVramX & 0x3F,
           mVideoH + (mVideoVramY & 0xFF),
           mVideoW + (mVideoVramX & 0x3F),
           mVideoH + (mVideoVramY & 0xFF));
    setSemiTrans(mVideoPoly, 0);
    setShadeTex(mVideoPoly, 0);
    setTPage(mVideoPoly, 2, 0, mVideoVramX, mVideoVramY);

    mLevel = SelectedLevel;
    mNewLevel = NoNewLevel;
    mState = INITIALIZE_VIDEO;
    mCount = MOVIE_START_DELAY;
    mVideoOffsX = 10;
    mVideoOffsY = 19;

    Sint32 order[NUM_LEVEL_VIDEOS];
    Spooler::OrderHelper(order, NUM_LEVEL_VIDEOS, SelectedLevel);

    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
    {
        char name[16];
        Sint32 num = order[i];
        sprintf(name, "%s", Levels[num].pImageName);
        mSpoolID[num] = Spooler::SpoolMgr->AddFile(name, 0);
    }
}

/** Destroy the pictures and give back the room for the movie. */
VideoScreenElement::~VideoScreenElement()
{
    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
        delete mVideoSprite[i];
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
    else
    {
        mVideoSprite[mLevel]->draw(video_x, video_y, 0);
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
 * Take over the pictures that have been loaded, then start, play or change the
 * movie. The first movie only starts once every file has been loaded.
 */
void VideoScreenElement::update()
{
    switch (mState)
    {
    case INITIALIZE_VIDEO:
        for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
        {
            if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i]))
            {
                void *data = Spooler::SpoolMgr->GetFile(mSpoolID[i]);
                mVideoSprite[i]->setData(data);
                Mem_Delete(data);
            }
        }
        if (mCount != 0)
        {
            mCount--;
            if (mCount != 0) break;
        }
        if (Spooler::SpoolMgr->IsSetDone()) mState = STARTING_VIDEO;
        break;

    case STARTING_VIDEO:
        if (Levels[mLevel].STR != 0)
        {
            GameFMV_SetStartTrack(Levels[mLevel].STR);
            GameFMV_StartX = mVideoVramX;
            GameFMV_EndX = mVideoVramX + mVideoW;
            GameFMV_StartY = mVideoVramY;
            GameFMV_StartFMV(1);
        }
        mState = SWITCHING_TO_VIDEO_DISPLAY;
        mCount = MOVIE_SHOW_DELAY;
        break;

    case SWITCHING_TO_VIDEO_DISPLAY: mCount--; break;

    case PLAYING_VIDEO:
        GameFMV_SyncFMV(1);
        if (mNewLevel != NoNewLevel) mState = STOPPING_VIDEO;
        break;

    case STOPPING_VIDEO:
        if (Levels[mLevel].STR != 0) GameFMV_StopFMV();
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
 * Move the movie with the pad while the screen is laid out. With Circle held the
 * directional buttons move the movie in its window, and its new place is printed.
 * Without it they move the whole element.
 *
 * @param pFont  Font that the place of the element is written in.
 */
void VideoScreenElement::MoveWithPad(Font *pFont)
{
    if (Pad[0].Circle.Pressed && Pad[0].Up.Pressed)
    {
        Pad[0].Up.Pressed = 0;
        Pad[0].Up.Triggered = 0;
        mVideoOffsY--;
        printf("video window at %d,%d\n", mVideoOffsX, mVideoOffsY);
    }
    if (Pad[0].Circle.Pressed && Pad[0].Down.Pressed)
    {
        Pad[0].Down.Pressed = 0;
        Pad[0].Down.Triggered = 0;
        mVideoOffsY++;
        printf("video window at %d,%d\n", mVideoOffsX, mVideoOffsY);
    }
    if (Pad[0].Circle.Pressed && Pad[0].Left.Pressed)
    {
        Pad[0].Left.Pressed = 0;
        Pad[0].Left.Triggered = 0;
        mVideoOffsX--;
        printf("video window at %d,%d\n", mVideoOffsX, mVideoOffsY);
    }
    if (Pad[0].Circle.Pressed && Pad[0].Right.Pressed)
    {
        Pad[0].Right.Pressed = 0;
        Pad[0].Right.Triggered = 0;
        mVideoOffsX++;
        printf("video window at %d,%d\n", mVideoOffsX, mVideoOffsY);
    }
    ScreenElementList::MoveWithPad(pFont);
}

/**
 * Build the pictures with the goals of all levels and ask for their files.
 *
 * Every picture starts as s2levl00.bmp until its own file is loaded, in gray
 * where the level is not open; only the chosen level's picture is put into
 * video memory.
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
GoalScreenElement::GoalScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElement(homeX, homeY, screenX, screenY)
{
    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_CENTER;
    mFont2.JustY = JUST_CENTER;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;
    mFont2.SpaceY = 0;
    mFont2.Scale = NormalTextScale;

    Uint32 size = FileIO_Open("s2levl00.bmp");
    Uint8 *bmpBuf = (Uint8 *)Mem_New(size, BIGHEAP, 1);
    FileIO_Load(bmpBuf);
    FileIO_Sync();

    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
    {
        mpSprite[i] = new Sprite2(bmpBuf, 0, 64, 64);
        if (!IsLevelOpen(i)) mpSprite[i]->GrayClut();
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
    mTargetLevel = NoTargetLevel;
    mFreeLastCount = 0;

    Sint32 order[NUM_LEVEL_VIDEOS];
    Spooler::OrderHelper(order, NUM_LEVEL_VIDEOS, SelectedLevel);

    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
    {
        char name[16];
        Sint32 num = order[i];
        sprintf(name, "%s", Levels[num].pGoalsImage);
        mSpoolID[num] = Spooler::SpoolMgr->AddFile(name, 0);
    }
}

/**
 * Destroy the pictures and stop loading.
 */
GoalScreenElement::~GoalScreenElement()
{
    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
    {
        delete mpSprite[i];
    }
    Spooler::SpoolMgr->Reset();
}

/**
 * Take over the pictures that have been loaded, and move the picture of the
 * level before away: it grows and slides off ever faster. The text of a level
 * that is not open changes only when that picture has gone.
 */
void GoalScreenElement::update()
{
    for (Sint32 i = 0; i < NUM_LEVEL_VIDEOS; i++)
    {
        if (Spooler::SpoolMgr->IsFileLoaded(mSpoolID[i]))
        {
            void *theData = Spooler::SpoolMgr->GetFile(mSpoolID[i]);
            mpSprite[i]->setData(theData);
            if (!IsLevelOpen(i)) mpSprite[i]->GrayClut();
            Mem_Delete(theData);
        }
    }

    switch (mState)
    {
    case STOPPED:
        if (mTargetLevel != NoTargetLevel)
        {
            mLastLevel = mLevel;
            mLevel = mTargetLevel;
            mTargetLevel = NoTargetLevel;
            mpSprite[mLevel]->pack();
            mLeavingX = 0;
            mLeavingDir = mNextDir;
            mState = SWITCHING;
        }
        break;

    case SWITCHING:
    {
        mpSprite[mLastLevel]->Scale += LeavingScaleStep;

        Sint32 scale_offs = ((mpSprite[mLastLevel]->Scale * mW) >> 13) + (mW >> 1);
        mLeavingX += mLeavingDir;

        if (mLeavingDir > 0)
            mLeavingDir += (mLeavingDir >> 1) + 1;
        else
            mLeavingDir += (mLeavingDir >> 1) - 1;

        if (mLeavingX > scale_offs || mLeavingX < -scale_offs)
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
                if (!IsLevelOpen(mLevel))
                {
                    // What the level needs is asked for but not shown: one text serves all closed levels.
                    Career_LevelNeeds(mLevel);
                    sprintf(mMessage[0], "not available");
                    sprintf(mMessage[1], "in e3 demo");
                    mMessageX[0] = mW >> 1;
                    mMessageX[1] = mW >> 1;
                    mMessageY[0] = (mH >> 1) - (mFont2.height(mMessage[0]) >> 1) - 2;
                    mMessageY[1] = (mH >> 1) + (mFont2.height(mMessage[1]) >> 1) + 2;
                    mShowMessage = true;
                }
                else
                {
                    mShowMessage = false;
                }
            }
        }
        break;
    }

    ScreenElement::update();
}

/**
 * Draw the goals of the level, those of the level before while they fly away,
 * and the text of a level that is not open.
 *
 * The pictures are cut off at the edges of the element.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void GoalScreenElement::draw(Sint32 x, Sint32 y)
{
    if (mShowMessage)
    {
        for (Sint32 i = 0; i < LockedLineCount; i++)
            mFont2.draw(mScreenX + x + mMessageX[i], mScreenY + y + mMessageY[i], mMessage[i], 0);
    }

    SetClippingBox2(0, 0, SCREENWIDTH, DbFrameBufferHeight, 0);
    if (mState == SWITCHING)
    {
        mpSprite[mLastLevel]->draw(mScreenX + x + mGoalOffsX + mLeavingX, mScreenY + y + mGoalOffsY, 0);
    }
    mpSprite[mLevel]->draw(mScreenX + x + mGoalOffsX, mScreenY + y + mGoalOffsY, 0);
    SetClippingBox2(mScreenX + x, mScreenY + y, mW, mH, 0);
}

/**
 * Show another level; nothing happens when it is already shown.
 *
 * @param level  Level whose goals come next.
 * @param dir  Where the present goals fly to: 1 to the right, 0 to the left.
 */
void GoalScreenElement::SetLevel(Sint32 level, Sint32 dir)
{
    if (level != mLevel)
    {
        mNextDir = dir * 2 - 1;
        mTargetLevel = level;
    }
}
