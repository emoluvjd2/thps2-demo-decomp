// CRESEL.cpp -- The roster of the player's own skaters, where a slot is chosen
// for the skater editor, a skater is deleted, or one is taken from a career on
// a memory card. It is a code module of its own.

#include "CRESEL.h"
#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <STDIO.H>
#include "CAREER.h"
#include "CREATE.h"
#include "DBAPI.h"
#include "DIALOGBOX.h"
#include "FRONT.h"
#include "FRONTEND2.h"
#include "IMAGE.h"
#include "LOCALTXT.h"
#include "FRONTEND2STATE.h"
#include "MAIN.h"
#include "MEM.h"
#include "MEMCARD.h"
#include "MENU.h"
#include "PAD.h"
#include "PLAYERS.h"
#include "PROMPTSCREENELEMENT.h"
#include "RELOC.h"
#include "SCREENTOOLS.h"
#include "SFX.h"
#include "TRICKDATABASE.h"
#include "UTILS.h"
#include "M3DSCREENELEMENT.h"
#include "MENUITEMS.h"
#include "COLORMENUITEM.h"
#include "FRONTTOOLS.h"

/** What a press did on the roster. */
enum { ROSTER_WAITING = 0, ROSTER_CHOSEN = 1, ROSTER_BACK = 2 };

/** Menu entries that are no slot. */
enum { ENTRY_TITLE = MenuTitleId, ENTRY_BACK = -3 };

/** The menu of the player's skaters, and the one of the skaters in a loaded career. */
struct CustomSkaterSelectScreen : ScreenElementList
{
    CustomSkaterSelectScreen();
    ~CustomSkaterSelectScreen();
    void draw(Sint32 x, Sint32 y);
    void update();
    /** Run the memory card screen that loads a career. */
    Sint32 updateLoad();
    /** Run the memory card screen that saves the career. */
    Sint32 updateSave();
    /** Handle the buttons, or the memory card screen when it is shown. */
    Sint32 handlePress();
    /** Take back the player's own career after another one was loaded. */
    void restoreCareer();
    /** Copy a skater of the loaded career to a slot of the player's own career. */
    void takeSkater(Sint32 fromSlot, Sint32 toSlot);

    /** What the screen shows. */
    enum {
        STATE_ROSTER = 0,
        /** Ask whether a skater may be overwritten. */
        STATE_ASK_OVERWRITE = 1,
        STATE_LOADING = 2,
        /** Choose a skater of the loaded career. */
        STATE_LOADED_ROSTER = 3,
        STATE_ASK_DELETE = 4,
        /** Ask whether to save the career without the deleted skater. */
        STATE_ASK_SAVE = 5,
        STATE_SAVING = 6
    };

    enum { PROMPT_SELECT = 0, PROMPT_DELETE = 1, PROMPT_LOAD = 2, PROMPT_ACCEPT = 3, PROMPT_BACK = 4, PromptCount = 5 };

    enum { WarningLineCount = 4 };

    Sprite2 *mpBackground;
    Font mFont1;
    Font mFont2;
    Font mFont3;
    VerticalMenu2 *mpMenu;
    TextMenuItem *mpItem[MaxMenuItems];
    VerticalMenu2 *mpLoadedMenu;
    TextMenuItem *mpLoadedItem[MaxMenuItems];
    TextMenuProperties *mpProps;
    TextMenuProperties *mpTitleProps;
    /** Dim colors; no entry uses them. */
    TextMenuProperties *mpDimProps;
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    Sint32 mState;
    /** State the screen changes to at the next update. */
    Sint32 mNextState;
    DialogBox *mpDialog;
    /** The warning that a skater will be overwritten. */
    TextScreenElement *mpWarning[WarningLineCount];
    /** The player's own career while another one is loaded. */
    SCareer *mpCareer;
    PromptScreenElement *mpPrompt[PromptCount];
};

static void CustomSkaterSelect_CleanUp(void);

/** Tell the main program what this code module offers. */
void CustomSkaterSelect_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = CustomSkaterSelect_CleanUp;
    pModule->user_functions[0] = CustomSkaterSelect_DoSelect;
}

