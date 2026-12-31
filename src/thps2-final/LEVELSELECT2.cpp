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
#include "CCOMPETITION.h"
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
#include "PLAYERS.h"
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
#include "M3DSCREENELEMENT.h"
#include "MENUITEMS.h"
#include "LEVELSELECTSCREEN.h"
#include "LEVELPREVIEW.h"
#include "CUSTOMPARKMENU.h"
#include "SCREENELEMENTS.h"
#include "FRONTTOOLS.h"
#include "MEM.h"

/** Where the skaters' names are shown, and where they come in from. */
enum { ShownSkaterX = 427, EnteringSkaterX = 640 };

/** Where the names of the park and the city wait, left and right of the screen. */
enum { HiddenParkX = -262, HiddenCityX = SCREENWIDTH + 10 };

/** The globe is drawn in a box that reaches this far from its center. */
enum { GlobeHalfWidth = 65, GlobeHalfHeight = 40 };

/**
 * How far ahead the globe's target is kept while the level is nowhere on it. The globe
 * turns a quarter of that in each frame.
 */
enum { GlobeSpinSpeed = 64 };

/** This close to their place the globe and the crosshair jump to it. */
enum { SnapDistance = 3 };

/** Text scales of the skaters' names and of the chosen line of the park menu. */
enum { NameTextScale = 0xE00, HighlightedParkMenuScale = 0x1400 };

static void LevelSelect2_CleanUp(void);

/** Tell the main program what this code module offers. */
void LevelSelect2_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = LevelSelect2_CleanUp;
    pModule->user_functions[0] = LevelSelect2_DoLevelSelect_;
}

/** Nothing is left to clean up when the module is thrown away. */
static void LevelSelect2_CleanUp(void)
{
}

/** Run the level selection for the main program, which gets its result. */
void LevelSelect2_DoLevelSelect_(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = LevelSelect2_Main();
}

/**
 * Run the level selection.
 *
 * The goals of a level are read on the loading screen; the selection opens
 * again afterward.
 *
 * @return The chosen level, or MENU_BACK when the player went back.
 */
Sint32 LevelSelect2_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();
    Spool_RemoveUnusedTextures();
    Pal_RemoveUnusedPalettes();
    Pack_DefragmentFully();

    // Fill the video memory for textures, right of the picture, with dark red.
    RECT hidden;
    setRECT(&hidden, SCREENWIDTH, 0, SCREENWIDTH, PageSize);
    ClearImage(&hidden, 128, 0, 0);

    TheCompetition.mIntroSounded = false;

    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font3.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("ingame1.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    Utils_StopFade();

    Sint32 return_value;
    bool again = true;
    while (again)
    {
        return_value = MENU_BACK;
        LevelSelectScreen *pScreen = new LevelSelectScreen;
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);

        while (1)
        {
            FrontEnd2_UpdateMusicLoop();
            if (pScreen->isDone(&return_value)) break;

            GStartTime = Vblanks;
            Db_FlipClear();
            CalcPolyBufferEnd();
            Pad_Update();

            pScreen->update();
            pScreen->draw();
            DrawSync(0);
            Pause(1);

            // Show each picture for at least two vertical blanks.
            while (Vblanks < GStartTime + NormalFrameBlanks)
            {
            }

            Db_DisplayDraw();
            PollHost();
            if (SoftReboot()) break;
        }

        delete pScreen;

        if (return_value == LevelSelectViewGoals)
        {
            GGame = GAME_CAREER;
            GLevel = gSelectedLevelSave;
            Pack_DefragmentFully();
            LoadingScreen_StartLoading(LOADINGPROMPT_BACKOUTONLY);
            LoadingScreen_EndLoading();
        }
        else
            again = false;
    }

    if (return_value == MENU_BACK) Db_FlipClear();

    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font3.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("ingame1.fnt");
    FontManager::UnloadFont("s2tricks.fnt");
    Db_SkyColor = oldSkyColor;
    return return_value;
}

/**
 * Build the screen: background, fonts, button prompts, and an element for each
 * thing it shows. The career has a prompt for the goals, the skater's earnings
 * and the part of the level that is done; two players see both their skaters.
 */
