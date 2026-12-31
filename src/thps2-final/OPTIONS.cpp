// OPTIONS.cpp -- The options screen: its menus and the windows opened from
// them. It is a code module of its own.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "CAREER.h"
#include "DBAPI.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "GAMEPREFERENCES.h"
#include "LOCALTXT.h"
#include "M3DINIT.h"
#include "M3DMATHS.h"
#include "MAIN.h"
#include "MEM.h"
#include "PAD.h"
#include "PRE.h"
#include "PREMGR.h"
#include "RELOC.h"
#include "SCAMERA.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "UTILS.h"
#include "M3DSCREENELEMENT.h"
#include "MENUITEMS.h"
#include "SCREENELEMENTS.h"
#include "LEVELPREVIEW.h"
#include "CHEATSWINDOW.h"
#include "RECORDS.h"
#include "SETTINGS.h"
#include "OPTIONS.h"
#include "FRONTTOOLS.h"

/** Turn in each frame of the turning models. */
static const Sint32 ModelTurnSpeed = 30;

static void Options_CleanUp(void);

/** Tell the main program what this code module offers. */
void Options_InitModule(reloc_mod *pModule)
{
    pModule->pCleanup = Options_CleanUp;
    pModule->user_functions[0] = Options_DoMainMenu;
}

/** Nothing is left to clean up when the module is thrown away. */
static void Options_CleanUp(void)
{
}

/** Run the options screen for the main program, which gets its result. */
void Options_DoMainMenu(const Uint32 *p_in, Uint32 *p_out)
{
    *p_out = Options_Main();
}

/** Test whether the player has any cheat. */
static bool AnyCheatUnlocked(void)
{
    return Career_CountUnlockedCheats() > 0;
}

/**
 * Build the options screen: backgrounds, fonts, the four menus, the button
 * prompts, the cheats and the turning models. It opens on the movie menu after
 * the credits, on the memory card menu after a career was loaded, and otherwise
 * on the main menu.
 */
