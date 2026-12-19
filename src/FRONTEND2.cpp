// FRONTEND2.cpp -- The shell's screen loop, level launching and front-end music loop.
// Object: FRONTEND2.CPP, text 0x80087600-0x80087A08

#include "globals.h"
#include "PAD.h"
#include "RFRONT.h"
#include "MAIN.h"
#include "DEMOTIMER.h"
#include "HIRESMODE.h"
#include "SFX.h"
#include "CAREER.h"
#include "HIRES.h"
#include "INIT.h"
#include "LEVELEDITOR.h"
#include "FRONT.h"
#include "SPOOLER.h"
#include "LEVELGENERATOR.h"
#include "PREAPI.h"
#include "DB.h"
#include "FRONTSCREENS.h"
#include "CREATE.h"
#include "GENERATELEVEL.h"
#include "FRONTEND2.h"

struct CBody;
struct CCamera;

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
int FrontEnd2_MusicLoopVoice = 0;
/** Front-end screen currently selected by the shell loop. */
EWhichScreen WhichScreen;
/** Front-end screen to return to after the active selection flow. */
EWhichScreen LastScreen;
/** Game mode selected by the front-end flow. */
int FrontEnd2_GameMode;
/** Level selected by the active front-end flow. */
int FrontEnd2_SelectedLevel;
/** Whether the active front-end path is selecting a second player. */
bool FrontEnd2_TwoPlayer;
/** Current volume of the looping front-end music track. */
int FrontEnd2_MusicLoopCurrentVol;
/** Requested volume of the looping front-end music track. */
int FrontEnd2_MusicLoopDesiredVol;

// Prototypes
void LaunchTheDamnGame(int selected_level, int mode);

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
 *
 * Address:   0x80087600
 * FrontEnd2_Main(void)
 */
void FrontEnd2_Main(void) {
    WhichScreen = MAIN_MENU;
    FrontEnd2_GameMode = 2;
    FrontEnd2_SelectedLevel = 0;
    FrontEnd2_TwoPlayer = false;
    GenerateLevel = 0;

    SFX_Init("shell.vab");
    FrontEnd2_MusicLoopCurrentVol = 0;
    FrontEnd2_MusicLoopDesiredVol = 0x4000;
    FrontEnd2_MusicLoopVoice = SFX_PlayX(157, FrontEnd2_MusicLoopCurrentVol, 0);
    PRE_Init();
    Spooler::Init();
    Create_InitSystem();

    for (;;) {
        int choice;

        switch (WhichScreen) {
        case MAIN_MENU:
            LastScreen = MAIN_MENU;
            choice = MainMenu_Main();
            switch (choice) {
            case 0x20:
                FrontEnd2_GameMode = 2;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = SKATER_SELECT;
                break;
            case 0x21:
                FrontEnd2_GameMode = 1;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = SKATER_SELECT;
                break;
            case 0x22:
                FrontEnd2_TwoPlayer = false;
                WhichScreen = LEVEL_EDITOR;
                break;
            case 0x23:
                WhichScreen = CREATA_SKATA;
                break;
            case 0x26:
                WhichScreen = LEVEL_SELECT;
                break;
            case 0x27:
                FrontEnd2_TwoPlayer = true;
                WhichScreen = MULTI_SELECT;
                break;
            case 0x28:
                FrontEnd2_GameMode = 3;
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
            FrontEnd2_MusicLoopDesiredVol = 0x4000;
            if (FrontEnd2_MusicLoopVoice != 0) {
                SFX_Stop(FrontEnd2_MusicLoopVoice);
            }
            FrontEnd2_MusicLoopVoice = SFX_PlayX(157, FrontEnd2_MusicLoopCurrentVol, 0);
            if (GenerateLevel != 0) {
                FrontEnd2_GameMode = 3;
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
                if (FrontEnd2_GameMode == 10) {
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
 * Address:   0x800878CC
 * LaunchTheDamnGame(int, int)
 *
 * @param selected_level  Level to load and launch.
 * @param mode  Game mode assigned to the new session; modes 1 to 3 are
 *              single-player and every other mode sets two players.
 */
void LaunchTheDamnGame(int selected_level, int mode) {
    PRE_Cleanup();
    Spooler::Cleanup();

    char *pad = (char *)Pad;
    pad[1] = 0;
    pad[365] = 0;
    pad[0] = 0;
    pad[364] = 0;

    Front_ClearGVideoRestartData();
    ClearSoftReset();
    Career_Init();

    DemoTimer = 1000;
    GGame = mode;
    int players = 2;
    if ((unsigned int)(mode - 1) < 3)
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

    unsigned int voice = FrontEnd2_MusicLoopVoice;
    FrontEnd2_MusicLoopCurrentVol = 0;
    FrontEnd2_MusicLoopDesiredVol = 0x4000;
    if (voice != 0)
        SFX_Stop(voice);

    FrontEnd2_MusicLoopVoice = SFX_PlayX(157, FrontEnd2_MusicLoopCurrentVol, 0);
}

/**
 * Gradually moves the music-loop volume toward its requested level, stopping
 * the voice after a completed fade-out.
 *
 * Address:   0x80087A08
 * FrontEnd2_UpdateMusicLoop(void)
 */
void FrontEnd2_UpdateMusicLoop(void) {
    int voice = FrontEnd2_MusicLoopVoice;
    if (voice == 0) return;
    int cur = FrontEnd2_MusicLoopCurrentVol;
    int des = FrontEnd2_MusicLoopDesiredVol;
    if (cur == des) {
        if (des != 0) return;
        SFX_Stop(voice);
        FrontEnd2_MusicLoopVoice = 0;
        return;
    }
    if (cur < des) {
        int new_cur = cur + 136;
        FrontEnd2_MusicLoopCurrentVol = new_cur;
        if (des < new_cur) {
            FrontEnd2_MusicLoopCurrentVol = des;
        }
    } else if (des < cur) {
        int new_cur = cur - 136;
        FrontEnd2_MusicLoopCurrentVol = new_cur;
        if (new_cur < des) {
            FrontEnd2_MusicLoopCurrentVol = des;
        }
    } else {
        return;
    }
    int vol = FrontEnd2_MusicLoopCurrentVol;
    SFX_ModifyVol(voice, vol, vol);
}
