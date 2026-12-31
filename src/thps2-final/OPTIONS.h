// The options screen, a code module of its own.
#ifndef OPTIONS_INC_H
#define OPTIONS_INC_H

#include "TYPES.h"
#include "IMAGE.h"
#include "MENU.h"
#include "PROMPTSCREENELEMENT.h"
#include "SCREENTOOLS.h"
#include "SLIGHT.h"
#include "SVIEWPORT.h"
#include "M3DSCREENELEMENT.h"
#include "MENUITEMS.h"

struct reloc_mod;
struct CheatsWindow;
struct CinematicsWindow;
struct GapChecklistWindow;
struct HighScoreWindow;
struct LoadCareerWindow;
struct LoadReplayWindow;
struct PlayerControlsWindow;
struct SoundLevelsWindow;

/** Entries of the options menus. */
enum EOptionsItem {
    /** The heading of a menu, which cannot be chosen. */
    OPTIONS_TITLE = 0,
    OPTIONS_PLAYER1_CONTROLS = 1,
    OPTIONS_PLAYER2_CONTROLS = 2,
    OPTIONS_SOUNDLEVELS = 3,
    OPTIONS_MOVIES = 4,
    OPTIONS_MEMORYCARD = 5,
    OPTIONS_TRICKTIPS = 6,
    OPTIONS_SCORE_DISPLAY = 7,
    OPTIONS_CINEMATICS = 8,
    OPTIONS_GAMECREDITS = 9,
    OPTIONS_MUSICCREDITS = 10,
    OPTIONS_BMXDEMO = 11,
    OPTIONS_HIGHSCORES = 12,
    OPTIONS_GAPLIST = 13,
    OPTIONS_LOAD_DATA = 14,
    OPTIONS_SAVE_DATA = 15,
    OPTIONS_LOAD_REPLAY = 16,
    OPTIONS_CHEATS = 17,
    OPTIONS_DISPLAY = 18,
    OPTIONS_BACK = 19
};

/** What the options screen shows: one of its menus or one of its windows. */
enum EOptionsState {
    OPTIONSTATE_MAIN = 20,
    OPTIONSTATE_CHEATS = 21,
    OPTIONSTATE_DISPLAY = 22,
    OPTIONSTATE_MOVIES = 23,
    OPTIONSTATE_GAPCHECKLIST = 24,
    OPTIONSTATE_HIGHSCORES = 25,
    OPTIONSTATE_CINEMATICS = 26,
    OPTIONSTATE_SOUND = 27,
    OPTIONSTATE_MEMORY_CARD = 28,
    OPTIONSTATE_CAREER = 29,
    OPTIONSTATE_REPLAY = 30,
    OPTIONSTATE_CONTROLS = 31
};

/** What a press did in the options screen or in one of its windows. */
enum EOptionsResult { OPTIONS_WAITING = 0, OPTIONS_DONE = 1, OPTIONS_CANCELED = 2 };

/** Which of the button prompts are shown. */
enum EOptionsPrompt { OPTIONS_PROMPT_SELECT = 1, OPTIONS_PROMPT_CHANGE = 2, OPTIONS_PROMPT_ACCEPT = 4, OPTIONS_PROMPT_BACK = 8 };

/** The options: four menus, and the windows that are opened from them. */
struct OptionsScreen : ScreenElementList
{
    /** Load the pictures and make the menus. */
    OptionsScreen();
    /** Throw the menus and pictures away. */
    ~OptionsScreen();
    /** Show some of the button prompts, or hide them all. */
    void ShowPrompts(bool show, Uint32 prompts);
    /** Make the switches show the settings in use. */
    void GetSettings();
    /** Put the switches into the settings in use and into the career. */
    void CommitChanges();
    /** Draw the prompts, the cheats and the models, and the backgrounds behind them. */
    void draw(Sint32 x, Sint32 y);
    /** Change to the menu or window chosen last, and move and draw the one that is shown. */
    void update();
    /** Handle the buttons in the menu or window that is shown. */
    Sint32 handlePress();
    /** The same for the main menu. */
    Sint32 handle_main_press();
    /** The same for the display options. */
    Sint32 handle_display_press();
    /** The same for the movie menu. */
    Sint32 handle_movie_press();
    /** The same for the cheats. */
    Sint32 handle_cheats_press();
    /** The same for the gap checklist. */
    Sint32 handle_gap_press();
    /** The same for the high scores. */
    Sint32 handle_highscore_press();
    /** The same for the list of movies. */
    Sint32 handle_cinematics_press();
    /** The same for the sound levels. */
    Sint32 handle_sound_press();
    /** The same for the memory card menu. */
    Sint32 handle_load_press();
    /** The same while a replay is loaded. */
    Sint32 handle_load_replay_press();
    /** The same while a career is loaded or saved. */
    Sint32 handle_load_career_press();
    /** The same for the controls of a player. */
    Sint32 handle_controller_press();

    enum { PromptCount = 4 };

    Sprite2 *mpBackground;
    /** Second background, behind the level movies. */
    Sprite2 *mpVideoBackground;
    Font mFont1;
    Font mFont2;
    VerticalMenu2 *mpMainMenu;
    VerticalMenu2 *mpDisplayMenu;
    VerticalMenu2 *mpMovieMenu;
    VerticalMenu2 *mpCardMenu;
    TextMenuProperties *mpProps;
    TextMenuProperties *mpTitleProps;
    VMenuItem *mpMainMenuItem[MaxMenuItems];
    VMenuItem *mpDisplayMenuItem[MaxMenuItems];
    VMenuItem *mpMovieMenuItem[MaxMenuItems];
    VMenuItem *mpCardMenuItem[MaxMenuItems];
    Sprite2 *mpLeftArrow;
    Sprite2 *mpRightArrow;
    Sint32 mState;
    Sint32 mDesiredState;
    VMenuItem *mpTrickTipsItem;
    VMenuItem *mpScoreDisplayItem;
    GapChecklistWindow *mpGapChecklist;
    HighScoreWindow *mpHighScoreWindow;
    CinematicsWindow *mpCinematicWindow;
    SoundLevelsWindow *mpSoundLevelsWindow;
    LoadCareerWindow *mpLoadCareerWindow;
    LoadReplayWindow *mpLoadReplayWindow;
    PlayerControlsWindow *mpControlsWindow;
    /** Turning models behind some of the windows. */
    M3dScreenElement *mpCardModel;
    M3dScreenElement *mpBoomBoxModel;
    M3dScreenElement *mpControllerModel;
    CheatsWindow *mpCheatsWindow;
    PromptScreenElement *mpPrompt[PromptCount];
    SViewport mViewport;
    SLight mLight;
};

/** Tell the main program what this code module offers. */
void Options_InitModule(reloc_mod *pModule);

/** Run the options screen for the main program, which gets its result. */
void Options_DoMainMenu(const Uint32 *p_in, Uint32 *p_out);

/** Show the options screen; MENU_BACK when the player went back, otherwise 0. */
Sint32 Options_Main(void);

#endif // OPTIONS_INC_H
