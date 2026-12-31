// FRONTEND2.cpp -- The loop through the menu screens, starting levels from them, the
// menu music, and starting the game over.

#include "TYPES.h"
#include "globals.h"
#include <STDDEF.H>
#include <STDIO.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include "PAD.h"
#include "RFRONT.h"
#include "MAIN.h"
#include "DEMOTIMER.h"
#include "DEMONAME.h"
#include "SFX.h"
#include "SOUNDLEVELS.h"
#include "CAREER.h"
#include "COMPETITION.h"
#include "SKATERVAB.h"
#include "INIT.h"
#include "STARTSCREEN.h"
#include "SVIEWPORT.h"
#include "SPOOLER.h"
#include "SPOOL.h"
#include "EDITORGLOBAL.h"
#include "PREAPI.h"
#include "PRE.h"
#include "PREMGR.h"
#include "DBAPI.h"
#include "UTILS.h"
#include "RELOC.h"
#include "REDBOOK.h"
#include "TRIG.h"
#include "STATS.h"
#include "STATSTABLE.h"
#include "LOCALTXT.h"
#include "FRONTFLOWSTATE.h"
#include "FRONTSTATUS.h"
#include "MEM.h"
#include "MEMCARD.h"
#include "MENU.h"
#include "DIALOGBOX.h"
#include "IMAGE.h"
#include "SCREENTOOLS.h"
#include "SCHARACTERPROGRESS.h"
#include "GAMEFMV.h"
#include "CUSTOMSKATER.h"
#include "LOADINGSCREEN.h"
#include "FRONTSCREENS.h"
#include "CREATE.h"
#include "CHARACTEREDITOR.h"
#include "CREATETEXTURESETDATABASE.h"
#include "EQUIPSEL.h"
#include "FRONTEND2STATE.h"
#include "FRONTEND2.h"
#include "HIRES.h"
#include "LEVELEDITOR.h"
#include "FRONT.h"
#include "LEVELGENERATOR.h"
#include "PLAYERSELECT.h"
#include "CRESEL.h"
#include "CARSEL.h"
#include "STATSEDITOR.h"

/** Polygon buffer sizes: for the menus, and for the park editor. */
enum { FRONTEND_POLYBUFFER = 40000, EDITOR_POLYBUFFER = 110000 };

Sint32 GPlayerSelectStartsWithConfigMenu = 0;

/** Whether the skater editor is opened at once, without its menu. Nothing sets it. */
Sint32 FrontEnd2_CreateMode = 0;

/** Voice of the menu music, or 0 while it does not play. */
Sint32 FrontEnd2_MusicLoopVoice = 0;

EWhichScreen WhichScreen;
EWhichScreen LastScreen;
Sint32 FrontEnd2_GameMode;
Sint32 FrontEnd2_SelectedLevel;
bool FrontEnd2_TwoPlayer;
Sint32 FrontEnd2_MusicLoopCurrentVol;
Sint32 FrontEnd2_MusicLoopDesiredVol;
Sint32 FrontEnd2_LastSkater[2];

static void LaunchTheDamnGame(Sint32 selected_level, Sint32 mode);

/** Change of the shell music's volume in each call. */
static const Sint32 MusicLoopFadeStep = 136;

/** Number of levels that the automatic test goes through. */
enum { AutoTestLevelCount = NUMLEVELS };

/**
 * Runs the menus forever: goes from screen to screen and starts the chosen
 * level. While the automatic test is on, it starts one level after the other
 * instead, first for one player and then for two.
 */