LevelSelectScreen::LevelSelectScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    Spooler::SpoolMgr->Reset();

    mpBackground = new Sprite2("s2bgd3.bmp", 1, 0, 0);
    mpBackground->removeFromMemory();

    // Nothing is done with this font.
    FontManager::GetFont("mainf.fnt");

    mCareerFont = *FontManager::GetFont("s2font3.fnt");
    mCareerFont.JustX = JUST_LEFT;
    mCareerFont.JustY = JUST_BASELINE;
    mCareerFont.R = 128;
    mCareerFont.G = 128;
    mCareerFont.B = 128;
    mCareerFont.Shadow = false;
    mCareerFont.SpaceX = 0;
    mCareerFont.SpaceY = 0;
    mCareerFont.Scale = NormalTextScale;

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

    mParkMenuFont = *FontManager::GetFont("s2font1.fnt");
    mParkMenuFont.JustX = JUST_LEFT;
    mParkMenuFont.JustY = JUST_BASELINE;
    mParkMenuFont.setRGB(128, 128, 128);
    mParkMenuFont.Shadow = false;
    mParkMenuFont.SpaceX = -1;
    mParkMenuFont.SpaceY = 0;
    mParkMenuFont.Scale = NormalTextScale;

    mpPrompt[PROMPT_SELECT] = new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptSelect, &mFont2, 50, PromptY, StartAtHome, HiddenPromptY);
    mpPrompt[PROMPT_ACCEPT] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 156, PromptY, StartAtHome, HiddenPromptY);
    mpPrompt[PROMPT_BACK] = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 255, PromptY, StartAtHome, HiddenPromptY);
    mpPrompt[PROMPT_VIEW_GOALS] = new PromptScreenElement("s2prmpt0.bmp", GameText.pViewGoals, &mFont2, 336, PromptY, StartAtHome, HiddenPromptY);
    mpPrompt[PROMPT_PARK_SELECT] = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mFont2, 67, HiddenPromptY, StartAtHome, StartAtHome);

    if (FrontEnd2_GameMode != GAME_CAREER)
    {
        mpPrompt[PROMPT_SELECT]->mHomeX = 110;
        mpPrompt[PROMPT_ACCEPT]->mHomeX = 225;
        mpPrompt[PROMPT_BACK]->mHomeX = 335;
        mpPrompt[PROMPT_VIEW_GOALS]->mHomeY = HiddenPromptY;
        mpPrompt[PROMPT_PARK_SELECT]->mHomeX = mpPrompt[PROMPT_SELECT]->mHomeX + 16;
        for (Sint32 i = 0; i < NUM_PROMPTS; i++)
            mpPrompt[i]->SnapToHomeX();
    }

    if (FrontEnd2_GameMode == GAME_CAREER) addItem(new CareerScreenElement(&mCareerFont, 244, 133, 512, 133));

    mSkaterX = ShownSkaterX;
    if (FrontEnd2_GameMode == GAME_CAREER)
    {
        mpSkater1 = new SkaterNameScreenElement(false, ShownSkaterX, 119, EnteringSkaterX, StartAtHome);
        mpSkater2 = 0;
        addItem(mpSkater1);
    }
    else if (FrontEnd2_TwoPlayer)
    {
        mpSkater1 = new SkaterNameScreenElement(false, ShownSkaterX, 118, EnteringSkaterX, StartAtHome);
        addItem(mpSkater1);
        mpSkater2 = new SkaterNameScreenElement(true, ShownSkaterX, 180, EnteringSkaterX, StartAtHome);
        addItem(mpSkater2);
    }
    else
    {
        mpSkater1 = new SkaterNameScreenElement(false, ShownSkaterX, 180, EnteringSkaterX, StartAtHome);
        addItem(mpSkater1);
        mpSkater2 = 0;
    }

    mpGlobe = new GlobeScreenElement(367, 70, StartAtHome, StartAtHome);
    addItem(mpGlobe);

    mpLevelName = new LevelNameScreenElement(56, 35, StartAtHome, StartAtHome);
    addItem(mpLevelName);

    mpVideo = new VideoScreenElement(gSelectedLevelSave, true, 61, 126, -128, 126);
    addItem(mpVideo);

    mpGoal = new GoalScreenElement(gSelectedLevelSave, FrontEnd2_GameMode, 65, 46, StartAtHome, StartAtHome);
    addItem(mpGoal);

    mpParkMenu = new CustomParkMenu(&mParkMenuFont, 256, 120);
    addItem(mpParkMenu);
    mpParkMenu->mHide = 1;

    if (FrontEnd2_GameMode == GAME_CAREER)
    {
        mpPercentDone = new PromptScreenElement("s2lvgoal.bmp", "00%", &mFont2, 75, 106, StartAtHome, StartAtHome);
        addItem(mpPercentDone);
    }

    mState = STATE_LEVELS;
    mDone = false;
    mpParkLoader = 0;
    rotateLevel(0);
    Spooler::SpoolMgr->Spooool();
}