/** Nothing is left to clean up when the module is thrown away. */
static void CustomSkaterSelect_CleanUp(void)
{
}

/** Run the roster for the main program, which gets its result. */
void CustomSkaterSelect_DoSelect(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = CustomSkaterSelect_Main();
}

/**
 * Build the roster: background, fonts, the two menus with an entry for every
 * slot, the warning about overwriting a skater and the button prompts. The
 * career is copied so that it can be restored after another one was loaded.
 */
CustomSkaterSelectScreen::CustomSkaterSelectScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mpCareer = (SCareer *)Mem_New(sizeof(SCareer), SMALLHEAP, 1);
    Mem_Copy(mpCareer, &GCareer, sizeof(SCareer));
    mState = mNextState = STATE_ROSTER;

    mpBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mpBackground->removeFromMemory();

    mFont1 = *FontManager::GetFont("mainf.fnt");
    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.setRGB(128, 128, 128);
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

    mFont3 = *FontManager::GetFont("s2font1.fnt");
    mFont3.JustX = JUST_CENTER;
    mFont3.JustY = JUST_BASELINE;
    mFont3.setRGB(128, 128, 128);
    mFont3.Shadow = false;
    mFont3.SpaceX = 0;
    mFont3.SpaceY = 0;
    mFont3.Scale = NormalTextScale;

    mpProps = new TextMenuProperties;
    mpProps->TheFont = mFont1;
    mpProps->TheFont.setRGB(128, 128, 128);
    mpProps->TheFont.Scale = SmallTextScale;
    mpProps->BigScale = SmallTextScale;
    mpProps->NormalScale = SmallTextScale;

    mpTitleProps = new TextMenuProperties;
    *mpTitleProps = *mpProps;
    mpTitleProps->SelectedR = TitleRed;
    mpTitleProps->SelectedG = TitleGreen;
    mpTitleProps->SelectedB = TitleBlue;

    mpDimProps = new TextMenuProperties;
    *mpDimProps = *mpProps;
    mpDimProps->SelectedR = DimGoldRed;
    mpDimProps->NormalR = DimGrayLevel;
    mpDimProps->SelectedG = DimGoldGreen;
    mpDimProps->NormalG = DimGrayLevel;
    mpDimProps->SelectedB = DimGoldBlue;
    mpDimProps->NormalB = DimGrayLevel;

    mpLeftArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mpRightArrow->removeFromMemory();

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        mpItem[i] = 0;
        mpLoadedItem[i] = 0;
    }

    mpMenu = new VerticalMenu2(0, 0, SCREENWIDTH, SCREENHEIGHT, JUST_CENTER, JUST_CENTER, 3);
    mpItem[0] = new TitleMenuItem(ENTRY_TITLE, GameText.pCustomSkaterRoster, *mpTitleProps, true);
    Sint32 numItems = 1;
    for (Sint32 i = 0; i < CustomSkaterCount; numItems++, i++)
        mpItem[numItems] = new TextMenuItem(i, "TEMP", *mpProps);
    mpItem[numItems] = new TextMenuItem(ENTRY_BACK, GameText.pRosterBack, *mpProps);
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpItem[i]) mpMenu->addItem(mpItem[i]);
    }
    mpMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpMenu->activate();

    mpLoadedMenu = new VerticalMenu2(0, 0, SCREENWIDTH, SCREENHEIGHT, JUST_CENTER, JUST_CENTER, 3);
    mpLoadedItem[0] = new TitleMenuItem(ENTRY_TITLE, GameText.pChooseASkaterToLoad, *mpTitleProps, true);
    numItems = 1;
    for (Sint32 i = 0; i < CustomSkaterCount; numItems++, i++)
        mpLoadedItem[numItems] = new TextMenuItem(i, "TEMP", *mpProps);
    mpLoadedItem[numItems] = new TextMenuItem(ENTRY_BACK, GameText.pRosterBack, *mpProps);
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpLoadedItem[i]) mpLoadedMenu->addItem(mpLoadedItem[i]);
    }
    mpLoadedMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpLoadedMenu->activate();

    addItem(mpWarning[0] = new TextScreenElement(GameText.pLoadingOverwrites1, &mFont3, 256, 80, StartAtHome, StartAtHome));
    addItem(mpWarning[1] = new TextScreenElement(GameText.pLoadingOverwrites2, &mFont3, 256, 95, StartAtHome, StartAtHome));
    addItem(mpWarning[2] = new TextScreenElement(GameText.pLoadingOverwrites3, &mFont3, 256, 110, StartAtHome, StartAtHome));
    addItem(mpWarning[3] = new TextScreenElement(GameText.pLoadingOverwrites4, &mFont3, 256, 125, StartAtHome, StartAtHome));

    addItem(mpPrompt[PROMPT_SELECT] = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mFont2, 38, PromptY, StartAtHome, HiddenPromptY));
    addItem(mpPrompt[PROMPT_DELETE] = new PromptScreenElement("s2prmpt3.bmp", GameText.pPromptDelete, &mFont2, 128, PromptY, StartAtHome, HiddenPromptY));
    addItem(mpPrompt[PROMPT_LOAD] = new PromptScreenElement("s2prmpt0.bmp", GameText.pPromptLoad, &mFont2, 226, PromptY, StartAtHome, HiddenPromptY));
    addItem(mpPrompt[PROMPT_ACCEPT] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 307, PromptY, StartAtHome, HiddenPromptY));
    addItem(mpPrompt[PROMPT_BACK] = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 406, PromptY, StartAtHome, HiddenPromptY));
    mpDialog = 0;
}

