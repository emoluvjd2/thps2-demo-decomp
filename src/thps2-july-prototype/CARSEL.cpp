// CARSEL.cpp -- The career screen, where the player continues a career, starts a
// new one or loads one

#include "TYPES.h"
#include "globals.h"
#include <STDIO.H>
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "CARSEL.h"
#include "CAREER.h"
#include "DBAPI.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "FRONTPRE.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MEMCARD.h"
#include "MENU.h"
#include "PAD.h"
#include "PRE.h"
#include "PREMGR.h"
#include "PROMPTSCREENELEMENT.h"
#include "RELOC.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "SPOOLSTATE.h"
#include "UTILS.h"

/** Entries of the career menu. */
enum {
    CAREERSELECT_NEWCAREER = 0,
    CAREERSELECT_LOADCAREER = 1,
    /** The menu has no entry for this, so nothing here ever saves. */
    CAREERSELECT_SAVECAREER = 2,
    CAREERSELECT_CONTINUECAREER = 3,
    /** Makes up a career for every skater. The menu has no entry for this either. */
    CAREERSELECT_RANDOMCAREER = 4
};

/** What a press did on the career screen. */
enum { CAREERSELECT_WAITING = 0, CAREERSELECT_DONE = 1, CAREERSELECT_BACK = 2 };

/** The menu for continuing, starting and loading a career. */
struct CareerSelectScreen : ScreenElementList
{
    /** Build the menu and the button prompts. */
    CareerSelectScreen();
    /** Free the pictures, the menu and its entries. */
    ~CareerSelectScreen();
    /** Draw the prompts or the memory card screen, over the background. */
    void draw(Sint32 x, Sint32 y);
    /** Draw and move the menu while it is shown. */
    void update();
    /** Run the memory card screen that saves the career. It is never opened. */
    Sint32 updateSave();
    /** Run the memory card screen that loads a career. */
    Sint32 updateLoad();
    /** Handle the buttons, or the memory card screen when it is shown. */
    Sint32 handlePress();
    /** Start loading the skater selection, unless a career was loaded. */
    void InitEndProcess(Sint32 press);
    /** Return whether the screen can be left. */
    Sint32 EndProcess();

    /**
     * What the screen shows: its menu, one of the memory card screens, or the menu
     * without its cursor while the skater selection loads. The name of the last one
     * is a best guess.
     */
    enum { STATE_MENU = -1, STATE_LOADING = 1, STATE_SAVING = 2, STATE_LEAVING = 5 };

    Sprite2 *mBackground;
    Font mFont1;
    Font mFont2;
    VerticalMenu2 *mMenu;
    TextMenuProperties *mProps;
    enum { MaxMenuItems = 5 };
    TextMenuItem *mItem[MaxMenuItems];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    FrontPreLoader mFrontPreLoader;
    /** Whether the player made a choice, so that the screen closes when loading is done. */
    bool mFinishUp;
    Sint32 mState;
    /** Whether a career was loaded from a memory card. */
    Sint32 mCareerLoaded;
};

static void CareerSelect_CleanUp(void);

/** Tell the main program what this code module offers. */
void CareerSelect_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = CareerSelect_CleanUp;
    pModule->user_functions[0] = CareerSelect_DoMainMenu;
}

/** Nothing is left to clean up when the module is thrown away. */
static void CareerSelect_CleanUp(void)
{
}

/** Run the career screen for the main program, which gets its result. */
void CareerSelect_DoMainMenu(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = CareerSelect_Main();
}

/**
 * Build the career screen: background, fonts, the menu entries and the button
 * prompts.
 */
CareerSelectScreen::CareerSelectScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    PREMgr->loadPRE("carsel.pre");

    mState = STATE_MENU;
    mCareerLoaded = 0;
    mBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mBackground->removeFromMemory();
    mFinishUp = false;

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

    mMenu = new VerticalMenu2(0, 80, SCREENWIDTH, 160, JUST_CENTER, JUST_TOP, 3);

    mProps = new TextMenuProperties;
    mProps->TheFont = mFont1;
    mProps->TheFont.R = 128;
    mProps->TheFont.G = 128;
    mProps->TheFont.B = 128;
    mProps->TheFont.Scale = SmallTextScale;
    mProps->BigScale = SmallTextScale;
    mProps->NormalScale = SmallTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mItem[i] = 0;

    mItem[0] = new TextMenuItem(CAREERSELECT_CONTINUECAREER, GameText.pContinueCareer, *mProps);
    mItem[1] = new TextMenuItem(CAREERSELECT_NEWCAREER, GameText.pNewCareer, *mProps);
    mItem[2] = new TextMenuItem(CAREERSELECT_LOADCAREER, GameText.pLoadCareer, *mProps);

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

    addItem(new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mFont2, 122, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 217, PromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 323, PromptY, StartAtHome, HiddenPromptY));

    PREMgr->unloadPRE("carsel.pre");
}

/** Free the pictures, the menu and its entries. */
CareerSelectScreen::~CareerSelectScreen()
{
    delete mBackground;
    delete mMenu;
    delete mProps;
    delete mpLeftArrow;
    delete mpRightArrow;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mItem[i];
}

/** Draw the prompts or the memory card screen, and the background behind them. */
void CareerSelectScreen::draw(Sint32 x, Sint32 y)
{
    if (mState == STATE_SAVING)
        MMU_DrawIngameScreen();
    else if (mState == STATE_LOADING)
        MMU_DrawIngameScreen();
    else
        ScreenElementList::draw(x, y);
    mBackground->draw(0, 0, 1);
}