/**
 * Release what is not in the list of elements: the prompts, the background and
 * the screen that loads parks.
 */
LevelSelectScreen::~LevelSelectScreen()
{
    for (Sint32 i = 0; i < NUM_PROMPTS; i++)
        delete mpPrompt[i];
    delete mpBackground;
    delete mpParkLoader;
}

/**
 * Draw the screen, or the screen that loads parks in its place. The memory
 * card screen has prompts of its own.
 */
void LevelSelectScreen::draw()
{
    bool showPrompts = true;
    if (mpParkLoader) showPrompts = mpParkLoader->mSource != ParkLoader::FROM_CARD;
    if (showPrompts)
    {
        for (Sint32 i = 0; i < NUM_PROMPTS; i++)
            mpPrompt[i]->draw(0, 0);
    }

    if (mpParkLoader)
    {
        mpParkLoader->draw();
    }
    else
    {
        ScreenElementList::draw(0, 0);
        mpBackground->draw(0, 0, 1);
    }
}

/**
 * Let the pads work on the levels, the park menu or the screen that loads
 * parks, and move everything on. The second pad only counts for two players.
 */
void LevelSelectScreen::update()
{
    Spooler::SpoolMgr->Update();

    if (!FrontEnd2_TwoPlayer) Pad_ClearTriggers(&Pad[1]);

    switch (mState)
    {
    case STATE_LEVELS:
        if (Pad[0].Left.Triggered || Pad[1].Left.Triggered)
        {
            Pad[0].Left.Triggered = 0;
            Pad[1].Left.Triggered = 0;
            SFX_PlayX(SND_MENUCHANGE3, NormalSoundVolume, 0);
            rotateLevel(-1);
        }

        if (Pad[0].Right.Triggered || Pad[1].Right.Triggered)
        {
            Pad[0].Right.Triggered = 0;
            Pad[1].Right.Triggered = 0;
            SFX_PlayX(SND_MENUCHANGE3, NormalSoundVolume, 0);
            rotateLevel(1);
        }

        if (Pad[0].X.Triggered || Pad[0].Start.Triggered || Pad[1].X.Triggered || Pad[1].Start.Triggered)
        {
            Pad[0].X.Triggered = 0;
            Pad[1].X.Triggered = 0;
            Pad[0].Start.Triggered = 0;
            Pad[1].Start.Triggered = 0;

            if (gSelectedLevelSave == CUSTOMLEVEL)
            {
                if (IsLevelOpen(CUSTOMLEVEL, FrontEnd2_GameMode))
                {
                    if (mpSkater1) mpSkater1->mHomeX = HiddenSkaterX;
                    if (mpSkater2) mpSkater2->mHomeX = HiddenSkaterX;
                    mpParkMenu->mHide = 0;
                    mState = STATE_PARK_MENU;
                }
                else
                {
                    SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                }
            }
            else
            {
                if (IsLevelOpen(gSelectedLevelSave, FrontEnd2_GameMode))
                {
                    SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                    mDone = true;
                    mResult = gSelectedLevelSave;
                }
                else
                {
                    SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                }
            }
        }

        if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
        {
            Pad[0].Triangle.Triggered = 0;
            Pad[1].Triangle.Triggered = 0;
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            mResult = MENU_BACK;
            mDone = true;
        }

        if (Pad[0].Circle.Triggered && FrontEnd2_GameMode == GAME_CAREER)
        {
            Pad[0].Circle.Triggered = 0;
            if (!(gSelectedLevelSave >= LEVEL_CHOPPER_DROP && gSelectedLevelSave <= CUSTOMLEVEL))
            {
                SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                mResult = LevelSelectViewGoals;
                mDone = true;
            }
        }
        break;

    case STATE_PARK_MENU:
    {
        bool back = false;
        if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
        {
            Pad[0].Triangle.Triggered = 0;
            Pad[1].Triangle.Triggered = 0;
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            back = true;
        }

        Sint32 pad;
        switch (mpParkMenu->getChoice(&pad))
        {
        case CustomParkMenu::PARK_PLAY:
            mDone = true;
            mResult = gSelectedLevelSave;
            break;

        case CustomParkMenu::PARK_BACK: back = true; break;

        case CustomParkMenu::PARK_MEMORY_CARD:
            mState = STATE_LOAD_PARK;
            Spooler::SpoolMgr->Pause();
            GameFMV_StopFMV();
            mpParkLoader = new ParkLoader(ParkLoader::MEMORY_CARD, (Uint32 *)GenerateMap[0], 0, pad);
            break;

        case CustomParkMenu::PARK_PRE_MADE:
            mState = STATE_LOAD_PARK;
            Spooler::SpoolMgr->Pause();
            GameFMV_StopFMV();
            mpParkLoader = new ParkLoader(ParkLoader::LOAD_PC, (Uint32 *)GenerateMap[0], 0, pad);
            mpPrompt[PROMPT_SELECT]->mHomeY = HiddenPromptY;
            mpPrompt[PROMPT_PARK_SELECT]->mHomeY = PromptY;
            break;
        }

        if (back)
        {
            if (mpSkater1) mpSkater1->mHomeX = mSkaterX;
            if (mpSkater2) mpSkater2->mHomeX = mSkaterX;
            mpParkMenu->mHide = 1;
            mState = STATE_LEVELS;
        }
        break;
    }

    case STATE_LOAD_PARK:
        switch (mpParkLoader->update())
        {
        case ParkLoader::DONE:
            mpLevelName->refreshNames();
            GenerateMapState = MAP_PACKED;
            // Both ways lead back to the park menu.
        case ParkLoader::CANCELED:
            mState = STATE_PARK_MENU;
            delete mpParkLoader;
            mpParkLoader = 0;
            Spooler::SpoolMgr->Continue();
            mpPrompt[PROMPT_SELECT]->mHomeY = PromptY;
            mpPrompt[PROMPT_PARK_SELECT]->mHomeY = HiddenPromptY;
            mpVideo->SetLevel(gSelectedLevelSave);
            break;
        }
        break;
    }

    if (FrontEnd2_GameMode == GAME_CAREER) mpPercentDone->mHide = gSelectedLevelSave >= LEVEL_CHOPPER_DROP;

    for (Sint32 i = 0; i < NUM_PROMPTS; i++)
        mpPrompt[i]->update();
    ScreenElementList::update();
}

