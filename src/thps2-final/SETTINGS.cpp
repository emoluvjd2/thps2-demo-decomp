// SETTINGS.cpp -- Windows of the options screen: movies, sound levels, memory
// card, controls and cheats.

#include "TYPES.h"
#include "globals.h"
#include "SETTINGS.h"
#include "CAREER.h"
#include "FRONTEND2.h"
#include "FRONTEND2STATE.h"
#include "GAMEFMV.h"
#include "GAMEPREFERENCES.h"
#include "LOCALTXT.h"
#include "MAIN.h"
#include "MEMCARD.h"
#include "MOVIEDETAILS.h"
#include "OPTIONS.h"
#include "PAD.h"
#include "PLAYERS.h"
#include "REDBOOK.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "STATS.h"
#include "STATSTABLE.h"
#include <STDIO.H>
#include "MENUITEMS.h"
#include "CHEATSWINDOW.h"
#include "FRONTTOOLS.h"

/** Medals that open a movie. */
static const Sint32 MovieMedals = 3;

/** Pictures of the skaters in one row below the cheats. */
static const Sint32 PortraitsInRow = 8;

/** Distance from one of these pictures to the next. */
static const Sint32 PortraitWidth = 48;

/** Frames between the repeats of a held direction in the menu of cheats. */
static const Sint32 CheatRepeatFrames = 10;

/** Least and most build in percent that the weight cheat gives. */
static const Sint32 MinimumBuild = 50;
static const Sint32 MaximumBuild = 150;

/** Change of the build with each press. */
static const Sint32 BuildStep = 10;

/** Number of the first movie. The numbers count down from it. */
static const Sint32 FirstMovie = -1;

/**
 * List a movie, which can only be chosen once it is earned.
 *
 * @param pWindow  The list.
 * @param pMovie  The movie.
 * @param movie  Its number.
 * @param place  Its place in the list.
 */
static inline void AddMovie(CinematicsWindow *pWindow, SMovieDetails *pMovie, Sint32 movie, Sint32 place)
{
    pWindow->mpMenuItem[place] = new TextMenuItem(movie, pMovie->title, *pWindow->mpProps);
    pWindow->mpMenu->addItem(pWindow->mpMenuItem[place]);
    if (!pWindow->movie_unlocked(pMovie->condition, movie)) pWindow->mpMenuItem[place]->Selectable = false;
}

/**
 * Build the list of movies. Movies of secret skaters are only listed once their
 * skaters are available, and McSqueeb's once Tony Hawk's third costume is
 * unlocked. The ones not earned yet cannot be chosen.
 *
 * @param pFont  Font of the list.
 * @param pLeftArrow  Arrow before the highlighted movie.
 * @param pRightArrow  Arrow behind it.
 */
CinematicsWindow::CinematicsWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow)
    : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mpMenu = new ScrollingMenu2(0, 40, 512, 160, JUST_CENTER, 100, 2, true);

    mpProps = new TextMenuProperties;
    mpProps->TheFont = *pFont;
    mpProps->TheFont.R = 128;
    mpProps->TheFont.G = 128;
    mpProps->TheFont.B = 128;
    mpProps->TheFont.Scale = SmallTextScale;
    mpProps->TheFont.JustX = JUST_CENTER;
    mpProps->BigScale = SmallTextScale;
    mpProps->NormalScale = SmallTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpMenuItem[i] = 0;

    Sint32 count = 0;
    Sint32 movie = FirstMovie;
    for (SMovieDetails *pMovie = GameFMV_MovieDetails; pMovie->name; pMovie++, movie--)
    {
        if (pMovie->condition == MOVIE_MEDALS)
        {
            AddMovie(this, pMovie, movie, count);
            count++;
        }
        else if (pMovie->condition == MOVIE_MCSQUEEB)
        {
            if (!(Stats[TonyHawk].Flags & SKATER_COSTUME3_LOCKED))
            {
                AddMovie(this, pMovie, movie, count);
                count++;
            }
        }
        else if (pMovie->condition == MOVIE_SECRET_SKATER)
        {
            Sint32 skater = -1;
            for (Sint32 i = 0; i < SkaterStatsCount; i++)
            {
                if (Stats[i].STR == movie) skater = i;
            }
            if (Stats[skater].Available)
            {
                AddMovie(this, pMovie, movie, count);
                count++;
            }
        }
        else if (pMovie->title)
        {
            AddMovie(this, pMovie, movie, count);
            count++;
        }
    }

    mpMenuItem[count] = new TextMenuItem(0, GameText.pGapsBack, *mpProps);
    mpMenu->addItem(mpMenuItem[count]);
    mpMenu->setArrows(pLeftArrow, pRightArrow, 5);
    mpMenu->activate();
}

/** Free the list and its entries. */
CinematicsWindow::~CinematicsWindow()
{
    delete mpMenu;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpMenuItem[i];
    delete mpProps;
}

/** Move what the window holds. */
void CinematicsWindow::update()
{
    ScreenElementList::update();
}

