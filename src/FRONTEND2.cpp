// FRONTEND2.cpp -- The shell's screen loop, level launching and front-end music loop.

#include "TYPES.h"
#include "globals.h"
#include "PAD.h"
#include "RFRONT.h"
#include "MAIN.h"
#include "DEMOTIMER.h"
#include "HIRESMODE.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "CAREER.h"
#include "HIRES.h"
#include "INIT.h"
#include "LEVELEDITOR.h"
#include "FRONT.h"
#include "SPOOLER.h"
#include "LEVELGENERATOR.h"
#include "PREAPI.h"
#include "DBAPI.h"
#include "FRONTSCREENS.h"
#include "CREATE.h"
#include "FRONTEND2.h"

/** Sound bank entry and volume change per shell update. */
static const Sint32 ShellMusicLoop = 157;
static const Sint32 ShellFadeStep = 136;

/** Screens the shell loop moves between. */
enum EWhichScreen {
    MAIN_MENU,
    SKATER_SELECT,
    LEVEL_SELECT,
    CREATA_SKATA,
    LEVEL_EDITOR,
    PLAY_GAME,
    CONTEST_MENU,
    CONTEST_NUMPLAYER_MENU,
    CONTEST_DIFFICULTY_MENU,
    MULTI_SELECT
};

// Globals

/** Voice handle for the looping front-end music track. */
Sint32 FrontEnd2_MusicLoopVoice = 0;
/** Front-end screen currently selected by the shell loop. */
EWhichScreen WhichScreen;
/** Front-end screen to return to after the active selection flow. */
EWhichScreen LastScreen;
/** Game mode selected by the front-end flow. */
Sint32 FrontEnd2_GameMode;
/** Level selected by the active front-end flow. */
Sint32 FrontEnd2_SelectedLevel;
/** Whether the active front-end path is selecting a second player. */
bool FrontEnd2_TwoPlayer;
/** Current volume of the looping front-end music track. */
Sint32 FrontEnd2_MusicLoopCurrentVol;
/** Requested volume of the looping front-end music track. */
Sint32 FrontEnd2_MusicLoopDesiredVol;

// Prototypes
void LaunchTheDamnGame(Sint32 selected_level, Sint32 mode);

// Functions

/**
 * Runs the shell's screen loop forever, moving between the main menu, skater
 * select, level select, create-a-skater, the level editor and multiplayer
 * select, and launching the chosen level.
 *
 * Before the loop it resets the screen and game selections, loads the shell
 * sound bank, starts the music loop and sets up PRE data, the spooler and the
 * create-a-skater system.  The music loop's requested volume is dropped to
 * silence before the level editor runs or a level is launched; the loop is
 * restarted when the editor returns.  A level generated in the editor is
 * launched straight away, and the editor reopens when it ends.
 */
void FrontEnd2_Main(void) {
    WhichScreen = MAIN_MENU;
    FrontEnd2_GameMode = GAME_FREE_SKATE;
    FrontEnd2_SelectedLevel = 0;
    FrontEnd2_TwoPlayer = false;
    GenerateLevel = 0;

    SFX_Init("shell.vab");
    FrontEnd2_MusicLoopCurrentVol = 0;
    FrontEnd2_MusicLoopDesiredVol = SfxUnityGain;
    FrontEnd2_MusicLoopVoice = SFX_PlayX(ShellMusicLoop, FrontEnd2_MusicLoopCurrentVol, 0);
    PRE_Init();
    Spooler::Init();
    Create_InitSystem();

    for (;;) {
        Sint32 choice;

        switch (WhichScreen) {
        case MAIN_MENU:
            LastScreen = MAIN_MENU;
            choice = MainMenu_Main();
            switch (choice) {
            case MENU_FREE_SKATE:
                FrontEnd2_GameMode = GAME_FREE_SKATE;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = SKATER_SELECT;
                break;
            case MENU_CAREER:
                FrontEnd2_GameMode = GAME_CAREER;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = SKATER_SELECT;
                break;
            case MENU_PARK_EDITOR:
                FrontEnd2_TwoPlayer = false;
                WhichScreen = LEVEL_EDITOR;
                break;
            case MENU_CREATE_SKATER:
                WhichScreen = CREATA_SKATA;
                break;
            case MENU_LEVEL_SELECT:
                WhichScreen = LEVEL_SELECT;
                break;
            case MENU_MULTIPLAYER:
                FrontEnd2_TwoPlayer = true;
                WhichScreen = MULTI_SELECT;
                break;
            case MENU_SINGLE_SESSION:
                FrontEnd2_GameMode = GAME_SINGLE_SESSION;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = SKATER_SELECT;
                break;
            default:
                break;
            }
            break;

        case SKATER_SELECT:
            LastScreen = SKATER_SELECT;
            choice = PlayerSelect_Main(FrontEnd2_GameMode);
            if (choice != -1) {
                WhichScreen = LEVEL_SELECT;
            } else {
                if (FrontEnd2_TwoPlayer != 0) {
                    WhichScreen = MULTI_SELECT;
                } else {
                    WhichScreen = MAIN_MENU;
                }
            }
            break;

        case LEVEL_SELECT:
            choice = LevelSelect2_Main();
            if (choice != -1) {
                WhichScreen = PLAY_GAME;
                FrontEnd2_SelectedLevel = choice;
            } else {
                WhichScreen = LastScreen;
            }
            break;

        case CREATA_SKATA:
            Create_Main();
            WhichScreen = MAIN_MENU;
            break;

        case LEVEL_EDITOR:
            FrontEnd2_MusicLoopDesiredVol = 0;
            LevelEditor_Main();
            FrontEnd2_MusicLoopDesiredVol = SfxUnityGain;
            if (FrontEnd2_MusicLoopVoice != 0) {
                SFX_Stop(FrontEnd2_MusicLoopVoice);
            }
            FrontEnd2_MusicLoopVoice = SFX_PlayX(ShellMusicLoop, FrontEnd2_MusicLoopCurrentVol, 0);
            if (GenerateLevel != 0) {
                FrontEnd2_GameMode = GAME_SINGLE_SESSION;
                FrontEnd2_TwoPlayer = false;
                FrontEnd2_SelectedLevel = 0;
                WhichScreen = PLAY_GAME;
            } else {
                WhichScreen = MAIN_MENU;
            }
            break;

        case PLAY_GAME:
            FrontEnd2_MusicLoopDesiredVol = 0;
            LaunchTheDamnGame(FrontEnd2_SelectedLevel, FrontEnd2_GameMode);
            if (GenerateLevel != 0) {
                WhichScreen = LEVEL_EDITOR;
            } else {
                WhichScreen = MAIN_MENU;
            }
            break;

        case MULTI_SELECT:
            LastScreen = MULTI_SELECT;
            choice = MultiSelect_Main(&FrontEnd2_GameMode);
            if (choice == -1) {
                WhichScreen = MAIN_MENU;
            } else {
                if (FrontEnd2_GameMode == GAME_CONTEST) {
                    WhichScreen = CONTEST_MENU;
                } else {
                    WhichScreen = SKATER_SELECT;
                }
            }
            break;

        default:
            break;
        }
    }
}

