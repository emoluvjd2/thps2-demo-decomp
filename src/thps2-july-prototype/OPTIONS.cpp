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
#include "GAMEFMV.h"
#include "GAMEPREFERENCES.h"
#include "LOCALTXT.h"
#include "M3DINIT.h"
#include "M3DMATHS.h"
#include "MAIN.h"
#include "MEM.h"
#include "PAD.h"
#include "PRE.h"
#include "PREMGR.h"
#include "REDBOOK.h"
#include "RELOC.h"
#include "SCAMERA.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "UTILS.h"
#include "MENU.h"
#include "MOVIETRACKS.h"
#include "SCREENELEMENTS.h"
#include "LEVELPREVIEW.h"
#include "CHEATSWINDOW.h"
#include "RECORDS.h"
#include "SETTINGS.h"
#include "OPTIONS.h"

/** Turn in each frame of the turning models. */
static const Sint32 ModelTurnSpeed = 30;

/** Height of the button prompts, a little above that of the other screens. */
static const Sint32 OptionsPromptY = 214;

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
 * Build the options screen: backgrounds, fonts, the three menus, the button
 * prompts, the cheats and the turning models. It opens on the main menu.
 */
OptionsScreen::OptionsScreen() : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    PREMgr->loadPRE("options.pre");
    mState = OPTIONSTATE_MAIN;
    mDesiredState = OPTIONSTATE_MAIN;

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

    mpMainMenu = new ScrollingMenu2(0, 40, SCREENWIDTH, 163, JUST_CENTER, 3, 2, true);
    mpMovieMenu = new VerticalMenu2(0, 90, SCREENWIDTH, 120, JUST_CENTER, JUST_TOP, 3);
    mpCardMenu = new VerticalMenu2(0, 100, SCREENWIDTH, 120, JUST_CENTER, JUST_TOP, 3);

    mpProps = new TextMenuProperties;
    mpProps->TheFont = mFont1;
    mpProps->TheFont.R = 128;
    mpProps->TheFont.G = 128;
    mpProps->TheFont.B = 128;
    mpProps->TheFont.Scale = SmallTextScale;
    mpProps->BigScale = SmallTextScale;
    mpProps->NormalScale = SmallTextScale;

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
    const char *tipOptions[3] = {GameText.pTrickTips, GameText.pOn, GameText.pOff};
    mpMainMenuItem[8] = new SelectMenuItem(OPTIONS_TRICKTIPS, *mpProps, tipOptions, 3, 1);
    mpTrickTipsItem = mpMainMenuItem[8];
    const char *scoreOptions[3] = {GameText.pScoreDisplay, GameText.pOn, GameText.pOff};
    mpMainMenuItem[9] = new SelectMenuItem(OPTIONS_SCORE_DISPLAY, *mpProps, scoreOptions, 3, 1);
    mpScoreDisplayItem = mpMainMenuItem[9];
    mpMainMenuItem[10] = new TextMenuItem(OPTIONS_BACK, GameText.pBackToMainMenu, *mpProps);

    mpMovieMenuItem[0] = new TextMenuItem(OPTIONS_CINEMATICS, GameText.pCinematics, *mpProps);
    mpMovieMenuItem[1] = new TextMenuItem(OPTIONS_GAMECREDITS, GameText.pGameCredits, *mpProps);
    mpMovieMenuItem[2] = new TextMenuItem(OPTIONS_MUSICCREDITS, GameText.pMusicCredits, *mpProps);
    mpMovieMenuItem[2]->Selectable = false;
    mpMovieMenuItem[3] = new TextMenuItem(OPTIONS_BMXDEMO, GameText.pMatHoffmanDemo, *mpProps);
    mpMovieMenuItem[4] = new TextMenuItem(OPTIONS_BACK, GameText.pGapsBack, *mpProps);

    mpCardMenuItem[0] = new TextMenuItem(OPTIONS_LOAD_DATA, GameText.pLoadData, *mpProps);
    mpCardMenuItem[1] = new TextMenuItem(OPTIONS_SAVE_DATA, GameText.pSaveData, *mpProps);
    mpCardMenuItem[2] = new TextMenuItem(OPTIONS_LOAD_REPLAY, GameText.pLoadReplay, *mpProps);
    mpCardMenuItem[3] = new TextMenuItem(OPTIONS_BACK, GameText.pGapsBack, *mpProps);

    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mpMainMenuItem[i]) mpMainMenu->addItem(mpMainMenuItem[i]);
        if (mpMovieMenuItem[i]) mpMovieMenu->addItem(mpMovieMenuItem[i]);
        if (mpCardMenuItem[i]) mpCardMenu->addItem(mpCardMenuItem[i]);
    }

    mpLeftArrow = new Sprite2("s2arrow9.bmp", 1, 0, 0);
    mpLeftArrow->removeFromMemory();
    mpRightArrow = new Sprite2("s2arrow8.bmp", 1, 0, 0);
    mpRightArrow->removeFromMemory();
    mpMainMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpMainMenu->activate();
    mpMovieMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpMovieMenu->activate();
    mpCardMenu->setArrows(mpLeftArrow, mpRightArrow, 5);
    mpCardMenu->activate();

    addItem(new PromptScreenElement("s2prmpt5.bmp", GameText.pPromptSelect, &mFont2, 122, OptionsPromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt1.bmp", GameText.pPromptAccept, &mFont2, 217, OptionsPromptY, StartAtHome, HiddenPromptY));
    addItem(new PromptScreenElement("s2prmpt2.bmp", GameText.pPromptBack, &mFont2, 323, OptionsPromptY, StartAtHome, HiddenPromptY));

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
    // One lamp straight below, a stronger one straight above and a weak one along the view.
    mLight.LightMatrix[0][0] = 0;
    mLight.LightMatrix[0][1] = ONE;
    mLight.LightMatrix[0][2] = 0;
    mLight.LightMatrix[1][0] = 0;
    mLight.LightMatrix[1][1] = -ONE;
    mLight.LightMatrix[1][2] = 0;
    mLight.LightMatrix[2][0] = 0;
    mLight.LightMatrix[2][1] = 0;
    mLight.LightMatrix[2][2] = ONE;
    mLight.ColorMatrix[0][0] = 640;
    mLight.ColorMatrix[0][1] = 2944;
    mLight.ColorMatrix[0][2] = 320;
    mLight.ColorMatrix[1][0] = 640;
    mLight.ColorMatrix[1][1] = 2944;
    mLight.ColorMatrix[1][2] = 320;
    mLight.ColorMatrix[2][0] = 640;
    mLight.ColorMatrix[2][1] = 2944;
    mLight.ColorMatrix[2][2] = 320;
    mLight.BackColor[0] = 2176;
    mLight.BackColor[1] = 2176;
    mLight.BackColor[2] = 2176;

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
    PREMgr->unloadPRE("options.pre");
}

/** Free the pictures, the menus with their entries and the open windows. */
OptionsScreen::~OptionsScreen()
{
    delete mpBackground;
    delete mpVideoBackground;
    delete mpMainMenu;
    delete mpMovieMenu;
    delete mpCardMenu;
    delete mpProps;
    delete mpLeftArrow;
    delete mpRightArrow;
    delete mpGapChecklist;
    delete mpHighScoreWindow;
    delete mpSoundLevelsWindow;
    delete mpLoadCareerWindow;
    delete mpLoadReplayWindow;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        delete mpMainMenuItem[i];
        delete mpMovieMenuItem[i];
        delete mpCardMenuItem[i];
    }
}

