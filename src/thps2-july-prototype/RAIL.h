// RAIL.h -- The rails that can be ground, made from the level's trigger nodes.
#ifndef RAIL_INC_H
#define RAIL_INC_H

#include "TYPES.h"
#include "globals.h"

struct CBruce;

#include "TRIGSTATE.h"

/** Return whether one trigger node carries rail data. */
Sint32 Rail_IsRailNode(Uint16 Node);

/** Return one indexed link from a rail node. */
Uint16 Rail_GetLink(Uint16 Node, Sint16 Link);

/** Return the number of links stored on one rail node. */
Uint16 Rail_NumLinks(Uint16 Node);

/** Return the next node along a rail, or zero when there is none. */
Uint16 Rail_NextNode(Uint16 Node);

/** Return the rail node whose next link reaches the requested node. */
Uint16 Rail_PrevNode(Uint16 Node);

/** Materials of a rail, for the sounds of grinding and sliding on it. */
enum ERailType {
    RAIL_CONCRETE = 0,
    RAIL_METAL = 1,
    RAIL_WOOD = 2,
    RAIL_COPING = 3, // The metal pipe along the top of a ramp.
    NUM_RAIL_TYPES
};

/** Material of the rail that starts at a node, an ERailType. */
Sint32 Rail_Type(Uint16 Node);
/** Return the rail node before a node, looking no further back than the rail's start. */
Uint16 Rail_PrevNodeQuick(Uint16 Node, Uint16 Start);

/** Turn off the first rail that contains the given node. */
void Rail_KillRail(Sint32 node);
/** Turn on the first rail that contains the given node. */
void Rail_SwitchOn(Sint32 Node);

/** Normalize rail nodes, build lookup links, and instantiate rail objects. */
void Rail_CreateRails(void);

/** Initialize the rail subsystem for one level. */
void Rail_Init(void);

/** Destroy every rail on the rail list. */
void Rail_DeleteAll(void);

/** Side of a rail on which there is a ledge below it, CBruce::mRail_LedgeType. */
enum ERailLedge { RAIL_LEDGE_NONE = 0, RAIL_LEDGE_LEFT = 1, RAIL_LEDGE_RIGHT = 2 };

/** Find the best rail segment for a skater holding the grind button. */
void Rail_Update(CBruce *pSkater);

/** Rail-node lookup entry: a node number and the lookup index of its predecessor. */
struct NodeSort
{
    Uint16 nodeNum;
    Uint16 prevNodeIndex;
};

/** One rail: its first trigger node, type, world-space bounds and list links. */
struct CRail : CClass
{
    /** False while the skater cannot grind it. */
    Uint8 mActive;
    /** Material, an ERailType. */
    Sint8 mType;
    Sint16 mStartNode;
    struct CVector mBBoxMin;
    struct CVector mBBoxMax;
    struct CRail *mpPrevious;
    struct CRail *mpNext;

    /** Build a rail by following the links from its first trigger node. */
    CRail(Sint32 node_index);
    /** Unlink this rail from the rail list. */
    ~CRail();
};

/** Rails of the level, the latest first. */
extern CRail *RailList;
/** The level's rail nodes with the node before each, and how many there are. */
extern NodeSort *RailNodeLookup;
extern Sint32 TotalRailNodes;

#endif // RAIL_INC_H