OptionsScreen::OptionsScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    if (FrontEnd2_EnterCredits)
    {
        FrontEnd2_EnterCredits = 0;
        mState = OPTIONSTATE_MOVIES;
    }
    else if (FrontEnd2_ReloadOptions)
    {
        FrontEnd2_ReloadOptions = 0;
        mState = OPTIONSTATE_MEMORY_CARD;
    }
    else
    {
        mState = OPTIONSTATE_MAIN;
    }
    mDesiredState = mState;

    mpBackground = new Sprite2("s2bgd4.bmp", 1, 64, 64);
    mpBackground->removeFromMemory();
    mpVideoBackground = new Sprite2("s2video.bmp", 1, 64, 64);
    mpVideoBackground->removeFromMemory();

    mFont1 = *FontManager::GetFont("mainf.fnt");
    mFont1.JustX = JUST_CENTER;
    mFont1.JustY = JUST_BASELINE;
    mFont1.R = 128;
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

    mpMainMenu = new VerticalMenu2(0, 4, SCREENWIDTH, SCREENHEIGHT, JUST_CENTER, JUST_CENTER, 2, true);
    mpDisplayMenu = new VerticalMenu2(0, 4, SCREENWIDTH, SCREENHEIGHT, JUST_CENTER, JUST_CENTER, 3);
    mpMovieMenu = new VerticalMenu2(0, 4, SCREENWIDTH, SCREENHEIGHT, JUST_CENTER, JUST_CENTER, 3);
    mpCardMenu = new VerticalMenu2(0, 4, SCREENWIDTH, SCREENHEIGHT, JUST_CENTER, JUST_CENTER, 3);

    mpProps = new TextMenuProperties;
    mpProps->TheFont = mFont1;
    mpProps->TheFont.R = 128;
    mpProps->TheFont.G = 128;
    mpProps->TheFont.B = 128;
    mpProps->TheFont.Scale = SmallTextScale;
    mpProps->BigScale = SmallTextScale;
    mpProps->NormalScale = SmallTextScale;

    mpTitleProps = new TextMenuProperties;
    *mpTitleProps = *mpProps;
    mpTitleProps->SelectedR = TitleRed;
    mpTitleProps->SelectedG = TitleGreen;
    mpTitleProps->SelectedB = TitleBlue;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        mpMainMenuItem[i] = 0;
        mpMovieMenuItem[i] = 0;
        mpCardMenuItem[i] = 0;
    }

    mpMainMenuItem[0] = new TextMenuItem(OPTIONS_PLAYER1_CONTROLS, GameText.pPlayer1Controls, *mpProps);
    mpMainMenuItem[1] = new TextMenuItem(OPTIONS_PLAYER2_CONTROLS, GameText.pPlayer2Controls, *mpProps);
    mpMainMenuItem[2] = new TextMenuItem(OPTIONS_SOUNDLEVELS, GameText.pSoundLevels, *mpProps);
    mpMainMenuItem[3] = new TextMenuItem(OPTIONS_MOVIES, GameText.pMovies, *mpProps);
    mpMainMenuItem[4] = new TextMenuItem(OPTIONS_MEMORYCARD, GameText.pMemoryCardMenu, *mpProps);
    mpMainMenuItem[5] = new TextMenuItem(OPTIONS_CHEATS, GameText.pCheats, *mpProps);
    mpMainMenuItem[5]->Selectable = AnyCheatUnlocked();
    mpMainMenuItem[6] = new TextMenuItem(OPTIONS_HIGHSCORES, GameText.pHighScoresMenu, *mpProps);
    mpMainMenuItem[7] = new TextMenuItem(OPTIONS_GAPLIST, GameText.pGapChecklist, *mpProps);
    mpMainMenuItem[8] = new TextMenuItem(OPTIONS_DISPLAY, GameText.pDisplayOptions, *mpProps);
    mpMainMenuItem[9] = new TextMenuItem(OPTIONS_BMXDEMO, GameText.pMatHoffmanDemo, *mpProps);
    mpMainMenuItem[10] = new TextMenuItem(OPTIONS_BACK, GameText.pBackToMainMenu, *mpProps);

    mpDisplayMenuItem[0] = new TitleMenuItem(OPTIONS_TITLE, GameText.pDisplayOptions, *mpTitleProps, true);
    const char *tipOptions[3] = {GameText.pTrickTips, GameText.pOn, GameText.pOff};
    mpDisplayMenuItem[1] = new SelectMenuItem(OPTIONS_TRICKTIPS, *mpProps, tipOptions, 3, 1);
    mpTrickTipsItem = mpDisplayMenuItem[1];
    const char *scoreOptions[3] = {GameText.pScoreDisplay, GameText.pOn, GameText.pOff};
    mpDisplayMenuItem[2] = new SelectMenuItem(OPTIONS_SCORE_DISPLAY, *mpProps, scoreOptions, 3, 1);
    mpScoreDisplayItem = mpDisplayMenuItem[2];
    mpDisplayMenuItem[3] = new TextMenuItem(OPTIONS_BACK, GameText.pGapsBack, *mpProps);

    mpMovieMenuItem[0] = new TitleMenuItem(OPTIONS_TITLE, GameText.pMovies, *mpTitleProps, true);
    mpMovieMenuItem[1] = new TextMenuItem(OPTIONS_CINEMATICS, GameText.pCinematics, *mpProps);
    mpMovieMenuItem[2] = new TextMenuItem(OPTIONS_GAMECREDITS, GameText.pGameCredits, *mpProps);
    mpMovieMenuItem[3] = new TextMenuItem(OPTIONS_MUSICCREDITS, GameText.pMusicCredits, *mpProps);
    mpMovieMenuItem[4] = new TextMenuItem(OPTIONS_BACK, GameText.pGapsBack, *mpProps);

    mpCardMenuItem[0] = new TitleMenuItem(OPTIONS_TITLE, GameText.pMemoryCardMenu, *mpTitleProps, true);
    mpCardMenuItem[1] = new TextMenuItem(OPTIONS_LOAD_DATA, GameText.pLoadData, *mpProps);
    mpCardMenuItem[2] = new TextMenuItem(OPTIONS_SAVE_DATA, GameText.pSaveData, *mpProps);
    mpCardMenuItem[3] = new TextMenuItem(OPTIONS_LOAD_REPLAY, GameText.pLoadReplay, *mpProps);
    mpCardMenuItem[4] = new TextMenuItem(OPTIONS_BACK, GameText.pGapsBack, *mpProps);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMainMenuItem[i]) mpMainMenu->addItem(mpMainMenuItem[i]);
        if (mpDisplayMenuItem[i]) mpDisplayMenu->addItem(mpDisplayMenuItem[i]);
        if (mpMovieMenuItem[i]) mpMovieMenu->addItem(mpMovieMenuItem[i]);
        if (mpCardMenuItem[i]) mpCardMenu->addItem(mpCardMenuItem[i]);
    }

    mpLeftArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mpRightArrow->removeFromMemory();
    mpMainMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpMainMenu->activate();
    mpDisplayMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpDisplayMenu->activate();
    mpMovieMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpMovieMenu->activate();
    mpCardMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpCardMenu->activate();

    mpPrompt[0] = new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mFont2, 63, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[0]);
    mpPrompt[1] = new PromptScreenElement("s2prmpt4.bmp", GameText.pPromptChange, &mFont2, 158, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[1]);
    mpPrompt[2] = new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 276, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[2]);
    mpPrompt[3] = new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 382, PromptY, StartAtHome, HiddenPromptY);
    addItem(mpPrompt[3]);

    mpGapChecklist = 0;
    mpHighScoreWindow = 0;
    mpSoundLevelsWindow = 0;
    mpLoadCareerWindow = 0;
    mpLoadReplayWindow = 0;
    mpCheatsWindow = new CheatsWindow(&mFont1, 0, 0, StartAtHome, StartAtHome, mpLeftArrow, mpRightArrow);
    addItem(mpCheatsWindow);

    mViewport.xR = SCREENWIDTH;
    mViewport.yB = SCREENHEIGHT;
    mViewport.xL = 0;
    mViewport.yT = 0;
    mViewport.Hither = DefaultHither;
    mViewport.Yon = DefaultYon;
    mViewport.TanHalf = ModelViewTanHalf;
    FrontEnd2_SetSkaterLight(&mLight);

    M3dMaths_SetIdentityRotation(&MikeCamera[0].Transform);
    MikeCamera[0].Position.vx = 0;
    MikeCamera[0].Position.vy = 0;
    MikeCamera[0].Position.vz = -600;
    mViewport.TanHalf = ModelViewTanHalf;
    TransMatrix(&MikeCamera[0].Transform, &MikeCamera[0].Position);
    M3dInit_SetFoggingParams(DefaultHither, M3dDefaultFogMinimum, M3dDefaultFogRange);
    M3dInit_InitAtStart();

    mpCardModel = new M3dScreenElement("mem_card", &MikeCamera[0], &mViewport, &mLight, 0, 0, 0);
    mpCardModel->mTurnSpeed = ModelTurnSpeed;
    addItem(mpCardModel);
    mpBoomBoxModel = new M3dScreenElement("boombox", &MikeCamera[0], &mViewport, &mLight, 0, 0, 0);
    mpBoomBoxModel->mTurnSpeed = ModelTurnSpeed;
    addItem(mpBoomBoxModel);
    mpControllerModel = new M3dScreenElement("control", &MikeCamera[0], &mViewport, &mLight, 0, 0, 0);
    mpControllerModel->mTurnSpeed = ModelTurnSpeed;
    addItem(mpControllerModel);
}

