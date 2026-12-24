// Header for RAIL.cpp
#ifndef RAIL_INC_H
#define RAIL_INC_H

#include "TYPES.h"
#include "globals.h"

// Level-generation flag and trigger-node tables
#include "GENERATELEVEL.h"
#include "TRIGSTATE.h"

/** Return whether one trigger node carries rail data. */
s32 Rail_IsRailNode(u16 node);

/** Return one indexed link from a rail node. */
u16 Rail_GetLink(u16 node, s16 link);

/** Return the number of links stored on one rail node. */
u16 Rail_NumLinks(u16 node);

/** Return the last enabled rail link, or zero when none exists. */
u16 Rail_NextNode(u16 node);

/** Return the rail node whose next link reaches the requested node. */
u16 Rail_PrevNode(u16 node);

/** Destroy the first rail that contains the requested node. */
void Rail_KillRail(s32 node);

/** Normalize rail nodes, build lookup links, and instantiate rail objects. */
void Rail_CreateRails(void);

/** Initialize the rail subsystem for one level. */
void Rail_Init(void);

/** Destroy every rail on the rail list. */
void Rail_DeleteAll(void);

/** Find the nearest grindable rail segment for each skater holding grind. */
void Rail_Update(void);

/** Rail-node lookup entry: a node number and the lookup index of its predecessor. */
struct NodeSort {
    u16 nodeNum;
    u16 prevNodeIndex;
};

/** One rail: its first trigger node, type, world-space bounds and list links. */
struct CRail : CClass {
    s16 mStartNode;
    u16 mType;
    struct CVector mBBoxMin;
    struct CVector mBBoxMax;
    struct CRail *mpPrevious;
    struct CRail *mpNext;

#ifdef __cplusplus
    /** Build a rail by following the links from its first trigger node. */
    CRail(s32 node_index);
    /** Unlink this rail from the rail list. */
    ~CRail();
#endif
};

// Rail list and node lookup
extern CRail *RailList;
extern NodeSort *RailNodeLookup;
extern s32 TotalRailNodes;

#endif // RAIL_INC_H
