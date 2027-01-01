#ifndef TRIG_INC_H
#define TRIG_INC_H

#include "TYPES.h"

struct CBody;
struct CBruce;
struct CVector;
struct SCommandPoint;

/**
 * The whole words from a place in the TRG file or in a script on, as values of
 * a type: after a list of varying length they start at the next word boundary.
 */
#define WHOLE_WORDS(type, place) ((type *)(((Uint32)(place) + 3) & ~3))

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

/** Ends of the lists of flags and of boxes in a node. */
enum { TrigFlagsEnd = 0xFF, TrigBoxesEnd = 0xFF };

/** Pulse count of a command point that every pulse sets off. */
enum { INFINITE = 0xFFFF };

/** One gap: a named trick from one place of a level to another. */
struct SGapTrick
{
    /** Type of the entry that ends the list. */
    enum { EndOfGaps = -1 };

    enum {
        /** Getting on a rail loses the gaps that wait for their other end, except those from this type on. */
        FirstKeptOnRail = 10000,
        /** Gaps from this type on do not count before the skater is on a rail. */
        FirstGivenOnRail = 20000
    };

    /** Number of the gap, which the trigger commands refer to. */
    Sint16 Type;
    Sint16 Score;
    char *Name;
};

/** Empty the list of the level's restarts. */
void Trig_ClearTrigMenu(void);

/** Delete every active command point. */
void Trig_DeleteCommandPoints(void);

/** Clear command-point collision state for one player. */
void Trig_ResetCPCollisionFlags(Sint32 Player);

/** Clear one player's executed bit after leaving each command point. */
void Trig_ResetCPExecutedFlags(Sint32 Player);

/** Find and trigger a command point by checksum. */
SCommandPoint *Trig_TriggerCommandPoint(Uint32 checksum, bool assert);

/** Select the named restart node. */
void Trig_SetRestart(char *pName);

/** Move the skaters to the selected restart and execute its commands. */
void Trig_ExecuteRestart(void);

/** Delete the currently loaded trigger file buffer. */
void Trig_DeleteTrigFile(void);

/** Load one compiled trigger stream from disc. */
void Trig_LoadTRG(char *Name);

/**
 * Read a trigger node's position and return the unsigned word payload that
 * immediately follows it.
 */
Uint16 *Trig_GetPosition(CVector &pos, Sint32 node);

/** Deliver a pulse to one trigger node. */
void Trig_SendPulseToNode(Sint32 NodeIndex);

/** Deliver a pulse to each trigger node of a link list. */
void Trig_SendPulse(Uint16 *pLinkInfo);

/** Deliver one signal to matching bodies in a list. */
void SendSignalToNode(CBody *pBody, Sint32 NodeIndex);

/** Deliver one signal through every node in a trigger link list. */
void SendSignalToLinks(Uint16 *pLinkInfo);

/** Get the links of a trigger node: their number, then the nodes they lead to. */
Uint16 *Trig_GetLinksPointer(Sint32 node);

/** Free the dual buffer, which nothing ever allocates. */
void Trig_RemoveDualBuffer(void);

/** List the level's restarts and run its start-up commands. */
void Trig_InitialParseTRGFile(void);

/** Create the objects, command points and lights of the loaded trigger file. */
void Trig_ParseTRGFile(void);

#endif // TRIG_INC_H