/** Free the pictures, the menus with their entries and the open windows. */
OptionsScreen::~OptionsScreen()
{
    delete mpBackground;
    delete mpVideoBackground;
    delete mpMainMenu;
    delete mpDisplayMenu;
    delete mpMovieMenu;
    delete mpCardMenu;
    delete mpProps;
    delete mpTitleProps;
    delete mpLeftArrow;
    delete mpRightArrow;
    delete mpGapChecklist;
    delete mpHighScoreWindow;
    delete mpCinematicWindow;
    delete mpSoundLevelsWindow;
    delete mpLoadCareerWindow;
    delete mpLoadReplayWindow;
    delete mpControlsWindow;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        delete mpMainMenuItem[i];
        delete mpDisplayMenuItem[i];
        delete mpMovieMenuItem[i];
        delete mpCardMenuItem[i];
    }
}

/**
 * Show some of the button prompts: they slide up to their place, and the others
 * slide out below the screen.
 *
 * @param show  False hides all the prompts at once.
 * @param prompts  The prompts wanted, bits of EOptionsPrompt.
 */
void OptionsScreen::ShowPrompts(bool show, Uint32 prompts)
{
    for (Sint32 i = 0; i < PromptCount; i++)
    {
        mpPrompt[i]->mHide = !show;
        mpPrompt[i]->mHomeY = HiddenPromptY;
    }
    if (prompts & OPTIONS_PROMPT_SELECT) mpPrompt[0]->mHomeY = PromptY;
    if (prompts & OPTIONS_PROMPT_CHANGE) mpPrompt[1]->mHomeY = PromptY;
    if (prompts & OPTIONS_PROMPT_ACCEPT) mpPrompt[2]->mHomeY = PromptY;
    if (prompts & OPTIONS_PROMPT_BACK) mpPrompt[3]->mHomeY = PromptY;
}

