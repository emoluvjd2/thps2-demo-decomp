// CRESAVE.cpp -- The screen that offers to save the career after a skater was
// built, because the skater is part of it. It is a code module of its own.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "CRESAVE.h"
#include "DBAPI.h"
#include "DIALOGBOX.h"
#include "FONTTOOLS.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MEMCARD.h"
#include "MENU.h"
#include "PAD.h"
#include "FRONTEND2STATE.h"
#include "PROMPTSCREENELEMENT.h"
#include "RELOC.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "UTILS.h"
#include "M3DSCREENELEMENT.h"
#include "MENUITEMS.h"
#include "COLORMENUITEM.h"
#include "FRONTTOOLS.h"

/** Entries of the menu. */
enum { SAVESKATER_SAVE = 0, SAVESKATER_CONTINUE = 1, SAVESKATER_ENTRIES = 2 };

/** What a press did on the screen. */
enum { SAVESKATER_WAITING = 0, SAVESKATER_DONE = 1, SAVESKATER_BACK = 2 };

/** Button prompts at the bottom of the screen. */
enum { PromptCount = 3 };

/** The menu for saving the career or going on without it. */
struct SaveSkaterScreen : ScreenElementList
{
    SaveSkaterScreen();
    ~SaveSkaterScreen();
    void draw(Sint32 x, Sint32 y);
    void update();
    /** Pass the buttons to the menu or the question, or go on with the save, whichever is shown. */
    Sint32 handlePress();
    Sint32 handleMenuPress();
    Sint32 handleQuestionPress();
    /** Run the memory card screen. */
    Sint32 updateSave();
    void drawMenu();
    void drawQuestion();
    void drawSave();

    /** What the screen shows. */
    enum { STATE_MENU, STATE_QUESTION, STATE_SAVING };

    Sprite2 *mBackground;
    Font mFont1;
    Font mFont2;
    VerticalMenu2 *mMenu;
    TextMenuProperties *mProps;
    /** The same with a red chosen entry. Made and deleted, but no entry has it. */
    TextMenuProperties *mpRedProps;
    TextMenuItem *mItem[SAVESKATER_ENTRIES];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    Sint32 mState;
    /** Asks whether to go on, as the skater will be lost. */
    DialogBox *mpQuestion;
    PromptScreenElement *mpPrompt[PromptCount];
};

static void SaveSkater_CleanUp(void);

/** Tell the main program what this code module offers. */
void SaveSkater_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = SaveSkater_CleanUp;
    pModule->user_functions[0] = SaveSkater_DoMainMenu;
}

/** Nothing is left to clean up when the module is thrown away. */
static void SaveSkater_CleanUp(void)
{
}

/** Run the screen for the main program, which gets its result. */
void SaveSkater_DoMainMenu(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = SaveSkater_Main();
}

/** Build the screen: background, fonts, menu, question and button prompts. */
SaveSkaterScreen::SaveSkaterScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mState = STATE_MENU;
    mBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mBackground->removeFromMemory();

    mFont1 = *FontManager::GetFont("s2font1.fnt");
    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.setRGB(128, 128, 128);
    mFont1.Shadow = false;
    mFont1.SpaceX = 0;
    mFont1.SpaceY = 0;
    mFont1.Scale = NormalTextScale;

    mFont2 = *FontManager::GetFont("s2font2.fnt");
    mFont2.JustX = JUST_LEFT;
    mFont2.JustY = JUST_BASELINE;
    mFont2.R = 128;
    mFont2.G = 128;
    mFont2.B = 128;
    mFont2.Shadow = false;
    mFont2.SpaceX = 0;

    for (Sint32 i = 0; i < SAVESKATER_ENTRIES; i++)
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

    mpRedProps = new TextMenuProperties;
    *mpRedProps = *mProps;
    mpRedProps->SelectedR = TitleRed;
    mpRedProps->SelectedG = TitleGreen;
    mpRedProps->SelectedB = TitleBlue;

    mItem[0] = new TextMenuItem(SAVESKATER_SAVE, GameText.pSaveSkaterIntoCareer, *mProps);
    mItem[1] = new TextMenuItem(SAVESKATER_CONTINUE, GameText.pContinueWithoutSaving, *mProps);

    for (Sint32 i = 0; i < SAVESKATER_ENTRIES; i++)
    {
        if (mItem[i]) mMenu->addItem(mItem[i]);
    }

    mpLeftArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mpRightArrow->removeFromMemory();
    mMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mMenu->activate();

    mpQuestion = new DialogBox(&mFont1, GameText.pUnsavedSkatersWillBeLost, 256, 120);

    mpPrompt[0] = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mFont2, 122, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[0]);
    mpPrompt[1] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 217, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[1]);
    mpPrompt[2] = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 323, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[2]);
}