/** The level selection has nothing to do when its content changes. */
void LevelSelectScreen::refresh()
{
}

/**
 * Step to another level and show it. The secret levels are left out until they
 * are open.
 *
 * In the career the part of the level that is done is shown too: 90, 60 or 30
 * percent for a medal and ten more for all the cash icons in a competition,
 * elsewhere ten percent for each goal.
 *
 * @param dir  1 for the next level, -1 for the one before, 0 to stay.
 */
void LevelSelectScreen::rotateLevel(Sint32 dir)
{
    bool secret = false;
    do
    {
        gSelectedLevelSave += dir;
        if (gSelectedLevelSave > CUSTOMLEVEL)
            gSelectedLevelSave = 0;
        else if (gSelectedLevelSave < 0)
            gSelectedLevelSave = CUSTOMLEVEL;
        secret = gSelectedLevelSave >= LEVEL_CHOPPER_DROP && gSelectedLevelSave <= LEVEL_SKATE_HEAVEN;
    } while (secret && !IsLevelOpen(gSelectedLevelSave, FrontEnd2_GameMode));

    if (FrontEnd2_GameMode == GAME_CAREER)
    {
        if (secret || gSelectedLevelSave == CUSTOMLEVEL)
            mpPrompt[PROMPT_VIEW_GOALS]->mHomeY = HiddenPromptY;
        else
            mpPrompt[PROMPT_VIEW_GOALS]->mHomeY = PromptY;
    }

    mpLevelName->SetLevel(gSelectedLevelSave);
    mpGlobe->SetLevel(gSelectedLevelSave);
    mpVideo->SetLevel(gSelectedLevelSave);
    mpGoal->SetLevel(gSelectedLevelSave, dir < 0);

    SCharacterProgress *progress = Career_GetCharacterProgress(Get_Selected_Skater(0));
    Sint32 percent = 0;
    if (Levels[gSelectedLevelSave].isCompetition)
    {
        if (progress->GoalMask[gSelectedLevelSave] & (1 << MEDAL_GOLD))
            percent = 90;
        else if (progress->GoalMask[gSelectedLevelSave] & (1 << MEDAL_SILVER))
            percent = 60;
        else if (progress->GoalMask[gSelectedLevelSave] & (1 << MEDAL_BRONZE))
            percent = 30;
        if (progress->GoalMask[gSelectedLevelSave] & CareerLevelFinishedMask) percent += 10;
    }
    else
    {
        percent = Career_LevelTapes(progress, gSelectedLevelSave) * 10;
    }

    if (FrontEnd2_GameMode == GAME_CAREER)
    {
        char text[8];
        sprintf(text, "%2d%%", percent);
        mpPercentDone->setString(text);
    }
}

