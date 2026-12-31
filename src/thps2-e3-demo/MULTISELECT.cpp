// MULTISELECT.cpp -- Multiplayer game-mode selection screen.

#include "TYPES.h"
#include "SCREENTOOLS.h"
#include "FRONTPRE.h"
#include "PROMPTSCREENELEMENT.h"
#include "FRONTSCREENS.h"
#include "MENU.h"
#include "IMAGE.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "MAIN.h"
#include "PAD.h"
#include "UTILS.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "DBAPI.h"
#include "FRONTEND2.h"
#include "globals.h"
#include "MULTISELECT.h"
#include "FRONTEND2STATE.h"
#include "LOCALTXT.h"
#include "PRE.h"
#include "PREMGR.h"
#include "RELOC.h"

/** What the player did on the screen. */
enum EMultiSelectResult { RESULT_NONE = 0, RESULT_ACCEPT = 1, RESULT_BACK = 2 };

/** The menu with the two-player games. */
struct MultiSelectScreen : ScreenElementList
{
    MultiSelectScreen();
    ~MultiSelectScreen();
    /** Handle the first pad; returns one of the results above. */
    Sint32 handlePress();
    void draw(Sint32 x, Sint32 y);
    void update();
    /** Game mode of the chosen line. */
    Sint32 GetGameMode();
    /** Start loading what the choice needs. */
    void InitEndProcess(Sint32 press);
    /** Return whether the screen can be left. */
    Sint32 EndProcess();

    /** Most lines of the menu. */
    enum { MaxMenuItems = 10 };

    Sprite2 *mBackground;
    Font mFont2;
    VerticalMenu2 *mMenu;
    TextMenuProperties *mProps;
    /** Look of the two titles between the games. */
    TextMenuProperties *mTitleProps;
    VMenuItem *mItem[MaxMenuItems];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    FrontPreLoader mFrontPreLoader;
    bool mFinishUp;
};

/** Load the pictures and set up the menu and the button prompts. Only trick attack and graffiti can be chosen. */
MultiSelectScreen::MultiSelectScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mBackground->removeFromMemory();
    mFinishUp = false;

    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mItem[i] = 0;

    mMenu = new VerticalMenu2(0, 50, SCREENWIDTH, 190, JUST_CENTER, JUST_TOP, 3);

    mProps = new TextMenuProperties;
    mProps->TheFont = *FontManager::GetFont("mainf.fnt");
    mProps->TheFont.JustX = JUST_CENTER;
    mProps->TheFont.JustY = JUST_BASELINE;
    mProps->TheFont.setRGB(128, 128, 128);
    mProps->TheFont.SpaceX = 0;
    mProps->TheFont.SpaceY = 0;
    mProps->TheFont.Shadow = false;
    mProps->TheFont.Scale = SmallTextScale;
    mProps->BigScale = SmallTextScale;
    mProps->NormalScale = SmallTextScale;

    mTitleProps = new TextMenuProperties;
    *mTitleProps = *mProps;
    mTitleProps->SelectedR = 64;
    mTitleProps->SelectedG = 128;
    mTitleProps->SelectedB = 128;

    mItem[0] = new TitleMenuItem(MenuTitleId, "splitscreen modes", *mTitleProps);
    mItem[0]->Selectable = false;
    mItem[1] = new TextMenuItem(GAME_TRICK, "trick attack", *mProps);
    mItem[2] = new TextMenuItem(GAME_GRAFFITI, "graffiti", *mProps);
    mItem[3] = new TextMenuItem(GAME_TAG, "tag", *mProps);
    mItem[3]->Selectable = false;
    mItem[4] = new TitleMenuItem(MenuTitleId, "multiplayer modes", *mTitleProps);
    mItem[4]->Selectable = false;
    mItem[5] = new TextMenuItem(GAME_CONTEST, "contest", *mProps);
    mItem[5]->Selectable = false;
    mItem[6] = new TextMenuItem(GAME_HORSE, "horse", *mProps);
    mItem[6]->Selectable = false;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mItem[i]) mMenu->addItem(mItem[i]);
    }

    mpLeftArrow = new Sprite2("s2arrow2.bmp", 1, 0, 0);
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow1.bmp", 1, 0, 0);
    mpRightArrow->removeFromMemory();
    mMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mMenu->activate();

    addItem(new PromptScreenElement("s2prmpt4.bmp", "select", &mFont2, 115, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt1.bmp", "accept", &mFont2, 228, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt2.bmp", "back", &mFont2, 333, PromptY, StartAtHome, HiddenPromptY));
}

