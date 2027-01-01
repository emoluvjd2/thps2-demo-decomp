// RAIL.h -- The rails that can be ground, made from the level's trigger nodes.
#ifndef RAIL_INC_H
#define RAIL_INC_H

#include "TYPES.h"
#include "globals.h"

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

/** Destroy the first rail that contains the requested node. */
void Rail_KillRail(Sint32 node);

/** Normalize rail nodes, build lookup links, and instantiate rail objects. */
void Rail_CreateRails(void);

/** Initialize the rail subsystem for one level. */
void Rail_Init(void);

/** Destroy every rail on the rail list. */
void Rail_DeleteAll(void);

/** Find the nearest grindable rail segment for each skater holding grind. */
void Rail_Update(void);

/** Rail-node lookup entry: a node number and the lookup index of its predecessor. */
struct NodeSort
{
    Uint16 nodeNum;
    Uint16 prevNodeIndex;
};

/** Side of a rail on which there is a ledge below it, CBruce::mRail_LedgeType. */
enum ERailLedge { RAIL_LEDGE_NONE = 0, RAIL_LEDGE_LEFT = 1, RAIL_LEDGE_RIGHT = 2 };

/** What a rail is made of, CRail::mType: it sets the sounds of getting on, grinding and getting off. */
enum ERailType {
    RAIL_CONCRETE = 0, // Concrete, for example a ledge.
    RAIL_METAL = 1,    // Metal, for example a handrail.
    RAIL_WOOD = 2,     // Wood, for example a bench.
    RAIL_COPING = 3    // The pipe along the top edge of a ramp.
};

/** One rail: its first trigger node, type, world-space bounds and list links. */
struct CRail : CClass
{
    Sint16 mStartNode;
    /** An ERailType. */
    Uint16 mType;
    CVector mBBoxMin;
    CVector mBBoxMax;
    CRail *mpPrevious;
    CRail *mpNext;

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
