#ifndef FRONTEND2STATE_INC_H
#define FRONTEND2STATE_INC_H

#include "TYPES.h"

/* Front-end game selections and music-loop voice, defined by FRONTEND2.cpp. */

/** Game mode selected by the front-end flow. */
extern Sint32 FrontEnd2_GameMode;

/** Voice handle for the looping front-end music track. */
extern Sint32 FrontEnd2_MusicLoopVoice;

/** Whether the active front-end path is selecting a second player. */
extern bool FrontEnd2_TwoPlayer;

#endif // FRONTEND2STATE_INC_H
