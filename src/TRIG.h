#ifndef TRIG_INC_H
#define TRIG_INC_H

#include "TYPES.h"

struct CBody;
struct CBruce;
struct CVector;
struct SCommandPoint;

/** Command-point records, including one allocator word per record. */
extern s32 TotalCommandPointMemory;

/** Number of cheat restart names collected from the active trigger stream. */
extern s32 NumCheatRestarts;

/** Number of horse restart names collected from the active trigger stream. */
extern s32 NumHorseRestarts;

/** Active trigger node used when executing a gameplay restart. */
extern s32 RestartNode;

/** Region containing the active level's object models. */
extern u8 CurrentObjFileRegion;

/** Region containing the shared item-pickup models. */
extern u8 CurrentItemsFileRegion;

/** Region containing the shared medal-pickup models. */
extern u8 CurrentMedalsFileRegion;

/** Score and display metadata for one trigger-defined gap trick. */
struct SGapTrick {
    s16 Type;
    s16 Score;
    char *Name;
};

/** Clear the trigger-file menu entries. */
void Trig_ClearTrigMenu(void);

/** Delete every active command point. */
void Trig_DeleteCommandPoints(void);

/** Clear command-point collision state for one player. */
void Trig_ResetCPCollisionFlags(s32 player);

/** Clear one player's executed bit after leaving each command point. */
void Trig_ResetCPExecutedFlags(s32 player);

/** Find and trigger a command point by checksum. */
SCommandPoint *Trig_TriggerCommandPoint(
    u32 checksum, bool shouldAssert);

/** Select the named restart node. */
void Trig_SetRestart(char *name);

/** Move the skaters to the selected restart and execute its commands. */
void Trig_ExecuteRestart(void);

/** Delete the currently loaded trigger file buffer. */
void Trig_DeleteTrigFile(void);

/** Load one compiled trigger stream from disc. */
void Trig_LoadTRG(char *filename);

/**
 * Read a trigger node's position and return the unsigned word payload that
 * immediately follows it.
 */
u16 *Trig_GetPosition(CVector &position, s32 node);

/** Delivers a pulse directly to one trigger node. */
void Trig_SendPulseToNode(s32 node);

/** Delivers a pulse to each trigger node referenced by a link list. */
void Trig_SendPulse(u16 *pLinkInfo);

/** Deliver one signal to matching bodies in a list. */
void SendSignalToNode(CBody *body, s32 node);

/** Deliver one signal through every node in a trigger link list. */
void SendSignalToLinks(u16 *pLinkInfo);

/** Returns the trigger-link list associated with a node. */
u16 *Trig_GetLinksPointer(s32 node);

/** Free the dual buffer allocated for trigger command 0x97. */
void Trig_RemoveDualBuffer(void);

/** Perform the initial parse pass for the loaded trigger stream. */
void Trig_InitialParseTRGFile(void);

/** Parse the active trigger stream into runtime commands. */
void Trig_ParseTRGFile(void);

#endif // TRIG_INC_H