/**
 * Leaves the front end, plays a level, and rebuilds the front end when the
 * game returns.
 *
 * The front end's PRE data and spooler are released, both pads' Triangle
 * state, the video restart data and the soft-reset state are cleared, the
 * career is reset, and the game mode and player count are set before kickIt
 * starts the level with the selected skater.  Afterwards any generated level is
 * unloaded, the display, PRE, spooler and shell sound bank are set up again,
 * and the music loop restarts from silence, fading up.
 *
 * @param selected_level  Level to load and launch.
 * @param mode  Game mode assigned to the new session; modes 1 to 3 are
 *              single-player and every other mode sets two players.
 */
void LaunchTheDamnGame(Sint32 selected_level, Sint32 mode) {
    PRE_Cleanup();
    Spooler::Cleanup();

    Pad[0].Triangle.Triggered = 0;
    Pad[1].Triangle.Triggered = 0;
    Pad[0].Triangle.Pressed = 0;
    Pad[1].Triangle.Pressed = 0;

    Front_ClearGVideoRestartData();
    ClearSoftReset();
    Career_Init();

    DemoTimer = 1000;
    GGame = mode;
    Sint32 players = 2;
    if (mode >= GAME_CAREER && mode <= GAME_SINGLE_SESSION)
        players = 1;
    GNumberOfPlayers = players;
    HiresMode = 0;

    LoadingScreen_SetCurrentLevel(selected_level, 1, 0);
    kickIt(selected_level, SelectedSkater);

    if (GenerateLevel != 0)
        LevelGenerator::UnloadOutPSX(false);

    Init_Restart(PACK512x240, 16);
    Db_Init();
    PRE_Init();
    Spooler::Init();
    SFX_Init("shell.vab");

    Uint32 voice = FrontEnd2_MusicLoopVoice;
    FrontEnd2_MusicLoopCurrentVol = 0;
    FrontEnd2_MusicLoopDesiredVol = SfxUnityGain;
    if (voice != 0)
        SFX_Stop(voice);

    FrontEnd2_MusicLoopVoice = SFX_PlayX(ShellMusicLoop, FrontEnd2_MusicLoopCurrentVol, 0);
}

/**
 * Fade the shell music one step at a time. Reaching zero sends a final
 * silent volume update. The next tick stops the voice if the target is
 * still zero. A steady nonzero volume needs no update.
 */
void FrontEnd2_UpdateMusicLoop(void)
{
    if (!FrontEnd2_MusicLoopVoice)
        return;

    if (FrontEnd2_MusicLoopCurrentVol == FrontEnd2_MusicLoopDesiredVol)
    {
        if (!FrontEnd2_MusicLoopDesiredVol)
        {
            SFX_Stop(FrontEnd2_MusicLoopVoice);
            FrontEnd2_MusicLoopVoice = 0;
        }
        return;
    }

    if (FrontEnd2_MusicLoopCurrentVol < FrontEnd2_MusicLoopDesiredVol)
    {
        FrontEnd2_MusicLoopCurrentVol += ShellFadeStep;
        if (FrontEnd2_MusicLoopCurrentVol > FrontEnd2_MusicLoopDesiredVol)
            FrontEnd2_MusicLoopCurrentVol = FrontEnd2_MusicLoopDesiredVol;

        SFX_ModifyVol(FrontEnd2_MusicLoopVoice,
                      FrontEnd2_MusicLoopCurrentVol,
                      FrontEnd2_MusicLoopCurrentVol);
    }
    else if (FrontEnd2_MusicLoopCurrentVol > FrontEnd2_MusicLoopDesiredVol)
    {
        FrontEnd2_MusicLoopCurrentVol -= ShellFadeStep;
        if (FrontEnd2_MusicLoopCurrentVol < FrontEnd2_MusicLoopDesiredVol)
            FrontEnd2_MusicLoopCurrentVol = FrontEnd2_MusicLoopDesiredVol;

        SFX_ModifyVol(FrontEnd2_MusicLoopVoice,
                      FrontEnd2_MusicLoopCurrentVol,
                      FrontEnd2_MusicLoopCurrentVol);
    }
}
