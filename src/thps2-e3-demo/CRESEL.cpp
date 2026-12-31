// CRESEL.cpp -- The menu in front of the skater editor, where the player starts a new
// skater, goes on with the one he has, loads one or has one made up

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "CRESEL.h"
#include "CREATE.h"
#include "DBAPI.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "FRONTEND2STATE.h"
#include "MAIN.h"
#include "MEMCARD.h"
#include "MENU.h"
#include "PAD.h"
#include "PROMPTSCREENELEMENT.h"
#include "RELOC.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "UTILS.h"

/** Entries of the menu. */
enum { CUSTOMSKATER_NEW = 0, CUSTOMSKATER_EDIT = 1, CUSTOMSKATER_LOAD = 2, CUSTOMSKATER_RANDOM = 3 };

/** What a press did on the screen. */
enum { CUSTOMSKATER_WAITING = 0, CUSTOMSKATER_DONE = 1, CUSTOMSKATER_BACK = 2 };

/** The menu for starting, changing and loading the player's own skater. */
struct CustomSkaterSelectScreen : ScreenElementList
{
    /** Build the menu and the button prompts. */
    CustomSkaterSelectScreen();
    /** Free the pictures, the menu and its entries. */
    ~CustomSkaterSelectScreen();
    /** Draw the prompts or the memory card screen, over the background. */
    void draw(Sint32 x, Sint32 y);
    /** Draw and move the menu while it is shown. */
    void update();
    /** Run the memory card screen that loads a career. */
    Sint32 updateLoad();
    /** Handle the buttons, or the memory card screen when it is shown. */
    Sint32 handlePress();

    /** What the screen shows: its menu or the memory card screen. */
    enum { STATE_MENU = -1, STATE_LOADING = 0 };

    Sprite2 *mpBackground;
    Font mFont1;
    Font mFont2;
    VerticalMenu2 *mpMenu;
    TextMenuProperties *mpProps;
    enum { MaxMenuItems = 4 };
    TextMenuItem *mpItem[MaxMenuItems];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    Sint32 mState;
};

/**
 * Build the screen: background, fonts, the menu entries and the button prompts.
 */
CustomSkaterSelectScreen::CustomSkaterSelectScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mState = STATE_MENU;
    mpBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mpBackground->removeFromMemory();

    mFont1 = *FontManager::GetFont("mainf.fnt");
    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.R = 64;
    mFont1.G = 128;
    mFont1.B = 128;
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = SmallTextScale;

    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;

    mpMenu = new VerticalMenu2(0, 80, SCREENWIDTH, 160, JUST_CENTER, JUST_TOP, 3);

    mpProps = new TextMenuProperties;
    mpProps->TheFont = mFont1;
    mpProps->TheFont.R = 128;
    mpProps->TheFont.G = 128;
    mpProps->TheFont.B = 128;
    mpProps->TheFont.Scale = SmallTextScale;
    mpProps->BigScale = SmallTextScale;
    mpProps->NormalScale = SmallTextScale;

    mpItem[0] = new TextMenuItem(CUSTOMSKATER_NEW, "new skater", *mpProps);
    mpItem[1] = new TextMenuItem(CUSTOMSKATER_EDIT, "edit current", *mpProps);
    mpItem[2] = new TextMenuItem(CUSTOMSKATER_LOAD, "load skater", *mpProps);
    mpItem[3] = new TextMenuItem(CUSTOMSKATER_RANDOM, "random skater", *mpProps);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpMenu->addItem(mpItem[i]);

    mpLeftArrow = new Sprite2("s2arrow2.bmp", 1, 0, 0);
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow1.bmp", 1, 0, 0);
    mpRightArrow->removeFromMemory();
    mpMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpMenu->activate();

    addItem(new PromptScreenElement("s2prmpt5.bmp", "select", &mFont2, 122, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt1.bmp", "accept", &mFont2, 217, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt2.bmp", "back", &mFont2, 323, PromptY, StartAtHome, HiddenPromptY));
}

/** Free the pictures, the menu and its entries. */
CustomSkaterSelectScreen::~CustomSkaterSelectScreen()
{
    delete mpBackground;
    delete mpMenu;
    delete mpProps;
    delete mpLeftArrow;
    delete mpRightArrow;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpItem[i];
}

/** Draw the prompts or the memory card screen, and the background behind them. */
void CustomSkaterSelectScreen::draw(Sint32 x, Sint32 y)
{
    if (mState == STATE_LOADING)
        MMU_DrawIngameScreen();
    else if (mState == STATE_MENU)
        ScreenElementList::draw(x, y);
    mpBackground->draw(0, 0, 1);
}

/** Draw and move the menu while it is shown. */
void CustomSkaterSelectScreen::update()
{
    if (mState == STATE_MENU)
    {
        mpMenu->draw();
        mpMenu->processPress(Menu_GetPress(0));
        mpMenu->update();
        ScreenElementList::update();
    }
}

/**
 * Run the memory card screen that loads a career with the player's skater. A loaded
 * career ends this screen as well; backing out returns to the menu.
 */
Sint32 CustomSkaterSelectScreen::updateLoad()
{
    Sint32 result = MMU_UpdateIngameScreen();
    if (result == MEMRESULT_DONE)
    {
        MMU_FreeIngameScreen(MEMRESULT_DONE);
        mState = STATE_MENU;
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return CUSTOMSKATER_DONE;
    }
    else if (result == MEMRESULT_BACK)
    {
        MMU_FreeIngameScreen(MEMRESULT_BACK);
        mState = STATE_MENU;
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
    }
    return CUSTOMSKATER_WAITING;
}

/**
 * Handle the buttons of the first pad: X takes the highlighted entry and Triangle
 * goes back. While the memory card screen is shown, that is run instead.
 * Returns a CUSTOMSKATER_ value.
 */
Sint32 CustomSkaterSelectScreen::handlePress()
{
    if (Pad[0].Up.Triggered || Pad[0].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    switch (mState)
    {
    case STATE_MENU:
        if (Pad[0].X.Triggered)
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            Pad[0].X.Triggered = 0;
            switch (mpMenu->getHighlighted())
            {
            case CUSTOMSKATER_NEW: Create_InitSystem(); return CUSTOMSKATER_DONE;
            case CUSTOMSKATER_EDIT: return CUSTOMSKATER_DONE;
            case CUSTOMSKATER_LOAD:
                MMU_InitLoadCareerScreen();
                mState = STATE_LOADING;
                break;
            case CUSTOMSKATER_RANDOM: Create_RandomizeSkater(); return CUSTOMSKATER_DONE;
            }
        }
        else if (Pad[0].Triangle.Triggered)
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            Pad[0].Triangle.Triggered = 0;
            return CUSTOMSKATER_BACK;
        }
        break;
    case STATE_LOADING: return updateLoad();
    }
    return CUSTOMSKATER_WAITING;
}

/**
 * Show the menu until the player takes an entry or goes back. Returns MENU_BACK when
 * the player went back, otherwise 0.
 */
Sint32 CustomSkaterSelect_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    CustomSkaterSelectScreen *pScreen = new CustomSkaterSelectScreen;

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 press;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();

        press = pScreen->handlePress();
        if (press == CUSTOMSKATER_DONE || press == CUSTOMSKATER_BACK) break;

        pScreen->update();
        pScreen->draw(0, 0);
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
    delete pScreen;
    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2tricks.fnt");

    if (press == CUSTOMSKATER_BACK) return MENU_BACK;
    return 0;
}