/** Free the copy of the career, the pictures, the menus and their entries. */
CustomSkaterSelectScreen::~CustomSkaterSelectScreen()
{
    Mem_Delete(mpCareer);
    delete mpBackground;
    delete mpMenu;
    delete mpLoadedMenu;
    delete mpProps;
    delete mpTitleProps;
    delete mpDimProps;
    delete mpLeftArrow;
    delete mpRightArrow;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        delete mpItem[i];
        delete mpLoadedItem[i];
    }
    delete mpDialog;
}

/**
 * Draw the prompts, the question that is asked and the memory card screen, and
 * the background behind them. A skater can only be deleted or loaded on the
 * roster of the player's own career.
 */
void CustomSkaterSelectScreen::draw(Sint32 x, Sint32 y)
{
    char text[128];

    for (Sint32 i = 0; i < WarningLineCount; i++)
        mpWarning[i]->mHide = true;
    for (Sint32 i = 0; i < PromptCount; i++)
        mpPrompt[i]->mHide = false;

    switch (mState)
    {
    case STATE_ROSTER: ScreenElementList::draw(x, y); break;
    case STATE_ASK_OVERWRITE:
        for (Sint32 i = 0; i < WarningLineCount; i++)
            mpWarning[i]->mHide = false;
        sprintf(text, GameText.pLoadingOverwrites4, GCareer.CustomSkaterInfo[mpMenu->getHighlighted()].Name);
        mpWarning[3]->setString(text);
        if (mpDialog) mpDialog->draw();
        mpPrompt[PROMPT_DELETE]->mHide = true;
        mpPrompt[PROMPT_LOAD]->mHide = true;
        ScreenElementList::draw(x, y);
        break;
    case STATE_LOADING:
    case STATE_SAVING: MMU_DrawIngameScreen(); break;
    case STATE_ASK_DELETE:
    case STATE_ASK_SAVE:
        if (mpDialog) mpDialog->draw();
        mpPrompt[PROMPT_DELETE]->mHide = true;
        mpPrompt[PROMPT_LOAD]->mHide = true;
        ScreenElementList::draw(x, y);
        break;
    case STATE_LOADED_ROSTER:
        mpPrompt[PROMPT_DELETE]->mHide = true;
        mpPrompt[PROMPT_LOAD]->mHide = true;
        ScreenElementList::draw(x, y);
        break;
    }
    mpBackground->draw(0, 0, 1);
}

/**
 * Change to the next state, then name the entries of the menu that is shown and
 * draw and move it, or act on the answer to the question that is asked.
 */
