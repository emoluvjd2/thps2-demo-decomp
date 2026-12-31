#ifndef TRIG_INC_H
#define TRIG_INC_H

#include "TYPES.h"

struct CBody;
struct CBruce;
struct CVector;

/**
 * The whole words from a place in the TRG file or in a script on, as values of
 * a type: after a list of varying length they start at the next word boundary.
 */
#define WHOLE_WORDS(type, place) ((type *)(((Uint32)(place) + 3) & ~3))

/**
 * A command point: the command list run when a skater touches an environment
 * model, linked into its checksum's hash chain and the command-point list.
 */
struct SCommandPoint
{
    Uint16 *pCommands;
    Uint8 Collision;
    Uint8 Executed;
    Uint8 NumPulsesSet;
    Uint8 PulsesReceived;
    Uint16 NumPulses;
    Uint16 NodeIndex;
    Uint32 Checksum;
    SCommandPoint *pNextSimilar;
    SCommandPoint *pNext;
};

/** Command points of the level, the latest first. */
extern SCommandPoint *CommandPoints;

/** Trigger commands: flow, gaps, the sky and the level flags and goals of the career. */
enum { ENDIF = 0x95, KILLBRUCE = 0x98, GAPPOLYHIT = 0xC9, SETSKYCOLOR = 0xCA, SETCAREERFLAG = 0xCB, IFCAREERFLAG = 0xCC, IFCAREERGOAL = 0xCD, ENDCOMMANDLIST = 0xFFFF };

/** Ends of the lists of flags and of boxes in a node. */
enum { TrigFlagsEnd = 0xFF, TrigBoxesEnd = 0xFF };

/** Pulse count of a command point that every pulse sets off. */
enum { INFINITE = 0xFFFF };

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

/** Region of the file with the models of bits, such as splinters. */
extern Uint8 CurrentBitsFileRegion;

/** Region containing the shared medal-pickup models. */
extern Uint8 CurrentMedalsFileRegion;

/** One gap: a named trick from one place of a level to another. */
struct SGapTrick
{
    /** Goals a gap can count toward. */
    enum { NoGoal, GapGoal, TrickGoal };

    /**
     * What ends the gap before its second trigger (rolling without a manual,
     * grinding, a wallride, a manual, the air), what he has to land in for it, and
     * whether the entry is a heading of the list instead.
     */
    enum {
        GAP_GROUND_CANCELS = 1,
        GAP_GRIND_CANCELS = 2,
        GAP_WALLRIDE_CANCELS = 4,
        GAP_END_ON_RAIL = 8,
        GAP_MANUAL_CANCELS = 16,
        GAP_AIR_CANCELS = 32,
        GAP_END_IN_MANUAL = 64,
        GAP_HEADING = 128
    };

    /**
     * Those flags for the kinds of gap in the game's levels. GAP_PUREMANUAL is
     * lost as soon as the skater is in the air, GAP_MANUALEND is not.
     */
    enum {
        GAP_OLD = GAP_GROUND_CANCELS | GAP_GRIND_CANCELS | GAP_MANUAL_CANCELS,
        GAP_PURE = GAP_OLD | GAP_WALLRIDE_CANCELS,
        GAP_PUREWALLRIDE = GAP_OLD | GAP_AIR_CANCELS,
        GAP_OFFGROUND = GAP_GROUND_CANCELS | GAP_MANUAL_CANCELS,
        GAP_OLD_RAILEND = GAP_GROUND_CANCELS | GAP_MANUAL_CANCELS | GAP_END_ON_RAIL,
        GAP_MANUALEND = GAP_GROUND_CANCELS | GAP_GRIND_CANCELS | GAP_WALLRIDE_CANCELS | GAP_END_IN_MANUAL,
        GAP_PUREMANUAL = GAP_GROUND_CANCELS | GAP_GRIND_CANCELS | GAP_WALLRIDE_CANCELS | GAP_AIR_CANCELS
    };

    /** Types of the entry that ends the list and of the headings. */
    enum { EndOfGaps = -1, HeadingType = -2 };

    Uint16 Flags;
    Uint16 Goal;
    /** Number of the gap; HeadingType for a heading. */
    Sint16 Type;
    Sint16 Score;
    char *Name;
};

/** Gaps of the game's levels and of parks made by the player. */
extern SGapTrick GameGapTricks[];
extern SGapTrick GeneratedGapTricks[];

/** Gaps of the level being played, one of the two lists above. */
extern SGapTrick *GapTricks;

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
