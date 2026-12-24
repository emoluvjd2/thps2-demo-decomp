#ifndef FRONTSCREENS_H
#define FRONTSCREENS_H

#include "TYPES.h"

/**
 * Commands returned by the main menu. The demo wheel enables only
 * multiplayer, single session and the park editor.
 */
enum MainMenuCommand
{
    MENU_DISABLED = -1,
    MENU_FREE_SKATE = 32,
    MENU_CAREER = 33,
    MENU_PARK_EDITOR = 34,
    MENU_CREATE_SKATER = 35,
    MENU_LEVEL_SELECT = 38,
    MENU_MULTIPLAYER = 39,
    MENU_SINGLE_SESSION = 40
};

/** Run the main-menu screen and return the selected destination. */
Sint32 MainMenu_Main(void);

/** Run character selection for the requested game mode. */
Sint32 PlayerSelect_Main(Sint32 gameMode);

/** Run level selection and return the selected destination. */
Sint32 LevelSelect2_Main(void);

/** Run multiplayer selection and update the requested game mode. */
Sint32 MultiSelect_Main(Sint32 *gameMode);

#endif // FRONTSCREENS_H