/** Make the display switches and the cheats show the settings in use. */
void OptionsScreen::GetSettings()
{
    mpTrickTipsItem->InternalState = GPreferences.Options.TrickTipsEnabled ? SelectMenuItem::ChoiceOn : SelectMenuItem::ChoiceOff;
    mpScoreDisplayItem->InternalState = GPreferences.Options.ScoreDisplayEnabled ? SelectMenuItem::ChoiceOn : SelectMenuItem::ChoiceOff;
    mpCheatsWindow->GetSettings();
}

/**
 * Put the display switches and the cheats into the settings in use, unless a
 * career was just loaded, and copy the settings into the career.
 */
void OptionsScreen::CommitChanges()
{
    if (!FrontEnd2_ReloadOptions)
    {
        GPreferences.Options.TrickTipsEnabled = mpTrickTipsItem->InternalState == SelectMenuItem::ChoiceOn;
        GPreferences.Options.ScoreDisplayEnabled = mpScoreDisplayItem->InternalState == SelectMenuItem::ChoiceOn;
        mpCheatsWindow->CommitChanges();
    }
    Options_SetPreferences();
}

/** Draw the prompts, the cheats and the models, and the backgrounds behind them. */
void OptionsScreen::draw(Sint32 x, Sint32 y)
{
    ScreenElementList::draw(x, y);
    if (mState == OPTIONSTATE_GAPCHECKLIST || mState == OPTIONSTATE_HIGHSCORES) mpVideoBackground->draw(256, 0, 1);
    mpBackground->draw(0, 0, 1);
}

/**
 * Change to the menu or window chosen last, then move and draw the one that is
 * shown, with its turning model and the prompts it needs. Player 2's controls
 * can only be chosen while there is a second controller.
 */
