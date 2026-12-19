#ifndef TRIG_INC_H
#define TRIG_INC_H

struct CBody;
struct CBruce;
struct CVector;
struct SCommandPoint;

/** Number of cheat restart names collected from the active trigger stream. */
extern int NumCheatRestarts; // 0x800DA268

/** Number of horse restart names collected from the active trigger stream. */
extern int NumHorseRestarts; // 0x800DA26C

/** Active trigger node used when executing a gameplay restart. */
extern int RestartNode; // 0x800DA274

/** Region containing the active level's object models. */
extern unsigned char CurrentObjFileRegion; // 0x800DA2C8

/** Region containing the shared item-pickup models. */
extern unsigned char CurrentItemsFileRegion; // 0x800DA2C9

/** Region containing the shared medal-pickup models. */
extern unsigned char CurrentMedalsFileRegion; // 0x800DA2CA

/** Score and display metadata for one trigger-defined gap trick. */
struct SGapTrick {
    short Type;
    short Score;
    char *Name;
};

/** Clear the trigger-file menu entries. */
void Trig_ClearTrigMenu(void);

/** Delete every active command point. */
void Trig_DeleteCommandPoints(void);

/** Clear command-point collision state for one player. */
void Trig_ResetCPCollisionFlags(int player);

/** Clear one player's executed bit after leaving each command point. */
void Trig_ResetCPExecutedFlags(int player);

/** Find and trigger a command point by checksum. */
SCommandPoint *Trig_TriggerCommandPoint(
    unsigned int checksum, bool shouldAssert);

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
unsigned short *Trig_GetPosition(CVector &position, int node);

/** Delivers a pulse directly to one trigger node. */
void Trig_SendPulseToNode(int node);

/** Delivers a pulse to each trigger node referenced by a link list. */
void Trig_SendPulse(unsigned short *pLinkInfo);

/** Deliver one signal to matching bodies in a list. */
void SendSignalToNode(CBody *body, int node);

/** Deliver one signal through every node in a trigger link list. */
void SendSignalToLinks(unsigned short *pLinkInfo);

/** Returns the trigger-link list associated with a node. */
unsigned short *Trig_GetLinksPointer(int node);

/** Free the dual buffer allocated for trigger command 0x97. */
void Trig_RemoveDualBuffer(void);

/** Perform the initial parse pass for the loaded trigger stream. */
void Trig_InitialParseTRGFile(void);

/** Parse the active trigger stream into runtime commands. */
void Trig_ParseTRGFile(void);

#endif // TRIG_INC_H
