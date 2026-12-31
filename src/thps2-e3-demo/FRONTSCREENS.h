#ifndef FRONTSCREENS_H
#define FRONTSCREENS_H

#include "TYPES.h"

/** What the player can choose on the wheel of the main menu. */
enum MainMenuCommand {
    MENU_DISABLED = -1,
    MENU_PRACTICE_MODE = 32,
    MENU_CAREER_MODE = 33,
    MENU_LEVEL_EDITOR = 34,
    MENU_CREATA_SKATA = 35,
    MENU_LEVEL_SELECT = 38,
    MENU_MULTI_SELECT = 39,
    MENU_SINGLE_SESSION = 40,
    MENU_EQUIPMENT_SELECT = 41,
    /** Show a replay from the disc. */
    MENU_DEMO_MODE = 42
};

/** Run the main-menu screen and return the selected destination. */
Sint32 MainMenu_Main(void);

/** Run level selection and return the selected destination. */
Sint32 LevelSelect2_Main(void);

/** Run multiplayer selection and update the requested game mode. */
Sint32 MultiSelect_Main(Sint32 *pGameMode);

#endif // FRONTSCREENS_H