void OptionsScreen::update()
{
    if (mDesiredState != mState)
    {
        mpMovieMenu->resetMenu();
        mpDisplayMenu->resetMenu();
        mpCardMenu->resetMenu();
        mState = mDesiredState;
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
    }

    mpCardModel->mHide = true;
    mpBoomBoxModel->mHide = true;
    mpControllerModel->mHide = true;
    mpCheatsWindow->mHide = true;

    bool showPrompts = false;
    Uint32 prompts = 0;
    switch (mState)
    {
    case OPTIONSTATE_MAIN:
        mpMainMenu->activate();
        mpMainMenu->processPress(Menu_GetAnyPress());
        mpMainMenu->update();
        mpMainMenu->draw();
        prompts = OPTIONS_PROMPT_SELECT | OPTIONS_PROMPT_BACK;
        break;
    case OPTIONSTATE_DISPLAY:
    {
        Sint32 item = mpDisplayMenu->getHighlighted();
        bool isSwitch = item == OPTIONS_TRICKTIPS || item == OPTIONS_SCORE_DISPLAY;
        Sint32 press = Menu_GetAnyPress();
        if ((press == PressLeft || press == PressRight) && isSwitch) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
        mpDisplayMenu->draw();
        mpDisplayMenu->processPress(press);
        mpDisplayMenu->update();
        prompts = OPTIONS_PROMPT_SELECT | OPTIONS_PROMPT_ACCEPT | OPTIONS_PROMPT_BACK;
        if (isSwitch) prompts |= OPTIONS_PROMPT_CHANGE;
        break;
    }
    case OPTIONSTATE_MOVIES:
        mpMovieMenu->draw();
        mpMovieMenu->processPress(Menu_GetPress(0, false));
        mpMovieMenu->update();
        prompts = OPTIONS_PROMPT_SELECT | OPTIONS_PROMPT_ACCEPT | OPTIONS_PROMPT_BACK;
        break;
    case OPTIONSTATE_MEMORY_CARD:
        mpCardModel->mHide = false;
        mpCardMenu->draw();
        mpCardMenu->processPress(Menu_GetPress(0, false));
        mpCardMenu->update();
        prompts = OPTIONS_PROMPT_SELECT | OPTIONS_PROMPT_ACCEPT | OPTIONS_PROMPT_BACK;
        break;
    case OPTIONSTATE_GAPCHECKLIST:
        mpGapChecklist->update();
        mpGapChecklist->draw(mScreenX, mScreenY);
        break;
    case OPTIONSTATE_HIGHSCORES:
        mpHighScoreWindow->update();
        mpHighScoreWindow->draw(mScreenX, mScreenY);
        break;
    case OPTIONSTATE_CINEMATICS:
        mpCinematicWindow->update();
        mpCinematicWindow->draw(mScreenX, mScreenY);
        prompts = OPTIONS_PROMPT_SELECT | OPTIONS_PROMPT_ACCEPT | OPTIONS_PROMPT_BACK;
        break;
    case OPTIONSTATE_CHEATS:
        mpCheatsWindow->mHide = false;
        prompts = OPTIONS_PROMPT_SELECT | OPTIONS_PROMPT_BACK;
        if (mpCheatsWindow->ShowsChangePrompt()) prompts |= OPTIONS_PROMPT_CHANGE;
        if (mpCheatsWindow->ShowsAcceptPrompt()) prompts |= OPTIONS_PROMPT_ACCEPT;
        break;
    case OPTIONSTATE_SOUND:
        mpBoomBoxModel->mHide = false;
        mpSoundLevelsWindow->update();
        mpSoundLevelsWindow->draw(mScreenX, mScreenY);
        prompts = OPTIONS_PROMPT_SELECT | OPTIONS_PROMPT_BACK;
        if (mpSoundLevelsWindow->ShowsChangePrompt()) prompts |= OPTIONS_PROMPT_CHANGE;
        if (mpSoundLevelsWindow->ShowsAcceptPrompt()) prompts |= OPTIONS_PROMPT_ACCEPT;
        break;
    case OPTIONSTATE_CAREER:
        mpCardModel->mHide = false;
        mpLoadCareerWindow->update();
        mpLoadCareerWindow->draw(mScreenX, mScreenY);
        break;
    case OPTIONSTATE_REPLAY:
        mpCardModel->mHide = false;
        mpLoadReplayWindow->update();
        mpLoadReplayWindow->draw(mScreenX, mScreenY);
        break;
    case OPTIONSTATE_CONTROLS:
        mpControllerModel->mHide = false;
        mpControlsWindow->update();
        mpControlsWindow->draw(mScreenX, mScreenY);
        prompts = OPTIONS_PROMPT_SELECT | OPTIONS_PROMPT_BACK;
        if (mpControlsWindow->ShowsChangePrompt()) prompts |= OPTIONS_PROMPT_CHANGE;
        if (mpControlsWindow->ShowsAcceptPrompt()) prompts |= OPTIONS_PROMPT_ACCEPT;
        break;
    }
    if (prompts) showPrompts = true;
    ShowPrompts(showPrompts, prompts);

    mpMainMenuItem[1]->Selectable = Pad[1].Type != CTRL_NONE;
    if (mpMainMenu->getHighlighted() == OPTIONS_PLAYER2_CONTROLS && !mpMainMenuItem[1]->Selectable) mpMainMenu->setHighlighted(OPTIONS_PLAYER1_CONTROLS);
    ScreenElementList::update();
}

/**
 * Let the menu or window that is shown handle the buttons.
 *
 * @return OPTIONS_WAITING until the options screen is to end.
 */