void FrontEnd2_Main(void)
{
    WhichScreen = MAIN_MENU;
    FrontEnd2_GameMode = GAME_PRACTICE;
    FrontEnd2_SelectedLevel = 0;
    FrontEnd2_TwoPlayer = false;
    GEditedPark = 0;

    Db_Reset();
    SFX_Init("shell.vab");
    Db_AllocateBuffers(FRONTEND_POLYBUFFER, 1);
    FrontEnd2_MusicLoopCurrentVol = 0;
    FrontEnd2_MusicLoopDesiredVol = SfxUnityGain;
    FrontEnd2_MusicLoopVoice = SFX_PlayX(SND_MUSICLOOP1, FrontEnd2_MusicLoopCurrentVol, 0);
    PRE_Init();
    Spooler::Init();
    Create_InitSystem();

    while (true)
    {
        if (GAutoTest)
        {
            WhichScreen = PLAY_GAME;
            FrontEnd2_SelectedLevel++;
            if (FrontEnd2_SelectedLevel == AutoTestLevelCount)
            {
                FrontEnd2_SelectedLevel = 0;
                FrontEnd2_TwoPlayer = !FrontEnd2_TwoPlayer;
            }
            if (FrontEnd2_TwoPlayer)
                FrontEnd2_GameMode = GAME_GRAFFITI;
            else
                FrontEnd2_GameMode = GAME_CAREER;
        }

        switch (WhichScreen)
        {
        case MAIN_MENU:
        {
            Uint32 choice;
            MultiPlayerListCount = 0;
            PlayerSelect_ClearState();
            Competition_InMultiplayerContest = false;
            EditorGlobal_FreeMapMemory();
            LastScreen = MAIN_MENU;
            Reloc_Load("mainmenu", BIGHEAP);
            Reloc_Call("mainmenu", 0, 0, &choice);
            Reloc_Unload("mainmenu");
            switch (choice)
            {
            case MENU_PRACTICE_MODE:
                FrontEnd2_GameMode = GAME_PRACTICE;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = SKATER_SELECT;
                break;
            case MENU_CAREER_MODE:
                FrontEnd2_GameMode = GAME_CAREER;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = CAREER_SELECT;
                break;
            case MENU_LEVEL_EDITOR:
                FrontEnd2_TwoPlayer = false;
                WhichScreen = LEVEL_EDITOR;
                break;
            case MENU_CREATA_SKATA:
                if (FrontEnd2_CreateMode)
                    WhichScreen = CREATA_SKATA;
                else
                    WhichScreen = CREATE_SELECT;
                break;
            case MENU_LEVEL_SELECT: WhichScreen = LEVEL_SELECT; break;
            case MENU_EQUIPMENT_SELECT: WhichScreen = EQUIPMENT_SELECT; break;
            case MENU_MULTI_SELECT:
                FrontEnd2_TwoPlayer = true;
                WhichScreen = MULTI_SELECT;
                break;
            case MENU_SINGLE_SESSION:
                FrontEnd2_GameMode = GAME_SINGLE;
                FrontEnd2_TwoPlayer = false;
                WhichScreen = SKATER_SELECT;
                break;
            case MENU_DEMO_MODE:
                printf("Loading demo...\n");
                MMU_LoadVideoHeaderFromDisk(DemoName);
                DemoTimer = 1;
                WhichScreen = PLAY_GAME;
                FrontEnd2_TwoPlayer = GVideoRestart.NumSkaters == 2;
                FrontEnd2_LastSkater[0] = SelectedSkater;
                FrontEnd2_LastSkater[1] = SelectedSkater2;
                SelectedSkater = GVideoRestart.Skater;
                SelectedSkater2 = GVideoRestart.Skater2;
                FrontEnd2_SelectedLevel = GVideoRestart.Level;
                FrontEnd2_GameMode = GVideoRestart.GGame;
                break;
            }
            break;
        }

        case CAREER_SELECT:
            if (CareerSelect_Main() != MENU_BACK)
                WhichScreen = SKATER_SELECT;
            else
                WhichScreen = MAIN_MENU;
            break;

        case SKATER_SELECT:
            LastScreen = SKATER_SELECT;
            WhichScreen = LEVEL_SELECT;
            if (PlayerSelect_Main(FrontEnd2_GameMode) == MENU_BACK)
            {
                if (FrontEnd2_GameMode == GAME_CONTEST)
                    WhichScreen = CONTEST_DIFFICULTY_MENU;
                else if (FrontEnd2_TwoPlayer)
                    WhichScreen = MULTI_SELECT;
                else
                    WhichScreen = MAIN_MENU;
            }
            break;

        case LEVEL_SELECT:
        {
            Sint32 choice = LevelSelect2_Main();
            if (choice != MENU_BACK)
            {
                WhichScreen = PLAY_GAME;
                FrontEnd2_SelectedLevel = choice;
                if (Competition_InCompetition()) Competition_Init();
            }
            else
            {
                WhichScreen = LastScreen;
            }
            break;
        }

        case EQUIPMENT_SELECT:
            EquipSel_Main(FrontEnd2_GameMode, GActivePlayer);
            WhichScreen = LastScreen;
            break;

        case CREATE_SELECT:
            if (CustomSkaterSelect_Main() != MENU_BACK)
                WhichScreen = CREATA_SKATA;
            else
                WhichScreen = MAIN_MENU;
            break;

        case CREATA_SKATA:
        {
            Sint32 choice;
            if (FrontEnd2_CreateMode)
                choice = CharacterEditor_Main(CharacterEditor::CREATE_EDITAPPEARANCE, 0);
            else
                choice = CharacterEditor_Main(CharacterEditor::CREATE_EDITPERSONALINFO, 0);

            if (choice == MENU_BACK)
            {
                WhichScreen = CREATE_SELECT;
            }
            else if (FrontEnd2_CreateMode)
            {
                WhichScreen = PLAY_GAME;
                FrontEnd2_SelectedLevel = LEVEL_SCHOOL;
            }
            else
            {
                WhichScreen = MAIN_MENU;
            }
            break;
        }

        case EDIT_SKATER:
            CharacterEditor_Main(CharacterEditor::CREATE_EDITAPPEARANCE, 1);
            WhichScreen = LastScreen;
            break;

        case STATS_EDITOR:
            StatsEditor_Main();
            WhichScreen = LastScreen;
            break;

        case LEVEL_EDITOR:
            FrontEnd2_MusicLoopDesiredVol = 0;
            Db_Reset();
            EditorGlobal_ReserveMapMemory();
            Db_Init(EDITOR_POLYBUFFER, 1);
            EditorGlobal_LoadModule();
            EditorGlobal_CallModuleFunction(ED_LAUNCH_EDITOR);
            EditorGlobal_UnloadModule();
            Db_Reset();
            Db_Init(FRONTEND_POLYBUFFER, 1);
            FrontEnd2_MusicLoopDesiredVol = SfxUnityGain;
            if (FrontEnd2_MusicLoopVoice != 0) SFX_Stop(FrontEnd2_MusicLoopVoice);
            FrontEnd2_MusicLoopVoice = SFX_PlayX(SND_MUSICLOOP1, FrontEnd2_MusicLoopCurrentVol, 0);
            if (GEditedPark)
            {
                if (FrontEnd2_TwoPlayer)
                    FrontEnd2_GameMode = GAME_GRAFFITI;
                else
                    FrontEnd2_GameMode = GAME_PRACTICE;
                FrontEnd2_SelectedLevel = 0;
                WhichScreen = PLAY_GAME;
            }
            else
            {
                WhichScreen = MAIN_MENU;
            }
            break;

        case PLAY_GAME:
            FrontEnd2_MusicLoopDesiredVol = 0;
            StartScreen = 0;
            LaunchTheDamnGame(FrontEnd2_SelectedLevel, FrontEnd2_GameMode);
            if (DemoTimer)
            {
                DemoTimer = 0;
                SelectedSkater = FrontEnd2_LastSkater[0];
                SelectedSkater2 = FrontEnd2_LastSkater[1];
            }
            if (GEditedPark)
            {
                WhichScreen = LEVEL_EDITOR;
            }
            else
            {
                printf("StartScreen = %d\n", StartScreen);
                if (StartScreen == START_LEVEL)
                {
                    WhichScreen = LEVEL_SELECT;
                }
                else if (StartScreen == START_EQUIPMENT)
                {
                    WhichScreen = SKATER_SELECT;
                    GPlayerSelectStartsWithConfigMenu = 1;
                }
                else if (StartScreen == START_GOALS)
                {
                    WhichScreen = PLAY_GAME;
                }
                else
                {
                    WhichScreen = MAIN_MENU;
                }
            }
            break;

        case CONTEST_MENU:
        case CONTEST_NUMPLAYER_MENU:
        case CONTEST_DIFFICULTY_MENU:
        {
            Competition_InMultiplayerContest = false;
            Sint32 choice = Competition_ContestMenu();
            WhichScreen = MULTI_SELECT;
            if (choice != MENU_BACK)
            {
                Competition_InMultiplayerContest = true;
                FrontEnd2_GameMode = GAME_CONTEST;
                WhichScreen = SKATER_SELECT;
            }
            break;
        }

        case MULTI_SELECT:
            MultiPlayerListCount = 0;
            LastScreen = MULTI_SELECT;
            if (MultiSelect_Main(&FrontEnd2_GameMode) != MENU_BACK)
            {
                if (FrontEnd2_GameMode == GAME_CONTEST)
                    WhichScreen = CONTEST_MENU;
                else
                    WhichScreen = SKATER_SELECT;
            }
            else
            {
                WhichScreen = MAIN_MENU;
            }
            break;
        }
    }
}

