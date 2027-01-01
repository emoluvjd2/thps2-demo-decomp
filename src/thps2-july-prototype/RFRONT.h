#ifndef RFRONT_INC_H
#define RFRONT_INC_H

#include "TYPES.h"
#include "FRONT.h"
#include "VIDEO.h"
#include "CAREERLOADSTATE.h"

/** Header of the replay to restart with. */
extern SVideoHead GVideoRestart;

/** How much larger the letter just entered is still drawn, and what it starts from. */
extern Sint32 SizeUp;
enum { SIZEUPTIME = 16 };

/** What the card screens load. */
enum ELoadAction {
    LOAD_VIDEO = 0,
    LOAD_VIDEO_HEADER = 1,
    LOAD_GAME = 2,
};

/** What the card screens save. */
enum ESaveAction {
    SAVE_VIDEO = 0,
    SAVE_GAME = 1,
};

/** Set what the card screens load. */
void Front_SetLoadAction(ELoadAction LoadAction);

/** Normalize the save name and write it into a Shift-JIS card title. */
void Front_SetSJISName(char *SJISName);

/** Read the name of ten letters from a Shift-JIS card title. */
void Front_ExtractASCIINameFromSJIS(char *pSJIS, char *pASCII);

/** Read both pads with auto-repeat: -1 for up, 1 for down, 0 when no step is due. */
Sint32 GetUpDown(void);

/** Whether replays go to the programmers' PC and not to the memory card. A cheat code switches it, but nothing acts on it. */
extern Sint32 VideoToDisk;

#endif // RFRONT_INC_H
