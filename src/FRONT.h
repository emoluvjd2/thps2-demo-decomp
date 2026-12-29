// The pause menu, the screens after a run and the loading of a level.
#ifndef FRONT_INC_H
#define FRONT_INC_H

#include "TYPES.h"

struct SLevel;
struct SPreferences;
struct SSaveGame;

/** Whether gameplay is currently paused by the front end. */
extern Sint32 GamePaused;

/** Memory-card payload selected by the front end. */
enum ELoadAction
{
    LOAD_VIDEO = 0,
    LOAD_VIDEO_HEADER = 1,
    LOAD_GAME = 2,
};

/** Memory-card operation selected by the front end. */
enum ESaveAction
{
    SAVE_VIDEO = 0,
    SAVE_GAME = 1,
};

/** Which menu, save step or end-of-level sequence the front end is running. */
enum EPausedStatus
{
    STATUS_NORMAL = 0,
    STATUS_PAUSEDMENU = 1,
    STATUS_SKIPTORESTART = 2,
    STATUS_REALLYQUIT = 3,
    STATUS_PADUNPLUGGED = 4,
    STATUS_SAVEGAME = 5,
    STATUS_QUITSAVE = 6,
    STATUS_MEDALSAVE = 7,
    STATUS_ENDLEVELFADESCREEN = 8,
    STATUS_DOSAVEFADESCREEN = 9,
    STATUS_NOSAVEFADESCREEN = 10,
    STATUS_GOTTAPE = 11,
    STATUS_TAPESAVE = 12,
    STATUS_STATS = 13,
    STATUS_ENDINGSCREEN = 14,
    STATUS_VIDEOSCREEN = 15,
    STATUS_VIDEOSCREEN2 = 16,
    STATUS_REALLYMAINMENU = 17,
    STATUS_MEMCARDMENUS = 18,
    STATUS_ENDHEAT = 19,
    STATUS_ENDHEATREPLAY = 20,
    STATUS_ENDHEATJUDGES = 21,
    STATUS_ENDHEATLADDER = 22,
    STATUS_ENDHEATWINLOSE = 23,
    STATUS_ENDHEATMENU = 24,
    STATUS_ENDHEATVIDEOMENU = 25,
    STATUS_BEGINHEAT = 26,
    STATUS_MPC_BEGIN = 27,
    STATUS_MPC_BEGINHEAT = 28,
    STATUS_MPC_JUDGES = 29,
    STATUS_MPC_LADDER = 30,
    STATUS_MPC_LADDERFINAL = 31,
    STATUS_MPC_SWITCH = 32,
    STATUS_MPC_ENDHEAT = 33,
    STATUS_MPC_WINNER = 34,
    STATUS_ENDGAME = 35,
    STATUS_ENDGAMEALLGOLD = 36,
    STATUS_ENDGAMEPLAYERMOVIE = 37,
    STATUS_ENDGAMEBAILMOVIE = 38,
    STATUS_ENDGAMESAVE = 39,
    STATUS_ENDGAMECREDITS = 40,
    STATUS_STARTHORSE = 41,
    STATUS_CHANGEHORSEWORD = 42,
    STATUS_LOADSUCCESS = 43,
    STATUS_LOADFAILED = 44,
    STATUS_HIGHSCORE = 45,
    STATUS_SETSOUNDLEVELS = 46,
    STATUS_DUMMY = 47,
};

/** Memory-card menu state machine: saving, loading and file selection. */
enum EMemCardState
{
    SVSTATUS_CHECKINGCARDPAUSE = 0,
    SVSTATUS_CHECKINGCARD = 1,
    SVSTATUS_ENTERNAME = 2,
    SVSTATUS_OKTOOVERWRITE = 3,
    SVSTATUS_SAVING = 4,
    SVSTATUS_SAVING2 = 5,
    SVSTATUS_SAVEFAILED = 6,
    SVSTATUS_SAVECOMPLETED = 7,
    SVSTATUS_CARDFULL = 8,
    SVSTATUS_INSERTCARD = 9,
    SVSTATUS_UNFORMATTEDCARD = 10,
    SVSTATUS_FORMATTING = 11,
    SVSTATUS_FORMATFAILED = 12,
    SVSTATUS_FORMATSUCCEEDED = 13,
    SVSTATUS_DELETEQUERY = 14,
    LVSTATUS_CHECKINGCARDPAUSE = 15,
    LVSTATUS_CHECKINGCARD = 16,
    LVSTATUS_INSERTCARD = 17,
    LVSTATUS_UNFORMATTEDCARD = 18,
    LVSTATUS_NOFILES = 19,
    LVSTATUS_SELECTFILE = 20,
    LVSTATUS_LOADING = 21,
    LVSTATUS_LOADFAILED = 22,
    LVSTATUS_LOADCOMPLETED = 23,
    LVSTATUS_FULLCARDCHECK = 24,
    LVSTATUS_FULLCARDWARNING = 25,
    LVSTATUS_HIRESREFRESH1 = 26,
    LVSTATUS_HIRESREFRESH2 = 27,
    LVSTATUS_HIRESREFRESH3 = 28,
    LVSTATUS_BUILDMENU = 29,
    LCSTATUS_CHECKINGCARDPAUSE = 30,
    LCSTATUS_CHECKINGCARD = 31,
    LCSTATUS_INSERTCARD = 32,
    LCSTATUS_NOFILES = 33,
    LCSTATUS_SELECTFILE = 34,
    LCSTATUS_LOADING = 35,
    LCSTATUS_LOADFAILED = 36,
    LCSTATUS_LOADCOMPLETED = 37,
};