/**
 * Tell whether the player is done with the screen.
 *
 * @param return_value  Gets the level, MENU_BACK when the player went back, or
 *     LevelSelectViewGoals.
 */
bool LevelSelectScreen::isDone(Sint32 *return_value)
{
    *return_value = mResult;
    return mDone;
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

    // The number of the skater is not used: FrontEnd2_SkaterManager knows the name and the picture.
    Get_Selected_Skater(secondPlayer ? 1 : 0);

    char name[40];
    FrontEnd2_SkaterManager.GetSkaterName(secondPlayer, name);
    Sint32 used = copyNamePart(mNameString1, name, false);
    copyNamePart(mNameString2, name + used, true);

    mpFace = new SpriteScreenElement(FrontEnd2_SkaterManager.GetPortraitName(secondPlayer), 0, -32, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP);
    mpFirstName = new TextScreenElement(mNameString1, &mFont, -2, 4, -2, -20);
    mpLastName = new TextScreenElement(mNameString2, &mFont, -2, 14, -2, -30);

    if (secondPlayer) addItem(new SpriteScreenElement("s2versus.bmp", -76, -45, StartAtHome, StartAtHome, JUST_LEFT, JUST_TOP));
    addItem(mpFace);
    addItem(mpLastName);
    addItem(mpFirstName);
}

/**
 * The list of elements releases the picture and the names.
 */
SkaterNameScreenElement::~SkaterNameScreenElement()
{
}

/**
 * Copy the part of a skater's name that goes on one line.
 *
 * Spaces in front are left out. A line has up to nine letters and ends at the
 * last space or after a hyphen in them. An empty part becomes a space.
 *
 * @param pPart  Gets the part.
 * @param pName  What is left of the name.
 * @param lastPart  End the part with three dots if the name still goes on.
 * @return Length of the name up to where the next part starts.
 */