/** Scroll and draw the list, which the first pad moves. */
void CinematicsWindow::draw(Sint32 x, Sint32 y)
{
    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
    if (mpMenu)
    {
        mpMenu->draw();
        mpMenu->processPress(Menu_GetPress(0, false));
        mpMenu->update();
    }
    ScreenElementList::draw(x, y);
}

/** Play the highlighted movie, without the menu music, or leave the list. */
Sint32 CinematicsWindow::handlePress()
{
    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        if (mpMenu->getHighlighted() == 0) return OPTIONS_DONE;

        FrontEnd2_MusicLoopDesiredVol = FrontEnd2_MusicLoopCurrentVol = 0;
        if (FrontEnd2_MusicLoopVoice != NoMusicLoop)
        {
            SFX_Stop(FrontEnd2_MusicLoopVoice);
            FrontEnd2_MusicLoopVoice = NoMusicLoop;
        }
        GameFMV_PlayMovie(mpMenu->getHighlighted());
        FrontEnd2_MusicLoopCurrentVol = 0;
        FrontEnd2_MusicLoopDesiredVol = MaxSoundVolume;
        FrontEnd2_BeginMusicLoop();
    }
    if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        return OPTIONS_CANCELED;
    }
    return OPTIONS_WAITING;
}

/**
 * Test whether the player has earned a movie.
 *
 * @param condition  What the movie asks for, MOVIE_.
 * @param movie  Number of the movie, which skaters and levels refer to.
 */
bool CinematicsWindow::movie_unlocked(Uint16 condition, Sint32 movie)
{
    switch (condition)
    {
    case MOVIE_MEDALS:
        for (Sint32 i = 0; i < SkaterStatsCount; i++)
        {
            if (Career_CountAllMedals(Career_GetCharacterProgress(i)) >= MovieMedals) return true;
        }
        return false;
    case MOVIE_MCSQUEEB: return (Career_GetCharacterProgress(0)->NumBronze & CareerMcSqueebMovieBit) != 0;
    case MOVIE_SKATER:
    case MOVIE_SECRET_SKATER:
    {
        Sint32 skater = -1;
        for (Sint32 i = 0; i < SkaterStatsCount; i++)
        {
            if (Stats[i].STR == movie) skater = i;
        }
        if (Stats[skater].Flags & SKATER_CUSTOM)
        {
            for (Sint32 i = 0; i < CustomSkaterCount; i++)
            {
                if (Career_CountGoldMedals(Career_GetCharacterProgress(GetCustomSkaterIndex(i))) >= MovieMedals) return true;
            }
        }
        else if (Career_CountGoldMedals(Career_GetCharacterProgress(skater)) >= MovieMedals)
        {
            return true;
        }
        break;
    }
    case MOVIE_OPEN: return true;
    case MOVIE_LEVEL:
    {
        Sint32 level = -1;
        for (Sint32 i = 0; i < NUMLEVELS; i++)
        {
            if (Levels[i].FMV == movie) level = i;
        }
        if (Career_LevelOpen(level, GAME_SINGLE)) return true;
        break;
    }
    case MOVIE_HIDDEN: break;
    }
    return false;
}

/**
 * Build the sound levels: two bars of twelve lights, with a song playing to
 * listen to.
 *
 * @param pFont  Font of the menu.
 * @param pLeftArrow  Arrow before the highlighted entry.
 * @param pRightArrow  Arrow behind it.
 */
SoundLevelsWindow::SoundLevelsWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow)
    : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mpMenu = new VerticalMenu2(0, 50, 512, 190, JUST_CENTER, JUST_CENTER, 30);

    mpProps = new TextMenuProperties;
    mpProps->TheFont = *pFont;
    mpProps->TheFont.R = 128;
    mpProps->TheFont.G = 128;
    mpProps->TheFont.B = 128;
    mpProps->TheFont.Scale = SmallTextScale;
    mpProps->TheFont.JustX = JUST_CENTER;
    mpProps->BigScale = SmallTextScale;
    mpProps->NormalScale = SmallTextScale;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mpMenuItem[i] = 0;

    mpMenuItem[0] = new TextMenuItem(SOUND_VOLUME, GameText.pSFXLevel, *mpProps);
    mpMenu->addItem(mpMenuItem[0]);
    mpMenuItem[1] = new TextMenuItem(MUSIC_VOLUME, GameText.pMusicLevel, *mpProps);
    mpMenu->addItem(mpMenuItem[1]);
    mpMenuItem[2] = new TextMenuItem(SOUND_DONE, GameText.pGapsBack, *mpProps);
    mpMenu->addItem(mpMenuItem[2]);
    mpMenu->setArrows(pLeftArrow, pRightArrow, 5);
    mpMenu->activate();

    mpDotsSprite = new Sprite2("s2dots12.bmp", 1, 0, 0);
    mpSoundLevel = new LightBar(0, mpDotsSprite, 5, MaxSavedVolume);
    mpMusicLevel = new LightBar(0, mpDotsSprite, 5, MaxSavedVolume);
    Redbook_XANextTrack(1);
}