/** Flash the "demo mode" caption while a demo is running. */
void Front_PrintDemo(void);

/** Draw a full-screen image in both display buffers; nothing is returned. */
Sint32 Front_DisplayScreen(char *pName);

/** Clear video memory to black. */
void Front_ClearScreen(void);

/** Flicker synchronization before a hi-res frame is drawn; does nothing. */
void FlickerSync(void);

/** Apply a save record's preferences to the game; does nothing. */
void Front_SetPreferences(const SPreferences &Pref);

/** Reset the saved game states and build the front-end menus for a level. */
void Front_Init(void);

/** Draw the standard go-back and select prompts. */
void Front_PrintGoBackSelect(void);

/** The buttons in the order of ButtonsAnim: the one that selects and the one that goes back. */
enum { SelectButton = 0, BackButton = 1 };

/** Draw one horizontally centered front-end prompt. */
void Front_PrintCentredPrompt(const char *Text);

/** Draw the screen selected by Status. */
void Front_Display(void);

/** End a heat and go on to the judges. */
void Front_SwitchOnEndHeat(void);

/** Open the first screen after a run. */
void Front_SwitchOnEndLevelMenu(void);

/** Open the HORSE turn screen at the start of a go. */
void Front_SwitchOnStartLevelMenu(void);

/** Open the HORSE word-entry screen. */
void Front_PrintHorseLetters(void);

/** Open the menu shown when a replay finishes. */
void Front_SwitchOnVideoScreen(void);

/** Run one frame of the screen selected by Status. */
void Front_Update(void);

/** Snapshot the current gameplay and preference state. */
void Front_SaveGameState(void);

/** Load the level described by a save record and wait for the player. */
void Front_LoadGame(SSaveGame *pGame);

/** Read the menu buttons of both pads for one frame. */
void Front_GetButtons(Sint32 &Activated, Sint32 &GoBack, Sint32 &AnyButton,
                      Sint32 &Start);

/** Select which payload the memory-card loader should read. */
void Front_SetLoadAction(ELoadAction LoadAction);

/** Select which payload the memory-card writer should save. */
void Front_SetSaveAction(ESaveAction SaveAction);

/** Normalize the active save name and write it into a Shift-JIS card title. */
void Front_SetSJISName(char *SJISName);

/** Advance the memory-card state machine and return its front-end status. */
EPausedStatus Front_MemCardUpdate(void);

/** Initialize the memory-card menus for one save or load operation. */
void Front_InitMemCardMenus(Sint32 Resolution, EMemCardState StartState,
                            EPausedStatus ReturnToState);

/** Draw the active low-resolution memory-card menu. */
void Front_MemCardDisplay(void);

/** Clear the level, mode and skaters a loaded replay starts with. */
void Front_ClearGVideoRestartData(void);

/** Clear a pending soft reset; does nothing. */
void ClearSoftReset(void);

/** Tell the loading screen which level is about to load; does nothing. */
void LoadingScreen_SetCurrentLevel(Sint32 a, Sint32 b, Sint32 c);

/** Run the loading screen; does nothing. */
void LoadingScreen_Main(void);

/** Start the HORSE game over: no letters, no score and no word. */
void Horse_Reset(void);

/** Draw both players' HORSE words with the letter counts in pNumLetters. */
void Horse_DisplayWords(Sint32 *pNumLetters);

/** Return true during a single-player competition. */
bool InCompetition(void);

/** At Roswell, execute the RE_START_FRIG restart without moving RestartNode. */
void RestartCompFrig(void);

/** GHighScoreLineIndex without a new high score. */
enum { NoHighScoreLine = -1 };

#endif // FRONT_INC_H
