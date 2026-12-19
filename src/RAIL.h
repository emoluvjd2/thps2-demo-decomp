// Header for RAIL.cpp
#ifndef RAIL_INC_H
#define RAIL_INC_H

#include "globals.h"

// Level-generation flag and trigger-node tables
#include "GENERATELEVEL.h"
#include "TRIGSTATE.h"

/** Return whether one trigger node carries rail data. */
int Rail_IsRailNode(unsigned short node);

/** Return one indexed link from a rail node. */
unsigned short Rail_GetLink(unsigned short node, short link);

/** Return the number of links stored on one rail node. */
unsigned short Rail_NumLinks(unsigned short node);

/** Return the last enabled rail link, or zero when none exists. */
unsigned short Rail_NextNode(unsigned short node);

/** Return the rail node whose next link reaches the requested node. */
unsigned short Rail_PrevNode(unsigned short node);

/** Destroy the first rail that contains the requested node. */
void Rail_KillRail(int node);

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
    unsigned short nodeNum;
    unsigned short prevNodeIndex;
};

/** One rail: its first trigger node, type, world-space bounds and list links. */
struct CRail : CClass {
    short mStartNode;
    unsigned short mType;
    struct CVector mBBoxMin;
    struct CVector mBBoxMax;
    struct CRail *mpPrevious;
    struct CRail *mpNext;

#ifdef __cplusplus
    /** Build a rail by following the links from its first trigger node. */
    CRail(int node_index);
    /** Unlink this rail from the rail list. */
    ~CRail();
#endif
};

// Rail list and node lookup
extern CRail *RailList;              // 0x800DA524
extern NodeSort *RailNodeLookup;     // 0x800DA548
extern int TotalRailNodes;           // 0x800DA54C

#endif // RAIL_INC_H