/** Free the menu and the bars, stop the song and start the menu music again. */
SoundLevelsWindow::~SoundLevelsWindow()
{
    delete mpMenu;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mpMenuItem[i];
    delete mpProps;
    delete mpDotsSprite;
    delete mpSoundLevel;
    delete mpMusicLevel;
    Redbook_XAStop();
    FrontEnd2_MusicLoopCurrentVol = FrontEnd2_MusicLoopDesiredVol = MaxSoundVolume;
    if (FrontEnd2_MusicLoopVoice == NoMusicLoop) FrontEnd2_BeginMusicLoop();
}

/**
 * Change the highlighted level with left and right and use both levels at once.
 * The song plays while the music is highlighted, otherwise the menu music.
 */
void SoundLevelsWindow::update()
{
    Sint32 item = mpMenu->getHighlighted();
    if (item == MUSIC_VOLUME)
    {
        FrontEnd2_MusicLoopCurrentVol = FrontEnd2_MusicLoopDesiredVol = 0;
        Redbook_XAPause(false);
    }
    else
    {
        Redbook_XAPause(true);
    }

    if (item == SOUND_VOLUME || item == MUSIC_VOLUME)
    {
        Sint32 *pLevel = item == SOUND_VOLUME ? &GPreferences.Options.SFXVolume : &GPreferences.Options.MusicVolume;
        if (Pad[0].Left.Triggered || Pad[1].Left.Triggered)
            (*pLevel)--;
        else if (Pad[0].Right.Triggered || Pad[1].Right.Triggered)
            (*pLevel)++;
        if (*pLevel < 0) *pLevel = 0;
        if (*pLevel >= MaxSavedVolume) *pLevel = MaxSavedVolume;

        if (Pad[0].Left.Triggered || Pad[1].Left.Triggered || Pad[0].Right.Triggered || Pad[1].Right.Triggered)
        {
            Pad[0].Left.Triggered = 0;
            Pad[1].Left.Triggered = 0;
            Pad[0].Right.Triggered = 0;
            Pad[1].Right.Triggered = 0;
            if (item == SOUND_VOLUME)
            {
                SFXLEVEL = GPreferences.Options.SFXVolume * CareerSfxLevelPerVolume;
                SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            }
        }
    }

    mpSoundLevel->setValues(GPreferences.Options.SFXVolume, GPreferences.Options.SFXVolume);
    mpMusicLevel->setValues(GPreferences.Options.MusicVolume, GPreferences.Options.MusicVolume);
    SFXLEVEL = GPreferences.Options.SFXVolume * MaxSoundVolume / MaxSavedVolume;
    XALEVEL = GPreferences.Options.MusicVolume * XA_MAX_VOL / MaxSavedVolume;
    if (item != MUSIC_VOLUME) FrontEnd2_MusicLoopDesiredVol = FrontEnd2_MusicLoopCurrentVol = MaxSoundVolume;
    if (FrontEnd2_MusicLoopDesiredVol > 0 && FrontEnd2_MusicLoopVoice == NoMusicLoop) FrontEnd2_BeginMusicLoop();
    Redbook_XAUpdateVolume();
    Redbook_XAUpdate();
    ScreenElementList::update();
}

/** Draw the menu and the two bars. */
void SoundLevelsWindow::draw(Sint32 x, Sint32 y)
{
    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
    if (mpMenu)
    {
        mpMenu->draw();
        mpMenu->processPress(Menu_GetAnyPress());
        mpMenu->update();
    }
    mpSoundLevel->draw(190, 98);
    mpMusicLevel->draw(190, 140);
    ScreenElementList::draw(x, y);
}

/** Leave the sound levels with X on the last entry or with Triangle. */
Sint32 SoundLevelsWindow::handlePress()
{
    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        if (mpMenu->getHighlighted() == SOUND_DONE)
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            return OPTIONS_DONE;
        }
    }
    if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        return OPTIONS_CANCELED;
    }
    return OPTIONS_WAITING;
}

/** Test whether left and right change the highlighted entry. */
bool SoundLevelsWindow::ShowsChangePrompt()
{
    return mpMenu->getHighlighted() != SOUND_DONE;
}

/** Test whether X takes the highlighted entry. */
bool SoundLevelsWindow::ShowsAcceptPrompt()
{
    return !ShowsChangePrompt();
}

/**
 * Open the memory card screen.
 *
 * @param loading  Load a career instead of saving it.
 */
LoadCareerWindow::LoadCareerWindow(Sint32 loading, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow)
    : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    if (loading)
        MMU_InitLoadCareerScreen(true, true, false);
    else
        MMU_InitSaveCareerScreen(STATUS_MEMCARDMENUS, STATUS_MEMCARDMENUS, 1);
    mLoading = loading;
}

/** Nothing more to free: the memory card screen is freed when it is done. */
LoadCareerWindow::~LoadCareerWindow()
{
}

/** Move what the window holds. */
void LoadCareerWindow::update()
{
    ScreenElementList::update();
}

/** Draw the memory card screen. */
void LoadCareerWindow::draw(Sint32 x, Sint32 y)
{
    MMU_DrawIngameScreen();
    ScreenElementList::draw(x, y);
}

/** Run the memory card screen, and free it when it is done. */
Sint32 LoadCareerWindow::handlePress()
{
    Sint32 result = MMU_UpdateIngameScreen();
    if (result == MEMRESULT_DONE || result == MEMRESULT_BACK) MMU_FreeIngameScreen(result);
    return result;
}