Sint32 OptionsScreen::handlePress()
{
    switch (mState)
    {
    case OPTIONSTATE_MAIN: return handle_main_press();
    case OPTIONSTATE_DISPLAY: return handle_display_press();
    case OPTIONSTATE_MOVIES: return handle_movie_press();
    case OPTIONSTATE_CHEATS: return handle_cheats_press();
    case OPTIONSTATE_GAPCHECKLIST: return handle_gap_press();
    case OPTIONSTATE_HIGHSCORES: return handle_highscore_press();
    case OPTIONSTATE_CINEMATICS: return handle_cinematics_press();
    case OPTIONSTATE_SOUND: return handle_sound_press();
    case OPTIONSTATE_MEMORY_CARD: return handle_load_press();
    case OPTIONSTATE_CAREER: return handle_load_career_press();
    case OPTIONSTATE_REPLAY: return handle_load_replay_press();
    case OPTIONSTATE_CONTROLS: return handle_controller_press();
    }
    return OPTIONS_WAITING;
}

/**
 * Handle the buttons in the main menu. X opens the highlighted entry; the second
 * pad cannot open player 1's controls, the Mat Hoffman demo, the memory card or
 * the movies, and the first pad cannot open player 2's controls.
 */
Sint32 OptionsScreen::handle_main_press()
{
    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);

    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        Sint32 item = mpMainMenu->getHighlighted();
        if (Pad[1].X.Triggered)
        {
            if (item == OPTIONS_PLAYER1_CONTROLS || item == OPTIONS_BMXDEMO || item == OPTIONS_MEMORYCARD || item == OPTIONS_MOVIES)
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                Pad[0].X.Triggered = 0;
                Pad[1].X.Triggered = 0;
                return OPTIONS_WAITING;
            }
        }
        if (Pad[0].X.Triggered)
        {
            if (item == OPTIONS_PLAYER2_CONTROLS)
            {
                SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
                Pad[0].X.Triggered = 0;
                Pad[1].X.Triggered = 0;
                return OPTIONS_WAITING;
            }
        }

        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        switch (mpMainMenu->getHighlighted())
        {
        case OPTIONS_PLAYER1_CONTROLS:
            mDesiredState = OPTIONSTATE_CONTROLS;
            mpControlsWindow = new PlayerControlsWindow(0, &mFont1, 0, 0, StartAtHome, StartAtHome, mpLeftArrow, mpRightArrow);
            break;
        case OPTIONS_PLAYER2_CONTROLS:
            mDesiredState = OPTIONSTATE_CONTROLS;
            mpControlsWindow = new PlayerControlsWindow(1, &mFont1, 0, 0, StartAtHome, StartAtHome, mpLeftArrow, mpRightArrow);
            break;
        case OPTIONS_SOUNDLEVELS:
            mDesiredState = OPTIONSTATE_SOUND;
            mpSoundLevelsWindow = new SoundLevelsWindow(&mFont1, 0, 0, StartAtHome, StartAtHome, mpLeftArrow, mpRightArrow);
            break;
        case OPTIONS_MOVIES: mDesiredState = OPTIONSTATE_MOVIES; break;
        case OPTIONS_MEMORYCARD: mDesiredState = OPTIONSTATE_MEMORY_CARD; break;
        case OPTIONS_HIGHSCORES:
            mDesiredState = OPTIONSTATE_HIGHSCORES;
            mpHighScoreWindow = new HighScoreWindow(&mFont1, 0, 0, StartAtHome, StartAtHome);
            break;
        case OPTIONS_GAPLIST:
            mDesiredState = OPTIONSTATE_GAPCHECKLIST;
            mpGapChecklist = new GapChecklistWindow(&mFont1, 0, 0, StartAtHome, StartAtHome);
            break;
        case OPTIONS_BMXDEMO: ExitingToHoffman = 1; break;
        case OPTIONS_CHEATS: mDesiredState = OPTIONSTATE_CHEATS; break;
        case OPTIONS_DISPLAY: mDesiredState = OPTIONSTATE_DISPLAY; break;
        case OPTIONS_BACK: return OPTIONS_DONE;
        }
    }
    else if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        return OPTIONS_CANCELED;
    }
    return OPTIONS_WAITING;
}