/**
 * Leaves the menus, plays a level, and gets the menus ready again.
 *
 * @param selected_level  Level to play.
 * @param mode            Game mode to play it in; the first three modes and the
 *                        contest have one player on the screen.
 */
static void LaunchTheDamnGame(Sint32 selected_level, Sint32 mode)
{
    PRE_Cleanup();
    Spooler::Cleanup();

    Pad[0].Triangle.Triggered = 0;
    Pad[1].Triangle.Triggered = 0;
    Pad[0].Triangle.Pressed = 0;
    Pad[1].Triangle.Pressed = 0;

    Front_ClearGVideoRestartData();

    StatsMode = 0;
    GGame = mode;
    GNumberOfPlayers = ((GGame >= GAME_CAREER && GGame <= GAME_SINGLE) || GGame == GAME_CONTEST) ? 1 : 2;

    kickIt(selected_level, SelectedSkater);

    if (GEditedPark) ClearRegion(GenerateRegion, 0, 0);

    Init_Restart(PACK512x240, SMALL_HEAP_SIZE);
    Db_Reset();
    PRE_Init();
    Spooler::Init();
    SFX_Init("shell.vab");
    if (GEditedPark)
        Db_Init(EDITOR_POLYBUFFER, 1);
    else
        Db_Init(FRONTEND_POLYBUFFER, 1);

    FrontEnd2_MusicLoopCurrentVol = 0;
    FrontEnd2_MusicLoopDesiredVol = SfxUnityGain;
    if (FrontEnd2_MusicLoopVoice != 0) SFX_Stop(FrontEnd2_MusicLoopVoice);

    FrontEnd2_MusicLoopVoice = SFX_PlayX(SND_MUSICLOOP1, FrontEnd2_MusicLoopCurrentVol, 0);
}

