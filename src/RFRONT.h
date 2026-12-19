#ifndef RFRONT_INC_H
#define RFRONT_INC_H

#include "FRONT.h"
#include "CAREERLOADSTATE.h"

/** Memory-card payload currently selected by the front end. */
extern ELoadAction GLoadAction;

/** Replay state restored from a saved video header. */
struct SVideoRestart
{
    int NumSkaters;
    int Skater;
    int Skater2;
    int Level;
    int GGame;
};

/** Replay restart descriptor shared by gameplay and the front end. */
extern SVideoRestart GVideoRestart; // 0x800B5138

/** Index of the skater selected by the front end. */
extern int SelectedSkater; // 0x800D7E44

/** Pulse amount used by the name-entry cursor. */
extern int SizeUp; // 0x800D7E18

/** Read both pads with auto-repeat: -1 for up, 1 for down, 0 when no step is due. */
int GetUpDown(void);

#endif // RFRONT_INC_H
