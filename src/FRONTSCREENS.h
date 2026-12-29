#ifndef FRONTSCREENS_H
#define FRONTSCREENS_H

#include "TYPES.h"

/** What the player can choose on the wheel of the main menu. MENU_DISABLED entries cannot be. */
enum MainMenuCommand
{
    MENU_DISABLED = -1,
    MENU_PRACTICE_MODE = 32,
    MENU_CAREER_MODE = 33,
    MENU_LEVEL_EDITOR = 34,
    MENU_CREATA_SKATA = 35,
    MENU_LEVEL_SELECT = 38,
    MENU_MULTI_SELECT = 39,
    MENU_SINGLE_SESSION = 40
};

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

/** Result of a screen that the player left to go back. */
enum { MENU_BACK = -1 };

/** Run the main-menu screen and return the selected destination. */
Sint32 MainMenu_Main(void);

/** Run character selection for the requested game mode. */
Sint32 PlayerSelect_Main(Sint32 gameMode);

/** Run level selection and return the selected destination. */
Sint32 LevelSelect2_Main(void);

/** Run multiplayer selection and update the requested game mode. */
Sint32 MultiSelect_Main(Sint32 *pGameMode);

#endif // FRONTSCREENS_H