void CustomSkaterSelectScreen::update()
{
    char text[128];
    Sint32 answer;

    if (mState != mNextState)
    {
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
        mState = mNextState;
    }

    switch (mState)
    {
    case STATE_ROSTER:
        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            if (mpItem[i])
            {
                // The title and the last entry are no slots.
                Sint32 slot = mpItem[i]->ID;
                if (slot < ENTRY_BACK || slot > ENTRY_TITLE)
                {
                    if (GCareer.CustomSkaterInfo[slot].IsBuilt)
                        sprintf(text, "%s %d: %s", GameText.pSkater, slot + 1, GCareer.CustomSkaterInfo[slot].Name);
                    else
                        sprintf(text, "%s %d: <%s>", GameText.pSkater, slot + 1, GameText.pEmptySkaterSlot);
                    mpProps->TheFont.getTruncatedString(text, 480);
                    mpItem[i]->setText(text);
                }
            }
        }
        mpMenu->activate();
        mpMenu->draw();
        mpMenu->processPress(Menu_GetPress(0, false));
        mpMenu->update();
        ScreenElementList::update();
        break;
    case STATE_LOADED_ROSTER:
        for (Sint32 i = 0; i < MaxMenuItems; i++)
        {
            if (mpLoadedItem[i])
            {
                // The title and the last entry are no slots.
                Sint32 slot = mpLoadedItem[i]->ID;
                if (slot < ENTRY_BACK || slot > ENTRY_TITLE)
                {
                    if (GCareer.CustomSkaterInfo[slot].IsBuilt)
                        sprintf(text, "%s", GCareer.CustomSkaterInfo[slot].Name);
                    else
                        sprintf(text, "<%s>", GameText.pEmptySkaterSlot);
                    mpLoadedItem[i]->setText(text);
                }
            }
        }
        mpLoadedMenu->activate();
        mpLoadedMenu->draw();
        mpLoadedMenu->processPress(Menu_GetPress(0, false));
        mpLoadedMenu->update();
        ScreenElementList::update();
        break;
    case STATE_ASK_OVERWRITE:
        answer = mpDialog->processPress(Menu_GetPress(0, false), BothPads);
        mpDialog->update();
        if (answer == DIALOG_YES)
        {
            delete mpDialog;
            mpDialog = 0;
            MMU_InitLoadCareerScreen(true, false, true);
            mNextState = STATE_LOADING;
        }
        else if (answer == DIALOG_NO)
        {
            delete mpDialog;
            mpDialog = 0;
            mNextState = STATE_ROSTER;
        }
        ScreenElementList::update();
        break;
    case STATE_ASK_DELETE:
        answer = mpDialog->processPress(Menu_GetPress(0, false), BothPads);
        mpDialog->update();
        if (answer == DIALOG_YES || answer == DIALOG_NO)
        {
            delete mpDialog;
            mpDialog = 0;
            if (answer == DIALOG_YES)
            {
                TrickDatabase *pTricks = new TrickDatabase;
                Create_NewSkater(mpMenu->getHighlighted(), FrontEnd2_TextureSetDatabase, pTricks);
                delete pTricks;
                mpDialog = new DialogBox(&mFont3, GameText.pDeletedUpdateCareer, 256, 120);
                Set_Selected_Skater(0, 0);
                Mem_Copy(mpCareer, &GCareer, sizeof(SCareer));
                mNextState = STATE_ASK_SAVE;
            }
            else
            {
                mNextState = STATE_ROSTER;
            }
        }
        ScreenElementList::update();
        break;
    case STATE_ASK_SAVE:
        answer = mpDialog->processPress(Menu_GetPress(0, false), BothPads);
        mpDialog->update();
        if (answer == DIALOG_YES || answer == DIALOG_NO)
        {
            delete mpDialog;
            mpDialog = 0;
            if (answer == DIALOG_YES)
            {
                MMU_InitSaveCareerScreen(STATUS_MEMCARDMENUS, STATUS_MEMCARDMENUS, 1);
                mNextState = STATE_SAVING;
            }
            else
            {
                mNextState = STATE_ROSTER;
            }
        }
        ScreenElementList::update();
        break;
    case STATE_LOADING:
    case STATE_SAVING: break;
    }
}

