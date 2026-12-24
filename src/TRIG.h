#ifndef TRIG_INC_H
#define TRIG_INC_H

#include "TYPES.h"

struct CBody;
struct CBruce;
struct CVector;
struct SCommandPoint;

/** Command-point records, including one allocator word per record. */
extern Sint32 TotalCommandPointMemory;

/** Number of cheat restart names collected from the active trigger stream. */
extern Sint32 NumCheatRestarts;

/** Number of horse restart names collected from the active trigger stream. */
extern Sint32 NumHorseRestarts;

/** Active trigger node used when executing a gameplay restart. */
extern Sint32 RestartNode;

/** Region containing the active level's object models. */
extern Uint8 CurrentObjFileRegion;

/** Region containing the shared item-pickup models. */
extern Uint8 CurrentItemsFileRegion;

/** Region containing the shared medal-pickup models. */
extern Uint8 CurrentMedalsFileRegion;

/** Score and display metadata for one trigger-defined gap trick. */
struct SGapTrick {
    Sint16 Type;
    Sint16 Score;
    char *Name;
};

/** Clear the trigger-file menu entries. */
void Trig_ClearTrigMenu(void);

/** Delete every active command point. */
void Trig_DeleteCommandPoints(void);

/** Clear command-point collision state for one player. */
void Trig_ResetCPCollisionFlags(Sint32 player);

/** Clear one player's executed bit after leaving each command point. */
void Trig_ResetCPExecutedFlags(Sint32 player);

/** Find and trigger a command point by checksum. */
SCommandPoint *Trig_TriggerCommandPoint(
    Uint32 checksum, bool shouldAssert);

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
Uint16 *Trig_GetPosition(CVector &position, Sint32 node);

/** Delivers a pulse directly to one trigger node. */
void Trig_SendPulseToNode(Sint32 node);

/** Delivers a pulse to each trigger node referenced by a link list. */
void Trig_SendPulse(Uint16 *pLinkInfo);

/** Deliver one signal to matching bodies in a list. */
void SendSignalToNode(CBody *body, Sint32 node);

/** Deliver one signal through every node in a trigger link list. */
void SendSignalToLinks(Uint16 *pLinkInfo);

/** Returns the trigger-link list associated with a node. */
Uint16 *Trig_GetLinksPointer(Sint32 node);

/** Free the dual buffer allocated for trigger command 0x97. */
void Trig_RemoveDualBuffer(void);

/** Perform the initial parse pass for the loaded trigger stream. */
void Trig_InitialParseTRGFile(void);

/** Parse the active trigger stream into runtime commands. */
void Trig_ParseTRGFile(void);

#endif // TRIG_INC_H
