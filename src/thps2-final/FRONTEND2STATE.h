#ifndef FRONTEND2STATE_INC_H
#define FRONTEND2STATE_INC_H

#include "TYPES.h"

class CreateTextureSetDatabase;

/* What the menu screens and the loop that goes through them share, defined by FRONTEND2.cpp. */

/** Screens the loop goes through. */
enum EWhichScreen {
    MAIN_MENU = 0,
    SKATER_SELECT = 1,
    LEVEL_SELECT = 2,
    /** The boards and trucks of a skater. */
    EQUIPMENT_SELECT = 3,
    CREATA_SKATA = 4,
    LEVEL_EDITOR = 5,
    PLAY_GAME = 6,
    MULTI_SELECT = 9,
    CAREER_SELECT = 10,
    /** Which skater built by the player to change. */
    CREATE_SELECT = 11,
    /** The skater editor, opened from the skater selection. */
    EDIT_SKATER = 12,
    /** The boards and trucks of a skater just made. */
    NEW_SKATER_EQUIPMENT = 13,
    SAVE_SKATER = 14,
    STATS_EDITOR = 15,
    TRICK_SELECT = 16,
    OPTIONS = 17,
    CREDITS = 18,
    HANDICAP = 19
};

/** Volume the front-end music has, and the one it moves to. */
extern Sint32 FrontEnd2_MusicLoopCurrentVol;
extern Sint32 FrontEnd2_MusicLoopDesiredVol;

/** Screen that comes next, and the one that was left last. */
extern EWhichScreen WhichScreen;
extern EWhichScreen LastScreen;

/** Game mode selected by the front-end flow. */
extern Sint32 FrontEnd2_GameMode;

/** Level selected by the front-end flow. */
extern Sint32 FrontEnd2_SelectedLevel;

/** The level that the level-select screen opens on. */
extern Sint32 gSelectedLevelSave;

/** Voice handle for the looping front-end music track. */
extern Sint32 FrontEnd2_MusicLoopVoice;

/** Result of a menu screen that the player left to go back. */
enum { MENU_BACK = -1 };

/** Voice of the menu music while it does not play. */
enum { NoMusicLoop = -1 };

/** Whether the active front-end path is selecting a second player. */
extern bool FrontEnd2_TwoPlayer;

/** Number of players of a contest. */
extern Sint32 FrontEnd2_ContestNumPlayers;

/** The players' own skaters while a replay from the disc is shown. */
extern Sint32 FrontEnd2_LastSkater[2];

/** The skater and player of the screen for boards and trucks, and whether a career goes on after it. */
extern Sint32 TheSkater;
extern Sint32 ThePlayer;
extern Sint32 IsCareerMode;

/** Game mode as the multiplayer menu finds and leaves it. */
extern Sint32 gTheState;

/** Whether the park editor starts next, and whether it started the game. */
extern Sint32 FrontEnd2_GoingIntoEditor;
extern Sint32 FrontEnd2_PlayFromEditor;

/** Whether the park editor's code is running. */
extern Sint32 FrontEnd2_ParkEditorRunning;

/** Whether the skater selection opens with the menu for one skater. */
extern Sint32 GPlayerSelectStartsWithConfigMenu;

/** Whether the main menu is still to load a career by itself. */
extern Sint32 FrontEnd2_AutoloadCareer;

/** Whether no career has been loaded yet. */
extern Sint32 FrontEnd2_FirstCareerEver;

/** Heads, clothes and shoes for the skater editor; null while a level is played. */
extern CreateTextureSetDatabase *FrontEnd2_TextureSetDatabase;

/** Where the skater editor begins. */
extern Sint32 FrontEnd2_CustomSkaterEditorState;

/** Whether the skater editor changes a skater that the player has already chosen. */
extern Sint32 GEditExistingSkater;

/** Whether the menus are to end, for good. */
extern Sint32 ExitingToHoffman;

/** Whether the options screen opens again, at the memory card, after a career was loaded. */
extern Sint32 FrontEnd2_ReloadOptions;

/** Whether loading screens offer X only. */
extern Sint32 FrontEnd2_PressXOnly;

/** The credits that can be asked for. */
enum { GameCredits = 1, MusicCredits = 2 };

/** GameCredits or MusicCredits when the credits screen comes next, otherwise 0. */
extern Sint32 FrontEnd2_EnterCredits;

/** Whether the credits lead back to the main menu; set after the last competition. */
extern Sint32 GReturnFromOptionsToMM;

#endif // FRONTEND2STATE_INC_H