/**
 * Leave the display options with X on the last item or with Triangle. The
 * switches themselves are changed in update.
 */
Sint32 OptionsScreen::handle_display_press()
{
    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);

    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        switch (mpDisplayMenu->getHighlighted())
        {
        case OPTIONS_TITLE:
        case OPTIONS_TRICKTIPS:
        case OPTIONS_SCORE_DISPLAY: return OPTIONS_WAITING;
        case OPTIONS_BACK: mDesiredState = OPTIONSTATE_MAIN; break;
        }
    }
    else if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        mDesiredState = OPTIONSTATE_MAIN;
    }
    return OPTIONS_WAITING;
}

/**
 * Handle the buttons of the first pad in the movie menu. The credits end the
 * options screen; it comes back to this menu after them.
 */
Sint32 OptionsScreen::handle_movie_press()
{
    Pad_ClearTriggers(&Pad[1]);
    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);

    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        switch (mpMovieMenu->getHighlighted())
        {
        case OPTIONS_CINEMATICS:
            mpCinematicWindow = new CinematicsWindow(&mFont1, 0, 0, StartAtHome, StartAtHome, mpLeftArrow, mpRightArrow);
            mDesiredState = OPTIONSTATE_CINEMATICS;
            break;
        case OPTIONS_GAMECREDITS: FrontEnd2_EnterCredits = GameCredits; return OPTIONS_DONE;
        case OPTIONS_MUSICCREDITS: FrontEnd2_EnterCredits = MusicCredits; return OPTIONS_DONE;
        case OPTIONS_BACK: mDesiredState = OPTIONSTATE_MAIN; break;
        }
    }
    else if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        mDesiredState = OPTIONSTATE_MAIN;
    }
    return OPTIONS_WAITING;
}

/** Let the cheats handle the buttons, and set them when the player leaves. */
Sint32 OptionsScreen::handle_cheats_press()
{
    Sint32 result = mpCheatsWindow->handlePress();
    if (result == OPTIONS_DONE || result == OPTIONS_CANCELED)
    {
        mpCheatsWindow->CommitChanges();
        mDesiredState = OPTIONSTATE_MAIN;
    }
    return OPTIONS_WAITING;
}

/** Leave the gap checklist when Triangle is pressed. */
Sint32 OptionsScreen::handle_gap_press()
{
    if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        mDesiredState = OPTIONSTATE_MAIN;
        delete mpGapChecklist;
        mpGapChecklist = 0;
    }
    return OPTIONS_WAITING;
}

/** Leave the high scores when Triangle is pressed. */
Sint32 OptionsScreen::handle_highscore_press()
{
    if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        mDesiredState = OPTIONSTATE_MAIN;
        delete mpHighScoreWindow;
        mpHighScoreWindow = 0;
    }
    return OPTIONS_WAITING;
}

/**
 * Let the list of movies handle the buttons of the first pad, and go back to the
 * movie menu when the player leaves it.
 */
Sint32 OptionsScreen::handle_cinematics_press()
{
    Pad_ClearTriggers(&Pad[1]);
    Sint32 result = mpCinematicWindow->handlePress();
    if (result == OPTIONS_DONE || result == OPTIONS_CANCELED)
    {
        mDesiredState = OPTIONSTATE_MOVIES;
        delete mpCinematicWindow;
        mpCinematicWindow = 0;
    }
    return OPTIONS_WAITING;
}

/** Let the sound levels handle the buttons, and go back to the main menu when the player leaves them. */
Sint32 OptionsScreen::handle_sound_press()
{
    Sint32 result = mpSoundLevelsWindow->handlePress();
    if (result == OPTIONS_DONE || result == OPTIONS_CANCELED)
    {
        delete mpSoundLevelsWindow;
        mpSoundLevelsWindow = 0;
        mDesiredState = OPTIONSTATE_MAIN;
    }
    return OPTIONS_WAITING;
}

/**
 * Handle the buttons of the first pad in the memory card menu: X opens the
 * screen for saving, for loading or for a replay, or goes back to the main menu
 * from the last item. Triangle goes back too.
 */
