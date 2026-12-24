#ifndef RFRONT_INC_H
#define RFRONT_INC_H

#include "TYPES.h"
#include "FRONT.h"
#include "CAREERLOADSTATE.h"

/** Memory-card payload currently selected by the front end. */
extern ELoadAction GLoadAction;

/** Replay state restored from a saved video header. */
struct SVideoRestart
{
    s32 NumSkaters;
    s32 Skater;
    s32 Skater2;
    s32 Level;
    s32 GGame;
};

/** Replay restart descriptor shared by gameplay and the front end. */
extern SVideoRestart GVideoRestart;

/** Index of the skater selected by the front end. */
extern s32 SelectedSkater;

/** Pulse amount used by the name-entry cursor. */
extern s32 SizeUp;

/** Read both pads with auto-repeat: -1 for up, 1 for down, 0 when no step is due. */
s32 GetUpDown(void);

#endif // RFRONT_INC_H
