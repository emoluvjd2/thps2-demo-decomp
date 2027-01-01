// Save-game state the front end hands to game startup.
#ifndef STARTUPGAMESTATE_INC_H
#define STARTUPGAMESTATE_INC_H

#include "SAVEGAME.h"

/** Initial state and preferences copied into a new game. */
extern const SSaveGame DefaultGameState;

/**
 * Save-game state transferred between front-end and gameplay startup.
 *
 * Defined by FRONT.cpp.
 */
extern SSaveGame StartupGameState;

#endif // STARTUPGAMESTATE_INC_H