/**
 * Fade the shell music one step at a time. Reaching zero sends a final
 * silent volume update. The next tick stops the voice if the target is
 * still zero. A steady nonzero volume needs no update.
 */
void FrontEnd2_UpdateMusicLoop(void)
{
    if (!FrontEnd2_MusicLoopVoice) return;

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
        FrontEnd2_MusicLoopCurrentVol += MusicLoopFadeStep;
        if (FrontEnd2_MusicLoopCurrentVol > FrontEnd2_MusicLoopDesiredVol) FrontEnd2_MusicLoopCurrentVol = FrontEnd2_MusicLoopDesiredVol;

        SFX_ModifyVol(FrontEnd2_MusicLoopVoice, FrontEnd2_MusicLoopCurrentVol, FrontEnd2_MusicLoopCurrentVol);
    }
    else if (FrontEnd2_MusicLoopCurrentVol > FrontEnd2_MusicLoopDesiredVol)
    {
        FrontEnd2_MusicLoopCurrentVol -= MusicLoopFadeStep;
        if (FrontEnd2_MusicLoopCurrentVol < FrontEnd2_MusicLoopDesiredVol) FrontEnd2_MusicLoopCurrentVol = FrontEnd2_MusicLoopDesiredVol;

        SFX_ModifyVol(FrontEnd2_MusicLoopVoice, FrontEnd2_MusicLoopCurrentVol, FrontEnd2_MusicLoopCurrentVol);
    }
}