/** Open the memory card screen. */
LoadReplayWindow::LoadReplayWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow)
    : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    MMU_InitLoadVideoScreen(1);
}

/** Nothing more to free: the memory card screen is freed when it is done. */
LoadReplayWindow::~LoadReplayWindow()
{
}

/** Move what the window holds. */
void LoadReplayWindow::update()
{
    ScreenElementList::update();
}

/** Draw the memory card screen. */
void LoadReplayWindow::draw(Sint32 x, Sint32 y)
{
    MMU_DrawIngameScreen();
    ScreenElementList::draw(x, y);
}

/** Run the memory card screen, and free it when it is done. */
Sint32 LoadReplayWindow::handlePress()
{
    Sint32 result = MMU_UpdateIngameScreen();
    if (result == MEMRESULT_DONE || result == MEMRESULT_BACK) MMU_FreeIngameScreen(result);
    return result;
}

/**
 * Build the controls of one player: what the four shoulder buttons do, the kick
 * by itself and the vibration.
 *
 * @param player  Player whose controller it is.
 * @param pFont  Font of the menu.
 * @param homeX  Not used, like homeY, screenX and screenY.
 * @param pLeftArrow  Arrow before the highlighted entry.
 * @param pRightArrow  Arrow behind it.
 */
PlayerControlsWindow::PlayerControlsWindow(Sint32 player, Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow)
    : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mPlayer = player;
    mMenu = new VerticalMenu2(12, 55, 500, 130, JUST_CENTER, JUST_CENTER, 3);

    mProps = new TextMenuProperties;
    mProps->TheFont = *pFont;
    mProps->TheFont.R = 128;
    mProps->TheFont.G = 128;
    mProps->TheFont.B = 128;
    mProps->TheFont.Scale = SmallTextScale;
    mProps->TheFont.JustX = JUST_CENTER;
    mProps->BigScale = SmallTextScale;
    mProps->NormalScale = SmallTextScale;

    mTitleProps = new TextMenuProperties;
    *mTitleProps = *mProps;
    mTitleProps->SelectedR = TitleRed;
    mTitleProps->SelectedG = TitleGreen;
    mTitleProps->SelectedB = TitleBlue;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mItem[i] = 0;

    char title[32];
    sprintf(title, GameText.pControls, mPlayer + 1);
    Sint32 count = 0;
    mItem[count] = new TitleMenuItem(0, title, *mTitleProps, true);
    mMenu->addItem(mItem[count++]);
    TextMenuItem *pButton;
    mItem[count] = pButton = new TextMenuItem(CONTROL_L1, "TEMP", *mProps);
    mButton[CONTROL_L1] = pButton;
    mMenu->addItem(mItem[count++]);
    mItem[count] = pButton = new TextMenuItem(CONTROL_R1, "TEMP", *mProps);
    mButton[CONTROL_R1] = pButton;
    mMenu->addItem(mItem[count++]);
    mItem[count] = pButton = new TextMenuItem(CONTROL_L2, "TEMP", *mProps);
    mButton[CONTROL_L2] = pButton;
    mMenu->addItem(mItem[count++]);
    mItem[count] = pButton = new TextMenuItem(CONTROL_R2, "TEMP", *mProps);
    mButton[CONTROL_R2] = pButton;
    mMenu->addItem(mItem[count++]);
    const char *kickOptions[3] = {GameText.pAutoKick, GameText.pOn, GameText.pOff};
    mItem[count] = new SelectMenuItem(CONTROL_AUTO_KICK, *mProps, kickOptions, 3, 1);
    mAutoKick = mItem[count];
    mMenu->addItem(mItem[count++]);
    const char *vibrationOptions[3] = {GameText.pVibration, GameText.pOn, GameText.pOff};
    mItem[count] = new SelectMenuItem(CONTROL_VIBRATION, *mProps, vibrationOptions, 3, 1);
    mVibration = mItem[count];
    mMenu->addItem(mItem[count++]);
    mItem[count] = new TextMenuItem(CONTROL_RESET, GameText.pResetToDefaults, *mProps);
    mMenu->addItem(mItem[count++]);
    mItem[count] = new TextMenuItem(CONTROL_BACK, GameText.pGapsBack, *mProps);
    mMenu->addItem(mItem[count++]);
    mMenu->setArrows(pLeftArrow, pRightArrow, 5);
    mMenu->activate();

    mButton[CONTROL_L1]->InternalState = GPreferences.Options.ControllerFunction[mPlayer][CONTROL_L1];
    mButton[CONTROL_L2]->InternalState = GPreferences.Options.ControllerFunction[mPlayer][CONTROL_L2];
    mButton[CONTROL_R1]->InternalState = GPreferences.Options.ControllerFunction[mPlayer][CONTROL_R1];
    mButton[CONTROL_R2]->InternalState = GPreferences.Options.ControllerFunction[mPlayer][CONTROL_R2];
    mAutoKick->InternalState = GPreferences.Options.AutoKickEnabled[mPlayer] ? SelectMenuItem::ChoiceOn : SelectMenuItem::ChoiceOff;
    mVibration->InternalState = GPreferences.Options.VibrationEnabled[mPlayer] ? SelectMenuItem::ChoiceOn : SelectMenuItem::ChoiceOff;
}