/** Make the switches and the cheats show the settings in use. */
void OptionsScreen::GetSettings()
{
    mpTrickTipsItem->InternalState = GPreferences.Options.TrickTipsEnabled ? SelectMenuItem::ChoiceOn : SelectMenuItem::ChoiceOff;
    mpScoreDisplayItem->InternalState = GPreferences.Options.ScoreDisplayEnabled ? SelectMenuItem::ChoiceOn : SelectMenuItem::ChoiceOff;
    mpCheatsWindow->GetSettings();
}

/** Put the switches and the cheats into the settings in use, and copy the settings into the career. */
void OptionsScreen::CommitChanges()
{
    GPreferences.Options.TrickTipsEnabled = mpTrickTipsItem->InternalState == SelectMenuItem::ChoiceOn;
    GPreferences.Options.ScoreDisplayEnabled = mpScoreDisplayItem->InternalState == SelectMenuItem::ChoiceOn;
    mpCheatsWindow->CommitChanges();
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
 * shown, with its turning model. Player 2's controls
 * can only be chosen while there is a second controller.
 */
void OptionsScreen::update()
{
    if (mDesiredState != mState)
    {
        mState = mDesiredState;
        Pad_ClearTriggers(&Pad[0]);
        Pad_ClearTriggers(&Pad[1]);
    }

    mpCardModel->mHide = true;
    mpBoomBoxModel->mHide = true;
    mpControllerModel->mHide = true;
    mpCheatsWindow->mHide = true;

    switch (mState)
    {
    case OPTIONSTATE_MAIN:
        mpMainMenu->activate();
        mpMainMenu->processPress(Menu_GetAnyPress());
        mpMainMenu->update();
        mpMainMenu->draw();
        break;
    case OPTIONSTATE_MOVIES:
        mpMovieMenu->draw();
        mpMovieMenu->processPress(Menu_GetAnyPress());
        mpMovieMenu->update();
        break;
    case OPTIONSTATE_MEMORY_CARD:
        mpCardModel->mHide = false;
        mpCardMenu->draw();
        mpCardMenu->processPress(Menu_GetAnyPress());
        mpCardMenu->update();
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
        break;
    case OPTIONSTATE_CHEATS:
        // The cheats are also in the screen's list of elements, so they are moved and drawn twice.
        mpCheatsWindow->mHide = false;
        mpCheatsWindow->update();
        mpCheatsWindow->draw(mScreenX, mScreenY);
        break;
    case OPTIONSTATE_SOUND:
        mpBoomBoxModel->mHide = false;
        mpSoundLevelsWindow->update();
        mpSoundLevelsWindow->draw(mScreenX, mScreenY);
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
        break;
    }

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

/** Handle the buttons in the main menu. X opens the highlighted entry. */
Sint32 OptionsScreen::handle_main_press()
{
    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        switch (mpMainMenu->getHighlighted())
        {
        case OPTIONS_TITLE: break; // No menu has a title.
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
        case OPTIONS_CHEATS: mDesiredState = OPTIONSTATE_CHEATS; break;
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
 * Handle the buttons in the movie menu. The credits end the options screen. The
 * Mat Hoffman demo shows the movie after the intro.
 */
Sint32 OptionsScreen::handle_movie_press()
{
    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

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
        case OPTIONS_GAMECREDITS:
        case OPTIONS_MUSICCREDITS: FrontEnd2_EnterCredits = 1; return OPTIONS_DONE;
        case OPTIONS_BMXDEMO: GameFMV_PlayMovie(-MOVIE_BMXDEMO); break;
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

/** Let the list of movies handle the buttons, and go back to the movie menu when the player leaves it. */
Sint32 OptionsScreen::handle_cinematics_press()
{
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
 * Handle the buttons in the memory card menu: X opens the
 * screen for saving, for loading or for a replay, or goes back to the main menu
 * from the last item. Triangle goes back too.
 */
Sint32 OptionsScreen::handle_load_press()
{
    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_MENUCHANGE2, NormalSoundVolume, 0);

    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        switch (mpCardMenu->getHighlighted())
        {
        case OPTIONS_SAVE_DATA:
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

/** Let the memory card screen load or save the career. */
Sint32 OptionsScreen::handle_load_career_press()
{
    Sint32 result = mpLoadCareerWindow->handlePress();
    if (result == OPTIONS_DONE || result == OPTIONS_CANCELED)
    {
        delete mpLoadCareerWindow;
        mpLoadCareerWindow = 0;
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
    InFrontEnd = 1;
    Db_SkyColor = 0;
    Db_UpdateSky();

    FontManager::LoadFont("mainf.fnt");
    FontManager::LoadFont("s2font2.fnt");
    FontManager::LoadFont("s2tricks.fnt");
    OptionsScreen *pScreen = new OptionsScreen;
    pScreen->GetSettings();

    Pad_ClearTriggers(&Pad[0]);
    Pad_ClearTriggers(&Pad[1]);

    Sint32 result;
    while (1)
    {
        FrontEnd2_UpdateMusicLoop();
        GStartTime = Vblanks;
        Db_FlipClear();
        Pad_Update();

        Sint32 press = pScreen->handlePress();
        if (press != OPTIONS_WAITING)
        {
            result = press;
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
    pScreen->CommitChanges();
    delete pScreen;
    FontManager::UnloadFont("mainf.fnt");
    FontManager::UnloadFont("s2font2.fnt");
    FontManager::UnloadFont("s2tricks.fnt");
    SuperMem_CheckForLeaks();
    InFrontEnd = 0;

    if (result == OPTIONS_CANCELED) return MENU_BACK;
    return 0;
}

// The rest of the module.
#include "RECORDS.cpp"
#include "LEVELGOAL.cpp"
#include "LEVELVIDEO.cpp"
#include "SETTINGS.cpp"