Sint32 SkaterNameScreenElement::copyNamePart(char *pPart, const char *pName, bool lastPart)
{
    const char *pText = pName;
    while (*pText == ' ')
        pText++;

    Sint32 length = 0;
    Sint32 lastSpace = 0;
    for (Sint32 i = 0;; i++)
    {
        if (pText[length] == ' ') lastSpace = length;
        if (i >= MaxShownLetters || pText[length] == 0) break;
        if (pText[length] == '-')
        {
            length++;
            break;
        }
        length++;
    }
    if (lastSpace) length = lastSpace;

    for (Sint32 i = 0; i < length; i++)
        *pPart++ = *pText++;
    if (length == 0) *pPart++ = ' ';

    if (lastPart && *pText)
    {
        for (Sint32 i = 0; i < 3; i++)
            *pPart++ = '.';
    }
    *pPart = 0;
    return pText - pName;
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

    mViewport.xR = 342;
    mViewport.yB = 120;
    mViewport.xL = 171;
    mViewport.yT = 0;
    mViewport.Hither = DefaultHither;
    mViewport.Yon = DefaultYon;
    mViewport.TanHalf = FullViewTanHalf;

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

    mGlobeRot = Levels[gSelectedLevelSave].map_loc[0];
    mCrossY = Levels[gSelectedLevelSave].map_loc[1];
    SetLevel(gSelectedLevelSave);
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
 * Turn the globe the short way round to the level, and move the crosshair to
 * its height. The globe keeps turning for a level that is nowhere on it.
 */
void GlobeScreenElement::update()
{
    mGlobeItem.Angles.vy = mGlobeRot;

    if (mTargetCrossY == NO_PLACE) mTargetGlobeRot = mGlobeRot + GlobeSpinSpeed;

    Sint32 diff = mTargetGlobeRot - mGlobeRot;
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

    if (diff >= -SnapDistance && diff <= SnapDistance) mGlobeRot = mTargetGlobeRot;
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
    if (diff >= -SnapDistance && diff <= SnapDistance) mCrossY = mTargetCrossY;
    mCrossY += diff >> 2;

    ScreenElement::update();
}

/**
 * Draw the globe in a box of 130 by 80 around the element, and the crosshair
 * over it unless the level is nowhere on the globe.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void GlobeScreenElement::draw(Sint32 x, Sint32 y)
{
    mViewport.xL = mScreenX + x - GlobeHalfWidth;
    mViewport.yT = mScreenY + y - GlobeHalfHeight;
    mViewport.xR = mScreenX + x + GlobeHalfWidth;
    mViewport.yB = mScreenY + y + GlobeHalfHeight;

    M3d_RenderSetup(MikeCamera, &mViewport, pDoubleBuffer->OrderingTable);
    M3d_Render(&mGlobeItem);
    M3d_RenderCleanup();

    if (mTargetCrossY != NO_PLACE) mpCrosshair->draw(mScreenX + x, mScreenY + mCrossY + y, 0);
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
 * Show the names of the chosen level and its city; they start off the screen
 * and slide in from both sides.
 *
 * @param homeX  X the element eases toward and rests at.
 * @param homeY  Y the element eases toward and rests at.
 * @param screenX  X the element starts at, or StartAtHome to start at homeX.
 * @param screenY  Y the element starts at, or StartAtHome to start at homeY.
 */
LevelNameScreenElement::LevelNameScreenElement(Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY) : ScreenElementList(homeX, homeY, screenX, screenY)
{
    mFont = *FontManager::GetFont("s2font1.fnt");
    mFont.JustX = JUST_LEFT;
    mFont.JustY = JUST_BASELINE;
    mFont.R = 128;
    mFont.G = 128;
    mFont.B = 128;
    mFont.Shadow = false;
    mFont.SpaceX = 0;
    mFont.SpaceY = 0;
    mFont.Scale = NormalTextScale;
    mSpacing = 20;

    mpPark = new NameScreenElement(Levels[gSelectedLevelSave].pLevelName, &mFont, true, HiddenParkX, 0, StartAtHome, StartAtHome);
    mpCity = new NameScreenElement(Levels[gSelectedLevelSave].pCityName, &mFont, false, HiddenCityX, 0, StartAtHome, StartAtHome);
    addItem(mpPark);
    addItem(mpCity);
    SetLevel(gSelectedLevelSave);
}

/**
 * The list of elements releases both names.
 */
LevelNameScreenElement::~LevelNameScreenElement()
{
}

/**
 * Change to the names of another level: first both names leave the screen, the
 * level's far enough for the longer of the old and the new name.
 *
 * @param level Level whose names come next.
 */
void LevelNameScreenElement::SetLevel(Sint32 level)
{
    mTargetLevel = level;
    mState = NAMES_LEAVE;

    Sint32 oldWidth = mFont.width(Levels[mLevel].pLevelName);
    Sint32 newWidth = mFont.width(Levels[mTargetLevel].pLevelName);
    Sint32 width = newWidth;
    if (width < oldWidth) width = oldWidth;
    mpPark->mHomeX = -width - 10 - mHomeX;
    mpCity->mHomeX = HiddenCityX - mHomeX;
}

/**
 * Move the names, at twice the speed of other elements, and put up the new ones
 * when both have left the screen.
 */
void LevelNameScreenElement::update()
{
    ScreenElementList::update();
    mpPark->update();
    mpCity->update();

    switch (mState)
    {
    case NAMES_ENTER:
    {
        Sint32 width = mFont.width(Levels[mTargetLevel].pLevelName);
        mLevel = mTargetLevel;
        mpPark->mHomeX = 0;
        mpCity->mHomeX = width + mSpacing;
        mpPark->setString(Levels[mLevel].pLevelName);
        mpCity->setString(Levels[mLevel].pCityName);
        mState = NAMES_STILL;
        break;
    }

    case NAMES_LEAVE:
        if (mpCity->mAtHome && mpPark->mAtHome) mState = NAMES_ENTER;
        break;
    }
}

/**
 * Put up the names of the level again after a park was loaded. The second name
 * is moved by its own width instead of the first one's, a mistake of the original.
 */
void LevelNameScreenElement::refreshNames()
{
    mpPark->setString(Levels[mLevel].pLevelName);
    mpCity->setString(Levels[mLevel].pCityName);
    mpCity->mHomeX = mpCity->width() + mSpacing;
}

/**
 * Build the menu with the entries for playing the park, going back, and loading
 * a park from a memory card or one that comes with the game.
 *
 * @param pFont  Font of the entries.
 * @param x  X of the menu's middle.
 * @param y  Y of the menu's middle.
 */
CustomParkMenu::CustomParkMenu(Font *pFont, Sint32 x, Sint32 y) : ScreenElementList(x, y, StartAtHome, StartAtHome)
{
    mpMenu = new ScrollingMenu2(x, y, 256, 100, JUST_CENTER, 3, 2, true);

    mpProps = new TextMenuProperties;
    mpProps->TheFont = *pFont;
    mpProps->TheFont.R = 128;
    mpProps->TheFont.G = 128;
    mpProps->TheFont.B = 128;
    mpProps->TheFont.Scale = NormalTextScale;
    mpProps->BigScale = HighlightedParkMenuScale;
    mpProps->NormalScale = NormalTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpItem[i] = 0;

    mpItem[0] = new TextMenuItem(PARK_PLAY, GameText.pPlay, *mpProps);
    mpItem[1] = new TextMenuItem(PARK_BACK, GameText.pMenuBack, *mpProps);
    mpItem[2] = new TextMenuItem(PARK_MEMORY_CARD, GameText.pMemoryCard, *mpProps);
    mpItem[3] = new TextMenuItem(PARK_PRE_MADE, GameText.pPreMadeParks, *mpProps);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpItem[i]) mpMenu->addItem(mpItem[i]);
    }
    mpMenu->activate();

    mChoice = 0;
    mParkEmpty = false;
}