/**
 * Keep what was set, unless a career was just loaded, and free the menu and its
 * entries.
 */
PlayerControlsWindow::~PlayerControlsWindow()
{
    if (!FrontEnd2_ReloadOptions)
    {
        GPreferences.Options.ControllerFunction[mPlayer][CONTROL_L1] = mButton[CONTROL_L1]->InternalState;
        GPreferences.Options.ControllerFunction[mPlayer][CONTROL_L2] = mButton[CONTROL_L2]->InternalState;
        GPreferences.Options.ControllerFunction[mPlayer][CONTROL_R1] = mButton[CONTROL_R1]->InternalState;
        GPreferences.Options.ControllerFunction[mPlayer][CONTROL_R2] = mButton[CONTROL_R2]->InternalState;
        GPreferences.Options.AutoKickEnabled[mPlayer] = mAutoKick->InternalState == SelectMenuItem::ChoiceOn;
        GPreferences.Options.VibrationEnabled[mPlayer] = mVibration->InternalState == SelectMenuItem::ChoiceOn;
    }
    delete mMenu;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mItem[i];
    delete mProps;
    delete mTitleProps;
}

/** Move what the window holds. */
void PlayerControlsWindow::update()
{
    ScreenElementList::update();
}

/**
 * Write a shoulder button and what it does, such as "L1: Spin Left".
 *
 * @param text  Receives the text.
 * @param button  The button, CONTROL_L1 to CONTROL_R2.
 * @param function  What it does, an EShoulderFunction.
 */
static void MakeButtonText(char *text, Sint32 button, Sint32 function)
{
    switch (button)
    {
    case PlayerControlsWindow::CONTROL_L1: strcpy(text, GameText.pL1); break;
    case PlayerControlsWindow::CONTROL_L2: strcpy(text, GameText.pL2); break;
    case PlayerControlsWindow::CONTROL_R1: strcpy(text, GameText.pR1); break;
    case PlayerControlsWindow::CONTROL_R2: strcpy(text, GameText.pR2); break;
    }
    switch (function)
    {
    case SHOULDER_SPIN_LEFT: sprintf(text, "%s: %s", text, GameText.pSpinLeft); break;
    case SHOULDER_NOLLIE: sprintf(text, "%s: %s", text, GameText.pNollie); break;
    case SHOULDER_SPIN_RIGHT: sprintf(text, "%s: %s", text, GameText.pSpinRight); break;
    case SHOULDER_SWITCH_CONTROL: sprintf(text, "%s: %s", text, GameText.pSwitchControl); break;
    }
}

/** Go from the last choice of an entry to the first, and from the first to the last. */
static void WrapChoice(VMenuItem *pItem, Sint32 first, Sint32 last)
{
    if (pItem->InternalState < first)
        pItem->InternalState = last;
    else if (pItem->InternalState > last)
        pItem->InternalState = first;
}

/** Write what the buttons do and draw the menu, which only its player moves. */
void PlayerControlsWindow::draw(Sint32 x, Sint32 y)
{
    char text[32];

    MakeButtonText(text, CONTROL_L1, mButton[CONTROL_L1]->InternalState);
    mButton[CONTROL_L1]->setText(text);
    MakeButtonText(text, CONTROL_L2, mButton[CONTROL_L2]->InternalState);
    mButton[CONTROL_L2]->setText(text);
    MakeButtonText(text, CONTROL_R1, mButton[CONTROL_R1]->InternalState);
    mButton[CONTROL_R1]->setText(text);
    MakeButtonText(text, CONTROL_R2, mButton[CONTROL_R2]->InternalState);
    mButton[CONTROL_R2]->setText(text);
    mVibration->Selectable = Pad_GetExtendedMode(mPlayer) != 0;

    Sint32 press = Menu_GetPress(mPlayer, false);
    bool moved = press == PressUp || press == PressDown;
    Sint32 item = mMenu->getHighlighted();
    bool changed = press == PressLeft || press == PressRight;
    bool canChange = item != CONTROL_RESET && item != CONTROL_BACK;
    if ((changed && canChange) || moved) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);

    if (mMenu)
    {
        mMenu->activate();
        mMenu->draw();
        mMenu->processPress(press);
        mMenu->update();
    }
    ScreenElementList::draw(x, y);
}

/**
 * Handle the buttons of the player: left and right change what a shoulder button
 * does, and leaving the entry gives the other buttons something else to do. The
 * window of the second player closes when the controller is taken out.
 */
