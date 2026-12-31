#ifndef COMPETITION_H
#define COMPETITION_H

#include "TYPES.h"

/** Start the competition from its first heat, if there is one. */
void Competition_Init(void);

/** Report whether the player has medals from all three competitions. */
bool Competition_WonGame(void);

/** Report whether the player has gold medals from all three competitions. */
bool Competition_WonGameAllGold(void);

/** Report whether a multiplayer contest or a competition of the career is being played. */
bool Competition_InCompetition(void);

/** Set when the heat goes on to another player; nothing reads it. */
extern Sint32 Competition_NeedToLoadNewSkater;

/** Whether several players share a contest, and its difficulty. Nothing sets them, so there is no such contest. */
extern bool Competition_InMultiplayerContest;
extern Sint32 Competition_MultiplayerDifficulty;

#endif // COMPETITION_H