/** Free the background and everything of the menu. */
MultiSelectScreen::~MultiSelectScreen()
{
    delete mBackground;
    delete mMenu;
    delete mProps;
    delete mTitleProps;
    delete mpLeftArrow;
    delete mpRightArrow;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mItem[i];
}

/**
 * Draws the child elements, then the full-screen background.
 *
 * @param x  Horizontal offset applied to the child elements; the background
 *           is always drawn at the screen origin.
 * @param y  Vertical offset applied to the child elements.
 */
void MultiSelectScreen::draw(Sint32 x, Sint32 y)
{
    ScreenElementList::draw(x, y);
    mBackground->draw(0, 0, 1);
}

/** Draws the menu, lets the player move in it, and updates the rest of the screen. */
void MultiSelectScreen::update()
{
    mMenu->draw();
    mMenu->processPress(Menu_GetPress(0));
    mMenu->update();
    ScreenElementList::update();
}

/**
 * Reads the first pad's triggers for the mode screen.
 *
 * Up or Down plays the sound of moving in a menu; X plays the accept sound and Triangle
 * the back sound, each consuming its trigger. Once a choice was made, all buttons are ignored.
 *
 * @return What the player did: accepted with X, went back with Triangle, or neither.
 */
Sint32 MultiSelectScreen::handlePress()
{
    if (mFinishUp)
    {
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return RESULT_NONE;
    }

    if (Pad[0].Up.Triggered != 0 || Pad[0].Down.Triggered != 0)
    {
        SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    }
    if (Pad[0].X.Triggered != 0)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        return RESULT_ACCEPT;
    }
    if (Pad[0].Triangle.Triggered != 0)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        return RESULT_BACK;
    }
    return RESULT_NONE;
}

/**
 * Returns the game mode of the highlighted menu entry, which is that item's ID.
 *
 * @return Highlighted game mode, or NoMenuItem when no entry is highlighted.
 */
Sint32 MultiSelectScreen::GetGameMode()
{
    return mMenu->getHighlighted();
}

/**
 * Starts the front-end preload when the selection was confirmed, and marks
 * the screen as finishing.
 *
 * @param press  What the player did, as handlePress returned it.
 */
void MultiSelectScreen::InitEndProcess(Sint32 press)
{
    if (press == RESULT_ACCEPT) mFrontPreLoader.BeginLoad(SKATER_SELECT);
    mFinishUp = true;
}

/**
 * Tells whether the screen can be left: only after InitEndProcess, and when the
 * preloader is done.
 */
Sint32 MultiSelectScreen::EndProcess()
{
    if (!mFinishUp) return 0;
    return mFrontPreLoader.DoneLoading();
}

/**
 * Runs the multiplayer game-mode screen until the player accepts or backs out
 * and the screen's finishing preload completes.
 *
 * The sky is blacked out and the screen's two fonts are loaded for its
 * lifetime, and each frame waits for at least two vertical blanks.
 *
 * @param pGameMode  Receives the highlighted game mode on accept, or
 *                   GAME_PRACTICE when the player backs out.
 * @return MENU_BACK when the player backs out; otherwise 0.
 */
Sint32 MultiSelect_Main(Sint32 *pGameMode)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;

    Db_UpdateSky();

    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");

    MultiSelectScreen *pMultiSelectScreen = new MultiSelectScreen;

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 press;
    Sint32 exitPress;
    while (true)
    {
        FrontEnd2_UpdateMusicLoop();

        GStartTime = Vblanks;

        Db_FlipClear();
        Pad_Update();

        press = pMultiSelectScreen->handlePress();
        if (press == RESULT_ACCEPT)
        {
            *pGameMode = pMultiSelectScreen->GetGameMode();
            pMultiSelectScreen->InitEndProcess(RESULT_ACCEPT);
            exitPress = RESULT_ACCEPT;
        }
        else if (press == RESULT_BACK)
        {
            *pGameMode = GAME_PRACTICE;
            pMultiSelectScreen->InitEndProcess(RESULT_BACK);
            exitPress = RESULT_BACK;
        }

        // Leave the loop once the end process has completed.
        if (pMultiSelectScreen->EndProcess() != 0)
        {
            break;
        }

        pMultiSelectScreen->update();
        pMultiSelectScreen->draw(0, 0);

        DrawSync(0);
        Pause(1);

        // Show each picture for at least two vertical blanks.
        while (Vblanks < GStartTime + NormalFrameBlanks)
        {
        }

        Db_DisplayDraw();
        PollHost();
    }

    Db_SkyColor = oldSkyColor;
    delete pMultiSelectScreen;
    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");

    if (exitPress == RESULT_BACK) return MENU_BACK;
    return 0;
}