Sint32 PlayerControlsWindow::handlePress()
{
    if (Pad[mPlayer].Left.Triggered || Pad[mPlayer].Right.Triggered)
    {
        Sint32 step = Pad[mPlayer].Left.Triggered ? -1 : 1;
        if (mMenu->getHighlighted() == CONTROL_L1)
        {
            mButton[CONTROL_L1]->InternalState += step;
            WrapChoice(mButton[CONTROL_L1], SHOULDER_SPIN_LEFT, SHOULDER_SWITCH_CONTROL);
            mLastButton = mMenu->getHighlighted();
        }
        else if (mMenu->getHighlighted() == CONTROL_L2)
        {
            mButton[CONTROL_L2]->InternalState += step;
            WrapChoice(mButton[CONTROL_L2], SHOULDER_SPIN_LEFT, SHOULDER_SWITCH_CONTROL);
            mLastButton = mMenu->getHighlighted();
        }
        else if (mMenu->getHighlighted() == CONTROL_R1)
        {
            mButton[CONTROL_R1]->InternalState += step;
            WrapChoice(mButton[CONTROL_R1], SHOULDER_SPIN_LEFT, SHOULDER_SWITCH_CONTROL);
            mLastButton = mMenu->getHighlighted();
        }
        else if (mMenu->getHighlighted() == CONTROL_R2)
        {
            mButton[CONTROL_R2]->InternalState += step;
            WrapChoice(mButton[CONTROL_R2], SHOULDER_SPIN_LEFT, SHOULDER_SWITCH_CONTROL);
            mLastButton = mMenu->getHighlighted();
        }
    }

    if (Pad[mPlayer].Up.Triggered || Pad[mPlayer].Down.Triggered || Pad[mPlayer].X.Triggered || Pad[mPlayer].Triangle.Triggered) RemoveDuplicates();

    if (Pad[mPlayer].X.Triggered)
    {
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        if (mMenu->getHighlighted() == CONTROL_RESET)
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            Options_InitPad(mPlayer);
            mButton[CONTROL_L1]->InternalState = GPreferences.Options.ControllerFunction[mPlayer][CONTROL_L1];
            mButton[CONTROL_L2]->InternalState = GPreferences.Options.ControllerFunction[mPlayer][CONTROL_L2];
            mButton[CONTROL_R1]->InternalState = GPreferences.Options.ControllerFunction[mPlayer][CONTROL_R1];
            mButton[CONTROL_R2]->InternalState = GPreferences.Options.ControllerFunction[mPlayer][CONTROL_R2];
            mAutoKick->InternalState = GPreferences.Options.AutoKickEnabled[mPlayer] ? SelectMenuItem::ChoiceOn : SelectMenuItem::ChoiceOff;
            mVibration->InternalState = GPreferences.Options.VibrationEnabled[mPlayer] ? SelectMenuItem::ChoiceOn : SelectMenuItem::ChoiceOff;
            return OPTIONS_WAITING;
        }
        else if (mMenu->getHighlighted() == CONTROL_BACK)
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            return OPTIONS_DONE;
        }
    }
    if (Pad[mPlayer].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        return OPTIONS_CANCELED;
    }
    if (mPlayer == 1 && Pad[1].Type == CTRL_NONE) return OPTIONS_CANCELED;
    return OPTIONS_WAITING;
}

/** Test whether no other button does the same as this one. */
bool PlayerControlsWindow::IsUnique(VMenuItem *pItem)
{
    Sint32 count = 0;
    for (Sint32 i = 1; i < ButtonCount + 1; i++)
    {
        if (mItem[i]->InternalState == pItem->InternalState) count++;
    }
    return count < 2;
}

/**
 * Give the buttons that do the same as another one something else to do. The
 * button that was changed last keeps what it does.
 */
void PlayerControlsWindow::RemoveDuplicates()
{
    VMenuItem *pLast = 0;
    for (Sint32 i = 1; i < ButtonCount + 1; i++)
    {
        if (mItem[i]->ID == mLastButton) pLast = mItem[i];
    }
    for (Sint32 i = 1; i < ButtonCount + 1; i++)
    {
        if (mItem[i] != pLast)
        {
            while (!IsUnique(mItem[i]))
            {
                mItem[i]->InternalState++;
                WrapChoice(mItem[i], SHOULDER_SPIN_LEFT, SHOULDER_SWITCH_CONTROL);
            }
        }
    }
}

/** Test whether left and right change the highlighted entry. */
bool PlayerControlsWindow::ShowsChangePrompt()
{
    return mMenu->getHighlighted() != CONTROL_RESET && mMenu->getHighlighted() != CONTROL_BACK;
}

/** Test whether X takes the highlighted entry. */
bool PlayerControlsWindow::ShowsAcceptPrompt()
{
    return !ShowsChangePrompt();
}

/**
 * Build the cheats: an entry for each one, question marks for the ones the player
 * has not earned, and the pictures of the skaters, gray for the ones that have
 * not finished the career.
 *
 * @param pFont  Font of the menu.
 * @param pLeftArrow  Arrow before the highlighted entry.
 * @param pRightArrow  Arrow behind it.
 */
