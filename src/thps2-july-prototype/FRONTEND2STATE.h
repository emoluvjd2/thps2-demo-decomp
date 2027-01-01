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
    CREDITS = 18
};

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

/** Volume the front-end music has, and the one it moves to. */
extern Sint32 FrontEnd2_MusicLoopCurrentVol;
extern Sint32 FrontEnd2_MusicLoopDesiredVol;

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

/** Whether the park editor started the game. */
extern Sint32 FrontEnd2_PlayFromEditor;

/** Whether the skater selection opens with the menu for one skater. */
extern Sint32 GPlayerSelectStartsWithConfigMenu;

/**
 * Parts file of the built skaters, when it is loaded ahead of its use; null otherwise.
 * The name is a best guess.
 */
extern void *FrontEnd2_SkaterParts;

/** Heads, clothes and shoes for the skater editor; null while a level is played. */
extern CreateTextureSetDatabase *FrontEnd2_TextureSetDatabase;

/** Where the skater editor begins. */
extern Sint32 FrontEnd2_CustomSkaterEditorState;

/** Whether the skater editor changes a skater that the player has already chosen. */
extern Sint32 GEditExistingSkater;

/**
 * Set when the credits are chosen in the options. By mistake nothing clears it, so from
 * then on leaving the options always leads to the credits.
 */
extern Sint32 FrontEnd2_EnterCredits;

#endif // FRONTEND2STATE_INC_H
