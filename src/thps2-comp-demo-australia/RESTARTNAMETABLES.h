#ifndef RESTARTNAMETABLES_INC_H
#define RESTARTNAMETABLES_INC_H

/** Most restarts of a level that the pause menu can offer and that games of Horse can use. */
enum { MaxCheatRestarts = 20, MAX_HORSE_RESTARTS = 20 };

/** Names of the level's restarts that the pause menu offers. */
extern char *CheatRestarts[MaxCheatRestarts];

/** Names of the level's restarts for games of Horse. */
extern char *HorseRestarts[MAX_HORSE_RESTARTS];

#endif // RESTARTNAMETABLES_INC_H