CheatsWindow::CheatsWindow(Font *pFont, Sint32 homeX, Sint32 homeY, Sint32 screenX, Sint32 screenY, Sprite2 *pLeftArrow, Sprite2 *pRightArrow)
    : ScreenElementList(0, 0, StartAtHome, StartAtHome)
{
    mMenu = new ScrollingMenu2(0, 42, 512, 80, JUST_CENTER, 100, 2, true);

    mProps = new TextMenuProperties;
    mProps->TheFont = *pFont;
    mProps->TheFont.R = 128;
    mProps->TheFont.G = 128;
    mProps->TheFont.B = 128;
    mProps->TheFont.Scale = SmallTextScale;
    mProps->TheFont.JustX = JUST_CENTER;
    mProps->BigScale = HalfTextScale;
    mProps->NormalScale = HalfTextScale;

    mLockedProps = new TextMenuProperties;
    *mLockedProps = *mProps;
    mLockedProps->SelectedR = DimGoldRed;
    mLockedProps->NormalR = DimGrayLevel;
    mLockedProps->SelectedG = DimGoldGreen;
    mLockedProps->NormalG = DimGrayLevel;
    mLockedProps->SelectedB = DimGoldBlue;
    mLockedProps->NormalB = DimGrayLevel;

    for (Sint32 i = 0; i < MaxMenuItems; i++)
        mItem[i] = 0;

    char text[32];
    Sint32 count = 0;
    for (Sint32 cheat = 0; cheat < CheatCount; cheat++)
    {
        if (Career_CheatUnlocked(cheat))
        {
            switch (Career_CheatType(cheat))
            {
            case CHEAT_KIND_SKATER: mItem[count] = new TextMenuItem(cheat, Career_CheatName(cheat), *mProps); break;
            case CHEAT_KIND_SWITCH:
            {
                sprintf(text, "%s:", Career_CheatName(cheat));
                const char *options[3] = {text, GameText.pOn, GameText.pOff};
                mItem[count] = new SelectMenuItem(cheat, *mProps, options, 3, 1);
                break;
            }
            case CHEAT_KIND_AMOUNT:
            {
                // A mistake: the entry is only made below, so this goes through a null pointer.
                mItem[count]->InternalState = Career_GetCheat(cheat);
                Sint32 pounds = mItem[count]->InternalState * mItem[count]->InternalState * NormalPounds / FullBuildSquared;
                sprintf(text, "%s: %d %s", Career_CheatName(cheat), pounds, GameText.pLbs);
                mItem[count] = new TextMenuItem(cheat, text, *mProps);
                break;
            }
            }
            mMenu->addItem(mItem[count]);
            count++;
        }
        else
        {
            mItem[count] = new TextMenuItem(cheat, "???", *mLockedProps);
            mItem[count]->Selectable = false;
            mMenu->addItem(mItem[count]);
            count++;
        }
    }
    mItem[count] = new TextMenuItem(CHEATS_BACK, GameText.pGapsBack, *mProps);
    mMenu->addItem(mItem[count]);
    mMenu->setArrows(pLeftArrow, pRightArrow, 5);
    mMenu->activate();
    mMenu->resetMenu();

    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        bool finished = false;
        if (Stats[i].Flags & SKATER_CUSTOM)
        {
            mPortrait[i] = new Sprite2("s2face0.bmp", 64, 64, 0);
            for (Sint32 slot = 0; slot < CustomSkaterCount; slot++)
            {
                if (Career_GameCleared(GetCustomSkaterIndex(slot))) finished = true;
            }
        }
        else if (!Stats[i].Available)
        {
            mPortrait[i] = new Sprite2("s2face14.bmp", 64, 64, 0);
        }
        else
        {
            mPortrait[i] = new Sprite2(Stats[i].PortraitName, 64, 64, 0);
            finished = Career_GameCleared(i);
        }
        mPortrait[i]->removeFromMemory();
        if (!finished) mPortrait[i]->GrayClut();
        mPortrait[i]->Scale = 3 * ONE / 4;
    }
}

/** Free the menu with its entries and the pictures. */
CheatsWindow::~CheatsWindow()
{
    delete mMenu;
    for (Sint32 i = 0; i < MaxMenuItems; i++)
        delete mItem[i];
    delete mProps;
    delete mLockedProps;
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
        delete mPortrait[i];
}

/** Move what the window holds while it is shown. */
void CheatsWindow::update()
{
    if (!mHide) ScreenElementList::update();
}

/**
 * Move and draw the menu, and the pictures of the skaters in two rows, with one
 * picture for all built skaters. Left and right change the weight cheat by ten
 * percent; the big head and the kid cannot both be on.
 */