/** Draw and move the menu while it is shown. When the screen is left, it can no longer be used. */
void CareerSelectScreen::update()
{
    if (mState == STATE_MENU)
    {
        mMenu->draw();
        mMenu->processPress(Menu_GetPress(0));
        mMenu->update();
        ScreenElementList::update();
    }
    if (mState == STATE_LEAVING)
    {
        mMenu->draw();
        ScreenElementList::update();
    }
}

/**
 * Run the memory card screen that saves the career, and return to the menu after
 * it. This never happens: the menu has no entry that opens it.
 */
Sint32 CareerSelectScreen::updateSave()
{
    Sint32 result = MMU_UpdateIngameScreen();
    if (result == MEMRESULT_DONE)
    {
        MMU_FreeIngameScreen(MEMRESULT_DONE);
        mState = STATE_MENU;
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
    }
    else if (result == MEMRESULT_BACK)
    {
        MMU_FreeIngameScreen(MEMRESULT_BACK);
        mState = STATE_MENU;
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
    }
    return CAREERSELECT_WAITING;
}

/**
 * Run the memory card screen that loads a career. A loaded career ends the
 * career screen as well; backing out returns to the menu.
 */
Sint32 CareerSelectScreen::updateLoad()
{
    Sint32 result = MMU_UpdateIngameScreen();
    if (result == MEMRESULT_DONE)
    {
        MMU_FreeIngameScreen(MEMRESULT_DONE);
        mState = STATE_MENU;
        mCareerLoaded = 1;
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return CAREERSELECT_DONE;
    }
    else if (result == MEMRESULT_BACK)
    {
        MMU_FreeIngameScreen(MEMRESULT_BACK);
        mState = STATE_MENU;
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
    }
    return CAREERSELECT_WAITING;
}

/**
 * Handle the buttons of the first pad: X takes the highlighted entry and
 * Triangle goes back. While a memory card screen is shown, that is run instead.
 * Returns a CAREERSELECT_ value; in any other state nothing is returned.
 */
Sint32 CareerSelectScreen::handlePress()
{
    switch (mState)
    {
    case STATE_LEAVING: return CAREERSELECT_WAITING;
    case STATE_MENU:
        if (Pad[0].Up.Triggered || Pad[0].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
        if (Pad[0].X.Triggered)
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            Pad[0].X.Triggered = 0;
            switch (mMenu->getHighlighted())
            {
            case CAREERSELECT_NEWCAREER: Career_Init(); return CAREERSELECT_DONE;
            case CAREERSELECT_CONTINUECAREER: return CAREERSELECT_DONE;
            case CAREERSELECT_LOADCAREER:
                MMU_InitLoadCareerScreen(true, true);
                mState = STATE_LOADING;
                break;
            case CAREERSELECT_SAVECAREER:
                MMU_InitSaveCareerScreen(STATUS_MEMCARDMENUS, STATUS_MEMCARDMENUS, 1);
                mState = STATE_SAVING;
                break;
            case CAREERSELECT_RANDOMCAREER:
                Career_MakeUpProgress();
                MMU_CareerLoaded(&GCareer);
                return CAREERSELECT_WAITING;
            }
        }
        else if (Pad[0].Triangle.Triggered)
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            Pad[0].Triangle.Triggered = 0;
            return CAREERSELECT_BACK;
        }
        return CAREERSELECT_WAITING;
    case STATE_LOADING: return updateLoad();
    case STATE_SAVING: return updateSave();
    }
}

/**
 * Start loading the skater selection when the player goes on with the career he
 * has or starts a new one, and mark the screen as finishing.
 *
 * @param press  What the player did, as handlePress returned it.
 */
void CareerSelectScreen::InitEndProcess(Sint32 press)
{
    if (press == CAREERSELECT_DONE && !mCareerLoaded)
    {
        printf("begin load %d\n", SpoolerBlocksFileIO);
        mFrontPreLoader.BeginLoad(SKATER_SELECT);
        mState = STATE_LEAVING;
    }
    mFinishUp = true;
}

/**
 * Tell whether the screen can be left: at once after a career was loaded, otherwise
 * when the player made a choice and the loading is done.
 */
Sint32 CareerSelectScreen::EndProcess()
{
    if (mCareerLoaded) return 1;
    if (!mFinishUp) return 0;
    return mFrontPreLoader.DoneLoading();
}

/**
 * Show the career screen until the player takes an entry or goes back, or the
 * game is started over. Returns -1 when the player went back, otherwise 0.
 */
Sint32 CareerSelect_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    CareerSelectScreen *pScreen = new CareerSelectScreen;

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 result;
    Sint32 choice;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();

        result = pScreen->handlePress();
        if (result == CAREERSELECT_DONE)
        {
            pScreen->InitEndProcess(CAREERSELECT_DONE);
            choice = CAREERSELECT_DONE;
        }
        else if (result == CAREERSELECT_BACK)
        {
            pScreen->InitEndProcess(CAREERSELECT_BACK);
            choice = CAREERSELECT_BACK;
        }
        if (pScreen->EndProcess())
        {
            printf("end process %d\n", SpoolerBlocksFileIO);
            break;
        }
        if (SoftReboot()) break;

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

    if (choice == CAREERSELECT_BACK) return MENU_BACK;
    return 0;
}