/** Run the memory card screen that loads a career; its skaters are shown after it. */
Sint32 CustomSkaterSelectScreen::updateLoad()
{
    Sint32 result = MMU_UpdateIngameScreen();
    if (result == MEMRESULT_DONE)
    {
        MMU_FreeIngameScreen(MEMRESULT_DONE);
        mNextState = STATE_LOADED_ROSTER;
    }
    else if (result == MEMRESULT_BACK)
    {
        MMU_FreeIngameScreen(MEMRESULT_BACK);
        mNextState = STATE_ROSTER;
    }
    return ROSTER_WAITING;
}

/** Run the memory card screen that saves the career; backing out asks the question again. */
Sint32 CustomSkaterSelectScreen::updateSave()
{
    Sint32 result = MMU_UpdateIngameScreen();
    if (result == MEMRESULT_DONE)
    {
        MMU_FreeIngameScreen(MEMRESULT_DONE);
        mNextState = STATE_ROSTER;
    }
    else if (result == MEMRESULT_BACK)
    {
        MMU_FreeIngameScreen(MEMRESULT_BACK);
        mpDialog = new DialogBox(&mFont3, GameText.pDeletedUpdateCareer, 256, 120);
        mNextState = STATE_ASK_SAVE;
    }
    return ROSTER_WAITING;
}

/**
 * Handle the buttons of the first pad. On the roster X takes the highlighted
 * slot, Square deletes its skater, Circle loads one into it and Triangle goes
 * back. On the roster of a loaded career X takes the skater, and Triangle goes
 * back to the memory card screen, which is run here while it is shown.
 */
Sint32 CustomSkaterSelectScreen::handlePress()
{
    char text[128];

    if (Pad[0].Up.Triggered || Pad[0].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

    switch (mState)
    {
    case STATE_LOADED_ROSTER:
        if (Pad[0].X.Triggered)
        {
            Pad[0].X.Triggered = 0;
            if (mpLoadedMenu->getHighlighted() == ENTRY_BACK)
            {
                SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                MMU_InitLoadCareerScreen(true, false, true);
                restoreCareer();
                mNextState = STATE_LOADING;
            }
            else if (GCareer.CustomSkaterInfo[mpLoadedMenu->getHighlighted()].IsBuilt)
            {
                SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                takeSkater(mpLoadedMenu->getHighlighted(), mpMenu->getHighlighted());
                mNextState = STATE_ROSTER;
            }
            else
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
            }
        }
        if (Pad[0].Triangle.Triggered)
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            Pad[0].Triangle.Triggered = 0;
            MMU_InitLoadCareerScreen(true, false, true);
            restoreCareer();
            mNextState = STATE_LOADING;
        }
        break;
    case STATE_ROSTER:
        if (Pad[0].X.Triggered)
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            Pad[0].X.Triggered = 0;
            if (mpMenu->getHighlighted() == ENTRY_BACK) return ROSTER_BACK;
            FrontEnd2_SkaterManager.SetCustomSlot(0, mpMenu->getHighlighted());
            return ROSTER_CHOSEN;
        }
        else if (Pad[0].Square.Triggered)
        {
            Pad[0].Square.Triggered = 0;
            if (mpMenu->getHighlighted() != ENTRY_BACK && GCareer.CustomSkaterInfo[mpMenu->getHighlighted()].IsBuilt)
            {
                SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                mNextState = STATE_ASK_DELETE;
                sprintf(text, GameText.pDeleteSkater, GCareer.CustomSkaterInfo[mpMenu->getHighlighted()].Name);
                mpDialog = new DialogBox(&mFont3, text, 256, 120);
            }
            else
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                return ROSTER_WAITING;
            }
        }
        else if (Pad[0].Circle.Triggered)
        {
            Pad[0].Circle.Triggered = 0;
            if (mpMenu->getHighlighted() != ENTRY_BACK)
            {
                SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
                if (GCareer.CustomSkaterInfo[mpMenu->getHighlighted()].IsBuilt)
                {
                    mNextState = STATE_ASK_OVERWRITE;
                    sprintf(text, GameText.pSureToDelete, GCareer.CustomSkaterInfo[mpMenu->getHighlighted()].Name);
                    mpDialog = new DialogBox(&mFont3, text, 256, 140);
                    return ROSTER_WAITING;
                }
                else
                {
                    MMU_InitLoadCareerScreen(true, false, true);
                    mNextState = STATE_LOADING;
                }
            }
            else
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                return ROSTER_WAITING;
            }
        }
        else if (Pad[0].Triangle.Triggered)
        {
            SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
            Pad[0].Triangle.Triggered = 0;
            return ROSTER_BACK;
        }
        break;
    case STATE_ASK_OVERWRITE:
    case STATE_ASK_DELETE:
    case STATE_ASK_SAVE: return ROSTER_WAITING;
    case STATE_LOADING: return updateLoad();
    case STATE_SAVING: return updateSave();
    }
    return ROSTER_WAITING;
}