void CheatsWindow::draw(Sint32 x, Sint32 y)
{
    char text[32];

    if (mHide) return;

    if (Pad[0].Up.Triggered || Pad[1].Up.Triggered || Pad[0].Down.Triggered || Pad[1].Down.Triggered) SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);

    if (Pad[0].Left.Triggered || Pad[1].Left.Triggered || Pad[0].Right.Triggered || Pad[1].Right.Triggered)
    {
        SFX_PlayX(SND_CHANGELETTER, NormalSoundVolume, 0);
        Sint32 step = Pad[0].Left.Triggered || Pad[1].Left.Triggered ? -BuildStep : BuildStep;
        if (mMenu->getHighlighted() == CHEAT_WEIGHT)
        {
            for (Sint32 i = 0; i < MaxMenuItems; i++)
            {
                if (mItem[i] && mItem[i]->ID == mMenu->getHighlighted())
                {
                    mItem[i]->InternalState += step;
                    if (mItem[i]->InternalState < MinimumBuild) mItem[i]->InternalState = MinimumBuild;
                    if (mItem[i]->InternalState > MaximumBuild) mItem[i]->InternalState = MaximumBuild;
                    Sint32 pounds = mItem[i]->InternalState * mItem[i]->InternalState * NormalPounds / FullBuildSquared;
                    sprintf(text, "%s: %d %s", GameText.pWeightCheat, pounds, GameText.pLbs);
                    ((TextMenuItem *)mItem[i])->setText(text);
                }
            }
        }
        if (mMenu->getHighlighted() == CHEAT_BIG_HEAD || mMenu->getHighlighted() == CHEAT_KID)
        {
            Sint32 cheat = mMenu->getHighlighted();
            Sint32 other = mMenu->getHighlighted() == CHEAT_BIG_HEAD ? CHEAT_KID : CHEAT_BIG_HEAD;
            Sint32 otherItem = -1;
            for (Sint32 i = 0; i < MaxMenuItems; i++)
            {
                if (mItem[i] && mItem[i]->ID == other) otherItem = i;
            }
            // The entry is still off, but this press is about to switch it on.
            for (Sint32 i = 0; i < MaxMenuItems; i++)
            {
                if (mItem[i] && mItem[i]->ID == cheat && mItem[i]->InternalState == SelectMenuItem::ChoiceOff) mItem[otherItem]->InternalState = SelectMenuItem::ChoiceOff;
            }
        }
    }

    if (mMenu)
    {
        mMenu->activate();
        mMenu->draw();
        Sint32 press = Menu_GetPress(0, false, CheatRepeatFrames);
        if (press == PressNone) press = Menu_GetPress(1, false, CheatRepeatFrames);
        mMenu->processPress(press);
        mMenu->update();
    }
    ScreenElementList::draw(x, y);

    Sint32 place = 0;
    for (Sint32 i = 0; i < SkaterStatsCount; i++)
    {
        if (!(Stats[i].Flags & SKATER_CUSTOM) || i == GetCustomSkaterIndex(0))
        {
            if (i < PortraitsInRow)
            {
                mPortrait[i]->draw(64 + place * PortraitWidth, 128, 0);
                place++;
            }
            else
            {
                mPortrait[i]->draw(40 + (place - PortraitsInRow) * PortraitWidth, 165, 0);
                place++;
            }
        }
    }
}

/** Leave the cheats with X on the last entry or with Triangle. */
Sint32 CheatsWindow::handlePress()
{
    if (Pad[0].X.Triggered || Pad[1].X.Triggered)
    {
        Pad[0].X.Triggered = 0;
        Pad[1].X.Triggered = 0;
        if (mMenu->getHighlighted() == CHEATS_BACK)
        {
            SFX_PlayX(SND_SELECT1, NormalSoundVolume, 0);
            return OPTIONS_DONE;
        }
        SFX_PlayX(SND_NOSELECT1, NormalSoundVolume, 0);
        return OPTIONS_WAITING;
    }
    if (Pad[0].Triangle.Triggered || Pad[1].Triangle.Triggered)
    {
        SFX_PlayX(SND_GOBACK2, NormalSoundVolume, 0);
        Pad[0].Triangle.Triggered = 0;
        Pad[1].Triangle.Triggered = 0;
        return OPTIONS_CANCELED;
    }
    return OPTIONS_WAITING;
}

/** Make the entries show what the cheats are set to. */
void CheatsWindow::GetSettings()
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mItem[i] && mItem[i]->ID != CHEATS_BACK)
        {
            if (mItem[i]->ID == CHEAT_WEIGHT)
                mItem[i]->InternalState = Career_GetCheat(CHEAT_WEIGHT);
            else
                mItem[i]->InternalState = Career_GetCheat(mItem[i]->ID) ? SelectMenuItem::ChoiceOn : SelectMenuItem::ChoiceOff;
        }
    }
}

/** Set the cheats to what the entries show. */
void CheatsWindow::CommitChanges()
{
    for (Sint32 i = 0; i < MaxMenuItems; i++)
    {
        if (mItem[i] && mItem[i]->ID != CHEATS_BACK)
        {
            if (mItem[i]->ID == CHEAT_WEIGHT)
            {
                Career_SetCheat(CHEAT_WEIGHT, mItem[i]->InternalState, 0);
            }
            else
            {
                switch (mItem[i]->InternalState)
                {
                case SelectMenuItem::ChoiceOn: Career_SetCheat(mItem[i]->ID, 1, 0); break;
                case SelectMenuItem::ChoiceOff: Career_SetCheat(mItem[i]->ID, 0, 0); break;
                }
            }
        }
    }
}

/** Test whether left and right change the highlighted cheat. */
bool CheatsWindow::ShowsChangePrompt()
{
    if (mMenu->getHighlighted() == CHEATS_BACK) return false;
    return Career_CheatType(mMenu->getHighlighted()) != CHEAT_KIND_SKATER;
}

/** Test whether X takes the highlighted entry. */
bool CheatsWindow::ShowsAcceptPrompt()
{
    return mMenu->getHighlighted() == CHEATS_BACK;
}