Sint32 OptionsScreen::handle_load_press()
{
    Pad_ClearTriggers(&Pad[1]);
    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);

    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        switch (mpCardMenu->getHighlighted())
        {
        case OPTIONS_SAVE_DATA:
            CommitChanges();
            mDesiredState = OPTIONSTATE_CAREER;
            mpLoadCareerWindow = new LoadCareerWindow(false, &mFont1, 0, 0, StartAtHome, StartAtHome, 0, 0);
            break;
        case OPTIONS_LOAD_DATA:
            mDesiredState = OPTIONSTATE_CAREER;
            mpLoadCareerWindow = new LoadCareerWindow(true, &mFont1, 0, 0, StartAtHome, StartAtHome, 0, 0);
            break;
        case OPTIONS_LOAD_REPLAY:
            mDesiredState = OPTIONSTATE_REPLAY;
            mpLoadReplayWindow = new LoadReplayWindow(&mFont1, 0, 0, StartAtHome, StartAtHome, 0, 0);
            break;
        case OPTIONS_BACK: mDesiredState = OPTIONSTATE_MAIN; break;
        default: return OPTIONS_WAITING;
        }
    }
    else if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        mDesiredState = OPTIONSTATE_MAIN;
    }
    return OPTIONS_WAITING;
}

/** Let the memory card screen load a replay, which ends the options screen. */
Sint32 OptionsScreen::handle_load_replay_press()
{
    Sint32 result = mpLoadReplayWindow->handlePress();
    if (result == OPTIONS_DONE || result == OPTIONS_CANCELED)
    {
        delete mpLoadReplayWindow;
        mpLoadReplayWindow = 0;
        mDesiredState = OPTIONSTATE_MEMORY_CARD;
    }
    return result == OPTIONS_DONE;
}

/**
 * Let the memory card screen load or save the career. A loaded career ends the
 * options screen, which is then opened again with the new settings.
 */
Sint32 OptionsScreen::handle_load_career_press()
{
    Sint32 result = mpLoadCareerWindow->handlePress();
    if (result == OPTIONS_DONE || result == OPTIONS_CANCELED)
    {
        bool loading = mpLoadCareerWindow->mLoading;
        delete mpLoadCareerWindow;
        mpLoadCareerWindow = 0;
        if (result == OPTIONS_DONE && loading)
        {
            FrontEnd2_ReloadOptions = 1;
            return OPTIONS_DONE;
        }
        mDesiredState = OPTIONSTATE_MEMORY_CARD;
    }
    return OPTIONS_WAITING;
}

/**
 * Let the window with a player's controls handle the buttons, and go back to the
 * main menu when the player leaves it.
 */
Sint32 OptionsScreen::handle_controller_press()
{
    Sint32 result = mpControlsWindow->handlePress();
    if (result == OPTIONS_DONE || result == OPTIONS_CANCELED)
    {
        delete mpControlsWindow;
        mpControlsWindow = 0;
        mDesiredState = OPTIONSTATE_MAIN;
    }
    return OPTIONS_WAITING;
}

/**
 * Show the options screen until the player leaves it or the game is started
 * over, and keep the settings. Returns MENU_BACK when the player went back, otherwise 0.
 */
Sint32 Options_Main(void)
{
    Uint32 oldSkyColor = Db_SkyColor;
    Db_SkyColor = 0;
    Db_UpdateSky();

    PREMgr->loadPRE("options.pre");
    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    OptionsScreen *pScreen = new OptionsScreen;
    PREMgr->unloadPRE("options.pre");
    pScreen->GetSettings();

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Utils_StopFade();
    Sint32 result;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();

        result = pScreen->handlePress();
        if (result != OPTIONS_WAITING) break;
        if (SoftReboot())
        {
            pScreen->CommitChanges();
            break;
        }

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
    pScreen->CommitChanges();
    delete pScreen;
    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2tricks.fnt");
    SuperMem_CheckForLeaks();

    if (result == OPTIONS_CANCELED) return MENU_BACK;
    return 0;
}

// The rest of the module.
#include "RECORDS.cpp"
#include "LEVELGOAL.cpp"
#include "LEVELVIDEO.cpp"
#include "SETTINGS.cpp"
#include "FRONTTOOLS.cpp"
