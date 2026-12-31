// The pause menu, the screens after a run and the loading of a level.
#ifndef FRONT_INC_H
#define FRONT_INC_H

#include "TYPES.h"
#include "FONTTOOLS.h"

struct SLevel;

struct SPreferences;

struct SSaveGame;

/** Whether gameplay is currently paused by the front end. */
extern Sint32 GamePaused;

/** Memory-card payload selected by the front end. */
enum ELoadAction {
    LOAD_VIDEO = 0,
    LOAD_VIDEO_HEADER = 1,
    LOAD_GAME = 2,
};

/** Memory-card operation selected by the front end. */
enum ESaveAction {
    SAVE_VIDEO = 0,
    SAVE_GAME = 1,
};

/** Which menu, save step or end-of-level sequence the front end is running. */
enum EPausedStatus {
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
    STATUS_DISPLAYGOALS = 11,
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
    STATUS_ENDROUNDMENU = 24,
    STATUS_ENDHEATMENU = 25,
    STATUS_ENDHEATVIDEOMENU = 26,
    STATUS_BEGINHEAT = 27,
    STATUS_MPC_BEGIN = 28,
    STATUS_MPC_BEGINHEAT = 29,
    STATUS_MPC_JUDGES = 30,
    STATUS_MPC_LADDER = 31,
    STATUS_MPC_LADDERFINAL = 32,
    STATUS_MPC_SWITCH = 33,
    STATUS_MPC_ENDHEAT = 34,
    STATUS_MPC_WINNER = 35,
    STATUS_ENDGAME = 36,
    STATUS_ENDGAMEALLGOLD = 37,
    STATUS_ENDGAMEPLAYERMOVIE = 38,
    STATUS_ENDGAMEBAILMOVIE = 39,
    STATUS_ENDGAMESAVE = 40,
    STATUS_ENDGAMECREDITS = 41,
    STATUS_STARTHORSE = 42,
    STATUS_CHANGEHORSEWORD = 43,
    STATUS_LOADSUCCESS = 44,
    STATUS_LOADFAILED = 45,
    STATUS_HIGHSCORE = 46,
    STATUS_SETSOUNDLEVELS = 47,
    STATUS_DUMMY = 48,
    STATUS_NEWLEVEL = 49,
    STATUS_SPENDCASH = 50
};

/** Memory-card menu state machine: saving, loading and file selection. */
enum EMemCardState {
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

/** Build the menus of a level's pause, replay and ending screens. */
void Front_Init(void);

/** Draw the standard go-back and select prompts. */
void Front_PrintGoBackSelect(void);

/** The buttons in the order of ButtonsAnim: the one that selects and the one that goes back. */
enum { SelectButton = 0, BackButton = 1 };

/** Draw one horizontally centered front-end prompt with a button beside it. */
void Front_PrintCentredPrompt(const char *pText);

/** Draw the screen selected by Status. */
void Front_Display(void);

/** End a heat and go on to the judges. */
void Front_SwitchOnEndHeat(void);

/** Open the first screen after a run, or end the heat in a competition. */
void Front_SwitchOnEndLevelMenu(void);

/** Open the HORSE turn screen at the start of a go. */
void Front_SwitchOnStartLevelMenu(void);

/** Open the HORSE word-entry screen. */
void Front_PrintHorseLetters(void);

/** Go to another screen; the line of the caller is for debugging. */
void Front_NewThing(Sint32 Line, EPausedStatus NewStatus);

/** Delete the menus made by Front_Init. */
void Front_Cleanup(void);

/** Load a player's skater, to be moved by the animations of a region. */
void Front_LoadSkater(Sint32 Player, Sint32 SmallModel, Sint32 AnimRegion);

/** Load the level and the skaters. */
void Front_LoadGame(void);

/** Let the first HORSE player enter the word to play for. */
void Front_SwitchOnHorseName(void);

/** Open the menu shown when a replay finishes. */
void Front_SwitchOnVideoScreen(void);

/** Run one frame of the screen selected by Status. */
void Front_Update(void);

/** Read the menu buttons of both pads for one frame. */
void Front_GetButtons(Sint32 &Activated, Sint32 &GoBack, Sint32 &AnyButton, Sint32 &Start);

/** Select which payload the memory-card loader should read. */
void Front_SetLoadAction(ELoadAction LoadAction);

/** Normalize the active save name and write it into a Shift-JIS card title. */
void Front_SetSJISName(char *SJISName);

/** Read the name of ten letters from a Shift-JIS card title. */
void Front_ExtractASCIINameFromSJIS(char *pSJIS, char *pASCII);

/** Clear the level, mode and skaters a loaded replay starts with. */
void Front_ClearGVideoRestartData(void);

/** Whether a player wants to go back to the menus instead of loading. */
extern Sint32 BackOut;

/** Start the HORSE game over: no letters, no score and no word. */
void Horse_Reset(void);

/** Draw both players' HORSE words with the letter counts in pNumLetters. */
void Horse_DisplayWords(Sint32 *pNumLetters);

/** In the competition at Skate Street, execute the Replay Restart restart without moving RestartNode. */
void RestartCompFrig(void);

/** The small font of the demo caption and of trick names in the menus. */
extern Font Front_DemoFont;

/** The most cash that a line of text shows. */
enum { MaxShownCash = 999999 };

/** GHighScoreLineIndex without a new high score. */
enum { NoHighScoreLine = -1 };

#endif // FRONT_INC_H