/** Free the pictures, the menu and its entries, and the question. */
SaveSkaterScreen::~SaveSkaterScreen()
{
    delete mBackground;
    delete mMenu;
    delete mProps;
    delete mpRedProps;
    delete mpLeftArrow;
    delete mpRightArrow;
    for (Sint32 i = 0; i < SAVESKATER_ENTRIES; i++)
        delete mItem[i];
    delete mpQuestion;
}

/** Draw the menu, the question or the memory card screen, then prompts and background. */
void SaveSkaterScreen::draw(Sint32 x, Sint32 y)
{
    switch (mState)
    {
    case STATE_MENU: drawMenu(); break;
    case STATE_QUESTION: drawQuestion(); break;
    case STATE_SAVING: drawSave(); break;
    }
    ScreenElementList::draw(x, y);
    mBackground->draw(0, 0, 1);
}

/** Hide the prompts while the memory card screen shows its own. */
void SaveSkaterScreen::update()
{
    for (Sint32 i = 0; i < PromptCount; i++)
        mpPrompt[i]->mHide = mState == STATE_SAVING;
    ScreenElementList::update();
}

/** Pass the buttons to the menu or the question, or go on with the save, whichever is shown. */
Sint32 SaveSkaterScreen::handlePress()
{
    switch (mState)
    {
    case STATE_MENU: return handleMenuPress();
    case STATE_QUESTION: return handleQuestionPress();
    case STATE_SAVING: return updateSave();
    }
    return SAVESKATER_WAITING;
}

/** Handle the menu: X takes the highlighted entry and Triangle goes back. */
Sint32 SaveSkaterScreen::handleMenuPress()
{
    if (Pad[0].Up.Triggered || Pad[0].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    mMenu->processPress(Menu_GetPress(0, false));
    mMenu->update();

    if (Pad[0].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        switch (mMenu->getHighlighted())
        {
        case SAVESKATER_SAVE:
            MMU_InitSaveCareerScreen(STATUS_MEMCARDMENUS, STATUS_MEMCARDMENUS, 1);
            mState = STATE_SAVING;
            break;
        case SAVESKATER_CONTINUE:
            mpQuestion->setDefault(false);
            mState = STATE_QUESTION;
            break;
        }
    }
    if (Pad[0].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        return SAVESKATER_BACK;
    }
    return SAVESKATER_WAITING;
}

/** Handle the question: yes ends the screen, no returns to the menu. */
Sint32 SaveSkaterScreen::handleQuestionPress()
{
    if (Pad[0].Up.Triggered || Pad[0].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);
    Sint32 answer = mpQuestion->processPress(Menu_GetPress(0, false), BothPads);
    mpQuestion->update();
    if (answer == DIALOG_YES) return SAVESKATER_DONE;
    if (answer == DIALOG_NO) mState = STATE_MENU;
    return SAVESKATER_WAITING;
}

/** Run the memory card screen: a saved career ends the screen, backing out returns to the menu. */
Sint32 SaveSkaterScreen::updateSave()
{
    Sint32 result = MMU_UpdateIngameScreen();
    if (result == MEMRESULT_DONE)
    {
        MMU_FreeIngameScreen(MEMRESULT_DONE);
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        return SAVESKATER_DONE;
    }
    else if (result == MEMRESULT_BACK)
    {
        MMU_FreeIngameScreen(MEMRESULT_BACK);
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        mState = STATE_MENU;
    }
    return SAVESKATER_WAITING;
}

/** Draw the menu. */
void SaveSkaterScreen::drawMenu()
{
    mMenu->draw();
}

/** Draw the question. */
void SaveSkaterScreen::drawQuestion()
{
    mpQuestion->draw();
}

/** Draw the memory card screen. */
void SaveSkaterScreen::drawSave()
{
    MMU_DrawIngameScreen();
}

/**
 * Show the screen until the career was saved, the player goes on without it or
 * goes back, or the game is started over.
 *
 * @return MENU_BACK when the player went back, otherwise 0.
 */
Sint32 SaveSkater_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    SaveSkaterScreen *pScreen = new SaveSkaterScreen;

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 result;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();

        result = pScreen->handlePress();
        if (result == SAVESKATER_DONE || result == SAVESKATER_BACK || SoftReboot()) break;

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
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2tricks.fnt");

    if (result == SAVESKATER_BACK) return MENU_BACK;
    return 0;
}

// The rest of the module.
#include "FRONTTOOLS.cpp"
