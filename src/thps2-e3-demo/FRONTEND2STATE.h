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
    /** How a contest of several players is set up. */
    CONTEST_MENU = 7,
    CONTEST_NUMPLAYER_MENU = 8,
    CONTEST_DIFFICULTY_MENU = 9,
    MULTI_SELECT = 10,
    CAREER_SELECT = 11,
    /** Whether to make a new skater or to change the one there is. */
    CREATE_SELECT = 12,
    /** The skater editor, opened from the skater selection. */
    EDIT_SKATER = 13,
    STATS_EDITOR = 14
};

/** Screen that comes next, and the one that was left last. */
extern EWhichScreen WhichScreen;
extern EWhichScreen LastScreen;

/** Game mode selected by the front-end flow. */
extern Sint32 FrontEnd2_GameMode;

/** Level selected by the front-end flow. */
extern Sint32 FrontEnd2_SelectedLevel;

/** The level that the level-select screen shows and opens on, defined by LEVELSELECT2.cpp. */
extern Sint32 SelectedLevel;

/** Voice handle for the looping front-end music track. */
extern Sint32 FrontEnd2_MusicLoopVoice;

/** Result of a menu screen that the player left to go back. */
enum { MENU_BACK = -1 };

/** Whether the active front-end path is selecting a second player. */
extern bool FrontEnd2_TwoPlayer;

/** Volume the front-end music has, and the one it moves to. */
extern Sint32 FrontEnd2_MusicLoopCurrentVol;
extern Sint32 FrontEnd2_MusicLoopDesiredVol;

/** The players' own skaters while a replay from the disc is shown. */
extern Sint32 FrontEnd2_LastSkater[2];

/** Whether the skater selection opens with the menu for one skater. */
extern Sint32 GPlayerSelectStartsWithConfigMenu;

#endif // FRONTEND2STATE_INC_H