/** Take back the player's own career after another one was loaded. */
void CustomSkaterSelectScreen::restoreCareer()
{
    Mem_Copy(&GCareer, mpCareer, sizeof(SCareer));
}

/** Copy one record of a career byte by byte. */
static inline void CopyRecord(void *pTo, const void *pFrom, Uint32 size)
{
    const Uint8 *from = (const Uint8 *)pFrom;
    Uint8 *to = (Uint8 *)pTo;
    for (Uint32 i = 0; i < size; i++)
        to[i] = from[i];
}

/**
 * Copy a skater of the loaded career, with its tricks and progress, to a slot of
 * the player's own career, and take that career back. The skater starts with the
 * first board, also for a player who is using it.
 */
void CustomSkaterSelectScreen::takeSkater(Sint32 fromSlot, Sint32 toSlot)
{
    void *pFrom = &GCareer.CustomSkaterInfo[fromSlot];
    void *pTo = &mpCareer->CustomSkaterInfo[toSlot];
    CopyRecord(pTo, pFrom, sizeof(SCustomInfo));

    pFrom = &GCareer.SavedTricks[fromSlot];
    pTo = &mpCareer->SavedTricks[toSlot];
    CopyRecord(pTo, pFrom, sizeof(SSavedTricks));

    pFrom = Career_GetCharacterProgress(GetCustomSkaterIndex(fromSlot));
    pTo = &mpCareer->CharacterProgress[GetCustomSkaterIndex(toSlot)];
    CopyRecord(pTo, pFrom, sizeof(SCharacterProgress));

    Mem_Copy(&GCareer, mpCareer, sizeof(SCareer));

    Sint32 skater = GetCustomSkaterIndex(toSlot);
    for (Sint32 i = 0; i < MaxSkatersInLevel; i++)
    {
        if (GPreferences.Skater[i] == skater)
        {
            GPreferences.Deck[i] = 0;
            GPreferences.DeckOwner[i] = GPreferences.Skater[i];
            GPreferences.Trucks[i] = DefaultTrucks;
        }
    }
    GPreferences.SkaterDeck[skater] = 0;
    GPreferences.SkaterDeckOwner[skater] = skater;
    GPreferences.SkaterTrucks[skater] = DefaultTrucks;
}

/**
 * Show the roster until the player takes a slot or goes back, or the game is
 * started over. Returns MENU_BACK when the player went back, otherwise 0.
 */
Sint32 CustomSkaterSelect_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2font1.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    CustomSkaterSelectScreen *pScreen = new CustomSkaterSelectScreen;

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
        if (result == ROSTER_CHOSEN || result == ROSTER_BACK || SoftReboot()) break;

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

    if (result != ROSTER_BACK)
    {
        Db_FlipClear();
        Utils_StartFade(SquaresColorFadeFrames, FADE_SQUARES_COLOR);
    }

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);
    Db_SkyColor = oldSkyColor;
    delete pScreen;
    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2font1.fnt");
    FontManager::UnloadFont("s2tricks.fnt");
    SuperMem_CheckForLeaks();

    if (result == ROSTER_BACK) return MENU_BACK;
    return 0;
}

// The rest of the module.
#include "FRONTTOOLS.cpp"
