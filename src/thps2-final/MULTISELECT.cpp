// MULTISELECT.cpp -- The screen where two players choose the kind of game. It
// is a code module of its own.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "MULTISELECT.h"
#include "DBAPI.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MENU.h"
#include "PAD.h"
#include "PRE.h"
#include "PREMGR.h"
#include "PROMPTSCREENELEMENT.h"
#include "RELOC.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "UTILS.h"
#include "M3DSCREENELEMENT.h"
#include "MENUITEMS.h"
#include "FRONTTOOLS.h"

/** The menu with the two-player games. */
struct MultiSelectScreen : ScreenElementList
{
    MultiSelectScreen();
    ~MultiSelectScreen();
    void draw(Sint32 x, Sint32 y);
    void update();
    /** Handle both pads; returns one of the results below. */
    Sint32 handlePress();
    /** Game mode of the chosen line. */
    Sint32 GetGameMode();

    /** What the player did on this screen. */
    enum EResult { RESULT_NONE = 0, RESULT_ACCEPT = 1, RESULT_BACK = 2 };

    enum { MaxMenuItems = 10 };

    Sprite2 *mBackground;
    Font mFont2;
    VerticalMenu2 *mMenu;
    TextMenuProperties *mProps;
    TextMenuProperties *mTitleProps;
    VMenuItem *mItem[MaxMenuItems];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
};

static void MultiSelect_CleanUp(void);

/** Tell the main program what this code module offers. */
void MultiSelect_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = MultiSelect_CleanUp;
    pModule->user_functions[0] = MultiSelect_DoMainMenu;
}

/** Nothing is left to clean up when the module is thrown away. */
static void MultiSelect_CleanUp(void)
{
}

/** Run the screen for the main program, which gets its result. */
void MultiSelect_DoMainMenu(const Uint32 *, Uint32 *p_out)
{
    *p_out = MultiSelect_Main();
}

/** Load the pictures and set up the menu and the button prompts. */
MultiSelectScreen::MultiSelectScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    PREMgr->loadPRE("multisel.pre");

    mBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mBackground->removeFromMemory();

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

    mMenu = new VerticalMenu2(0, 0, SCREENWIDTH, SCREENHEIGHT, JUST_CENTER, JUST_CENTER, 3);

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
    mTitleProps->SelectedR = TitleRed;
    mTitleProps->SelectedG = TitleGreen;
    mTitleProps->SelectedB = TitleBlue;

    mItem[0] = new TitleMenuItem(MenuTitleId, GameText.pTwoPlayerGames, *mTitleProps, true);
    mItem[1] = new TextMenuItem(GAME_TRICK, GameText.pTrickAttack, *mProps);
    mItem[2] = new TextMenuItem(GAME_GRAFFITI, GameText.pGraffiti, *mProps);
    mItem[3] = new TextMenuItem(GAME_HORSE, GameText.pHorse, *mProps);
    mItem[4] = new TextMenuItem(GAME_TAG, GameText.pTag, *mProps);
    mItem[5] = new TextMenuItem(GAME_MULTI_FREE_SKATE, GameText.pFreeSkate, *mProps);
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mItem[i]) mMenu->addItem(mItem[i]);
    }

    mpLeftArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mpRightArrow->removeFromMemory();
    mMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mMenu->activate();

    addItem(new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mFont2, 118, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 218, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 327, PromptY, StartAtHome, HiddenPromptY));

    PREMgr->unloadPRE("multisel.pre");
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

/** Draw the screen at an offset, over a background that stays in place. */
void MultiSelectScreen::draw(Sint32 x, Sint32 y)
{
    ScreenElementList::draw(x, y);
    mBackground->draw(0, 0, 1);
}

/** Draw the menu, let either player move in it, and update the rest. */
void MultiSelectScreen::update()
{
    mMenu->draw();
    mMenu->processPress(Menu_GetAnyPress());
    mMenu->update();
    ScreenElementList::update();
}

/** Play the sounds of both pads and tell whether the players are done here. */
Sint32 MultiSelectScreen::handlePress()
{
    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        return RESULT_ACCEPT;
    }
    if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        return RESULT_BACK;
    }
    return RESULT_NONE;
}

/**
 * Game mode of the chosen line.
 *
 * @return Highlighted game mode, or NoMenuItem when no entry is highlighted.
 */
Sint32 MultiSelectScreen::GetGameMode()
{
    return mMenu->getHighlighted();
}

/**
 * Show the screen until the players choose a game or go back, or the game is
 * started over.
 *
 * @return MENU_BACK when they went back; otherwise 0.
 */
Sint32 MultiSelect_Main(void)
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
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();

        press = pMultiSelectScreen->handlePress();
        if (press == MultiSelectScreen::RESULT_ACCEPT)
        {
            gTheState = pMultiSelectScreen->GetGameMode();
            break;
        }
        if (press == MultiSelectScreen::RESULT_BACK)
        {
            gTheState = GAME_PRACTICE;
            break;
        }
        if (SoftReboot()) break;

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

    if (press == MultiSelectScreen::RESULT_BACK) return MENU_BACK;
    return 0;
}

// The rest of the module.
#include "FRONTTOOLS.cpp"