/**
 * Release the menu with its entries and their style.
 */
CustomParkMenu::~CustomParkMenu()
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpItem[i];
    delete mpProps;
    delete mpMenu;
}

/** Move the highlight to the entry for playing. */
void CustomParkMenu::highlightPlay()
{
    mpMenu->setHighlighted(PARK_PLAY);
}

/**
 * Draw the menu and handle the pads, unless the menu is hidden. An empty park
 * cannot be played.
 *
 * @param x  X offset added to the element's screen position.
 * @param y  Y offset added to the element's screen position.
 */
void CustomParkMenu::draw(Sint32 x, Sint32 y)
{
    if (mHide) return;

    if (mParkEmpty != EmptyCustomPark)
    {
        mParkEmpty = EmptyCustomPark;
        mpItem[0]->Selectable = !mParkEmpty;
        if (mParkEmpty) mpMenu->setHighlighted(PARK_BACK);
    }
    mpMenu->draw();

    Sint32 press = Menu_GetPress(BothPads, false);
    if (press != PressNone) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
    mpMenu->processPress(press);
    mpMenu->update();

    mChoice = 0;
    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        if (Pad[0].X.Triggered)
        {
            Pad[0].X.Triggered = 0;
            mPad = 0;
        }
        if (Pad[1].X.Triggered)
        {
            Pad[1].X.Triggered = 0;
            mPad = 1;
        }
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        mChoice = mpMenu->getHighlighted();
    }

    ScreenElementList::draw(x, y);
}

/**
 * Return the entry the player has chosen.
 *
 * @param pPad  Gets the number of the pad that chose it.
 * @return One of the PARK_ numbers, or 0 while nothing is chosen.
 */
Sint32 CustomParkMenu::getChoice(Sint32 *pPad)
{
    *pPad = mPad;
    return mChoice;
}

// The rest of the module.
#include "LEVELVIDEO.cpp"
#include "LEVELGOAL.cpp"
#include "FRONTTOOLS.cpp"
