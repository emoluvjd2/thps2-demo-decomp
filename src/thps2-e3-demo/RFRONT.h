#ifndef RFRONT_INC_H
#define RFRONT_INC_H

#include "TYPES.h"
#include "FRONT.h"
#include "VIDEO.h"
#include "CAREERLOADSTATE.h"

/** What the card screens load. */
extern ELoadAction GLoadAction;

/** Who skated where in a replay, from the header of its file. */
struct SVideoRestart
{
    Sint32 NumSkaters;
    Sint32 Skater;
    Sint32 Skater2;
    Sint32 Level;
    Sint32 GGame;
};

/** The replay to restart with. */
extern SVideoRestart GVideoRestart;

/** The skater that was chosen. */
extern Sint32 SelectedSkater;

/** Slots of the first and the second player's skater among those built by the players. */
extern Sint32 SelectedCustomSkater;
extern Sint32 SelectedCustomSkater2;

/** How much larger the letter just entered is still drawn, and what it starts from. */
extern Sint32 SizeUp;
enum { SIZEUPTIME = 16 };

/** Read both pads with auto-repeat: -1 for up, 1 for down, 0 when no step is due. */
Sint32 GetUpDown(void);

/** Whether replays go to the programmers' PC and not to the memory card. A cheat code switches it, but nothing acts on it. */
extern Sint32 VideoToDisk;

#endif // RFRONT_INC_H
