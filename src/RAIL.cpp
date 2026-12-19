// RAIL.cpp -- Rail node queries, rail construction, and skater rail acquisition.
// Object: RAIL.CPP, text 0x8005086C-0x800515EC

#include "RAIL.h"
#include "MAIN.h"
#include "MEM.h"
#include "M3DZONE.h"
#include "M3DUTILS.h"
#include "M3DCOLIJ.h"

// The skater body classes.
#include "CSUPER.h"
#include "CBRUCE.h"
#include "PAD.h"
#include "CAREER.h"
#include "TRIG.h"
#include "MIPS.h"
#include "CVECTOROPS.h"
#include "MECHLIST.h"

enum { RAIL_NODE_CAPACITY = 2000 };
enum {
    RAIL_PLAYER_FLAG_SHIFT = 4,
    RAIL_PLAYER_FLAG_MASK = 3 << RAIL_PLAYER_FLAG_SHIFT,
    RAIL_TYPE_MASK = 15,
    RAIL_DISABLED_FLAG = 1 << 15,
    RAIL_COORD_MAX = 2147483647,
    RAIL_COORD_MIN = -2147483647 - 1,
    RAIL_FIXED_ONE = 1 << 12,
    RAIL_COLLISION_INSET = 10 << 12,
    RAIL_COLLISION_SHORT_HEIGHT = 15 << 12,
    RAIL_COLLISION_RAISE = 20 << 12,
    RAIL_COLLISION_HEIGHT = 30 << 12,
    RAIL_SNAP_DISTANCE = 100 << 12
};

// Globals
CRail *RailList = 0;
NodeSort *RailNodeLookup;
int TotalRailNodes;

// Prototypes
int GetIndexOfNode(unsigned short node);
void SetupLookup(void);

// Functions

/**
 * Returns a node's rail flag word.
 *
 * Address:   0x8005086C
 * Rail_Flags(unsigned short)
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The stored rail flags, or zero when the node has no rail definition.
 */
unsigned short Rail_Flags(unsigned short Node)
{
    CVector Dummy;
    // The flag word is three shorts into the node's rail definition; -1 marks
    // a node without one.
    short *pRailDef = (short *)Trig_GetPosition(Dummy, Node);
    pRailDef += 3;
    if (*pRailDef == -1)
        return 0;
    return (unsigned short)*pRailDef;
}

/**
 * Returns a pointer to a node's rail flag word, so callers can modify it.
 *
 * Address:   0x800508A8
 * Rail_FlagsPointer(unsigned short)
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The mutable rail-flag word, or null when no definition is present.
 */
unsigned short *Rail_FlagsPointer(unsigned short Node)
{
    CVector Dummy;
    // Same lookup as Rail_Flags; -1 marks a node without a rail definition.
    short *pRailDef = (short *)Trig_GetPosition(Dummy, Node);
    pRailDef += 3;
    if (*pRailDef == -1)
        return 0;
    return (unsigned short *)pRailDef;
}

/**
 * Check whether a node is rail terrain and is enabled for the active players.
 *
 * Address:   0x800508E4
 * Rail_IsRailNode(unsigned short)
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return Nonzero when the node is rail terrain enabled for this player count.
 */
int Rail_IsRailNode(unsigned short Node)
{
    int result;
    short *entry = OffsetList[Node];
    int type = (unsigned short)*entry;
    if ((unsigned)(type - 10) < 2)
    {
        unsigned int flags = Rail_Flags(Node);
        unsigned int players =
            (flags & RAIL_PLAYER_FLAG_MASK) >> RAIL_PLAYER_FLAG_SHIFT;
        if (players == 0)
            goto active_rail;
        if (players & GNumberOfPlayers)
            goto active_rail;
        return 0;
    }
    else
    {
        result = 0;
    }
    return result;

active_rail:
    return 1;
}

/**
 * Returns one of a node's trigger links.
 *
 * Address:   0x80050964
 * Rail_GetLink(unsigned short, short)
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @param Link  Zero-based link index.
 * @return The linked trigger-node identifier.
 */
unsigned short Rail_GetLink(unsigned short Node, short Link)
{
    unsigned short *links = Trig_GetLinksPointer(Node);
    return links[Link + 1];
}

/**
 * Returns how many trigger links a node has.
 *
 * Address:   0x8005099C
 * Rail_NumLinks(unsigned short)
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return Number of links stored on the trigger node.
 */
unsigned short Rail_NumLinks(unsigned short Node)
{
    unsigned short *links = Trig_GetLinksPointer(Node);
    return *links;
}

/**
 * Returns the next node along a rail: the last linked node that is an active,
 * enabled rail node.
 *
 * Address:   0x800509C0
 * Rail_NextNode(unsigned short)
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The last enabled rail link, or zero when none exists.
 */
unsigned short Rail_NextNode(unsigned short Node)
{
    unsigned short Links = Rail_NumLinks(Node);
    int Link = 0;
    int NextRailNode;

    if (Links == 0)
    {
        return 0;
    }

    NextRailNode = 0;
    for (Link = 0; Link < Links; Link++)
    {
        unsigned short linkedNode = Rail_GetLink(Node, Link);

        if (Rail_IsRailNode(linkedNode))
        {
            if (!(Rail_Flags(linkedNode) & RAIL_DISABLED_FLAG))
            {
                NextRailNode = linkedNode;
            }
        }
    }

    return (unsigned short)NextRailNode;
}

/**
 * Returns the previous node along a rail by searching every node for one whose
 * next node is `Node`.
 *
 * Address:   0x80050A74
 * Rail_PrevNode(unsigned short)
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The rail node whose next link reaches `Node`, or zero if absent.
 */
unsigned short Rail_PrevNode(unsigned short Node)
{
    int Prev;
    for (Prev = 1; Prev < NumNodes; Prev++)
    {
        if (Rail_IsRailNode(Prev))
        {
            if (Rail_NextNode(Prev) == Node)
            {
                return (unsigned short)Prev;
            }
        }
    }
    return 0;
}

/**
 * Destroys the first rail that contains the given node.
 *
 * Address:   0x80050AF8
 * Rail_KillRail(int)
 *
 * @param node  Index of the trigger node to search for.
 */
void Rail_KillRail(int node)
{
    CRail *pRail = RailList;
    while (pRail != 0)
    {
        int CurrentNode = pRail->mStartNode;
        for (;;)
        {
            if (CurrentNode == node)
            {
                // This rail contains the node: destroy the whole rail.
                if (pRail != 0)
                {
                    delete pRail;
                }
                return;
            }
            int NextNode = Rail_NextNode(CurrentNode);
            if (NextNode == 0)
                break;
            if (NextNode == pRail->mStartNode)
                break;
            CurrentNode = NextNode;
        }
        pRail = pRail->mpNext;
    }
}

/**
 * Finds a rail node's 1-based index in RailNodeLookup.
 *
 * Address:   0x80050B98
 * GetIndexOfNode(unsigned short)
 *
 * @param node  Index of the trigger node to find.
 * @return The 1-based lookup index, or 0 when the node is absent.
 */
int GetIndexOfNode(unsigned short node)
{
    if (node == 0)
        return 0;

    int r = 1;
    if (r < TotalRailNodes)
    {
        NodeSort *pNode = RailNodeLookup + 1;
        do
        {
            if (pNode->nodeNum == node)
                return r;
            r++;
            pNode++;
        } while (r < TotalRailNodes);
    }
    return 0;
}

/**
 * Build the rail-node lookup table and record each rail node's previous index.
 *
 * Address:   0x80050BFC
 * SetupLookup(void)
 */
void SetupLookup(void)
{
    unsigned short r;
    unsigned short n;

    RailNodeLookup = static_cast<NodeSort *>(
        Mem_New(RAIL_NODE_CAPACITY * sizeof(NodeSort), 1, 1));

    // Index zero means that a node has no rail link.
    r = 1;
    for (n = 0; n < NumNodes; n++)
    {
        if (Rail_IsRailNode(n))
        {
            RailNodeLookup[r].nodeNum = n;
            RailNodeLookup[r].prevNodeIndex = 0;
            r++;
        }
    }
    TotalRailNodes = r;
    RailNodeLookup[0].nodeNum = 0;

    for (r = 1; r < TotalRailNodes; r++)
    {
        int next_r = GetIndexOfNode(Rail_NextNode(RailNodeLookup[r].nodeNum));
        if (next_r)
        {
            RailNodeLookup[next_r].prevNodeIndex = r;
        }
    }
}

/**
 * Normalize rail trigger nodes, build lookup links, and instantiate rail objects.
 *
 * Address:   0x80050CF8
 * Rail_CreateRails(void)
 */
void Rail_CreateRails(void)
{
    int total;
    int rail_num;

    M3dColij_FlushCache();

    total = NumNodes;
    if (NumNodes > 0)
    {
        unsigned short Node = 0;
        do
        {
            short *entry = OffsetList[Node];
            short type = *entry;
            if (type < 12)
            {
                if (type > 9)
                {
                    *entry = 10;
                    total = NumNodes;
                }
            }
            Node++;
        } while (Node < total);
    }

    rail_num = 1;
    SetupLookup();

    unsigned short Node = 0;
    if (NumNodes > 0)
    {
        do
        {
            int is_rail_node = Rail_IsRailNode(Node);
            short *entry = OffsetList[Node];
            if (*entry == 10)
            {
                if (is_rail_node)
                {
                    unsigned int prevIndex =
                        RailNodeLookup[rail_num].prevNodeIndex;
                    unsigned short Prev = RailNodeLookup[prevIndex].nodeNum;
                    unsigned short First = Node;

                    for (;;)
                    {
                        if (Rail_Flags(First) & RAIL_DISABLED_FLAG)
                            break;
                        if (Prev == 0)
                            break;

                        prevIndex = RailNodeLookup[prevIndex].prevNodeIndex;
                        First = Prev;
                        Prev = RailNodeLookup[prevIndex].nodeNum;
                        if (Prev == Node)
                        {
                            First = Node;
                            break;
                        }
                    }

                    new CRail(First);
                    goto next_node;
                }
            }
            else
            {
next_node:
                if (is_rail_node)
                {
                    rail_num++;
                }
            }

            Node++;
        } while (Node < NumNodes);
    }

    Mem_Delete(RailNodeLookup);
}

/**
 * Destroy each CRail instance and clear the global list head.
 *
 * Address:   0x80050EC4
 * Rail_Init(void)
 */
void Rail_Init(void)
{
    while (RailList != 0)
    {
        delete RailList;
    }
    RailList = 0;
}

/**
 * Destroys every rail on the rail list.
 *
 * Address:   0x80050F0C
 * Rail_DeleteAll(void)
 */
void Rail_DeleteAll(void)
{
    CRail *pRail = RailList;
    if (pRail != 0)
    {
        do
        {
            CRail *pNext = pRail->mpNext;
            // pNext was read first because destroying a rail unlinks it.
            if (pRail != 0)
            {
                delete pRail;
            }
            pRail = pNext;
        } while (pRail != 0);
    }
}

/**
 * Builds a rail by following the linked trigger nodes from its first node.
 * Links the rail into RailList, records its type and bounding box, marks each
 * visited node as belonging to a rail, and disables spans that fail the
 * collision check.
 *
 * Address:   0x80050F60
 * CRail::CRail(int)
 *
 * @param node_index  Index of the rail's first trigger node in OffsetList.
 */
CRail::CRail(int node_index)
{
    CVector NodePos;

    // Insert this rail at the head of the global doubly linked list.
    CRail *head = RailList;
    if (head != 0)
        head->mpPrevious = this;
    mStartNode = node_index;
    mpNext = head;
    mpPrevious = 0;
    RailList = this;

    // The rail type is the low four bits of the first node's flags.
    mType = Rail_Flags(mStartNode) & RAIL_TYPE_MASK;

    // Build a bounding box while marking every member node as processed.
    mBBoxMin.vx = mBBoxMin.vy = mBBoxMin.vz = RAIL_COORD_MAX;
    mBBoxMax.vx = mBBoxMax.vy = mBBoxMax.vz = RAIL_COORD_MIN;

    // Node type 11 marks a rail node already assigned to a rail; type 10 is
    // an unassigned one (see Rail_CreateRails).
    int CurrentNode = mStartNode;
    *OffsetList[CurrentNode] = 11;

    do
    {
        unsigned short NextNode;

        Trig_GetPosition(NodePos, CurrentNode);
        if (NodePos.vx < mBBoxMin.vx)
            mBBoxMin.vx = NodePos.vx;
        if (NodePos.vy < mBBoxMin.vy)
            mBBoxMin.vy = NodePos.vy;
        if (NodePos.vz < mBBoxMin.vz)
            mBBoxMin.vz = NodePos.vz;
        if (NodePos.vx > mBBoxMax.vx)
            mBBoxMax.vx = NodePos.vx;
        if (NodePos.vy > mBBoxMax.vy)
            mBBoxMax.vy = NodePos.vy;
        if (NodePos.vz > mBBoxMax.vz)
            mBBoxMax.vz = NodePos.vz;

        NextNode = Rail_NextNode(CurrentNode);
        if (NextNode == 0)
            return;

        {
            /*
             * In a generated level each rail span is checked against level
             * collision; a span that fails has its end node disabled through
             * the high rail-flag bit, and the rail ends there.
             */
            CVector StartPos;
            CVector EndPos;
            CVector MidPos;
            CVector Stick;
            int temp;

            Trig_GetPosition(StartPos, CurrentNode);
            Trig_GetPosition(EndPos, NextNode);

            MidPos = StartPos + EndPos;
            MidPos /= 2;
            MidPos -= StartPos;
            MidPos /= 2;
            MidPos += StartPos;
            MidPos.vy -= RAIL_COLLISION_INSET;

            Stick = EndPos - StartPos;
            Stick.vy = 0;
            M3dUtils_NormaliseVector(&Stick);
            temp = Stick.vx;
            Stick.vx = Stick.vz;
            Stick.vz = -temp;
            Stick *= 10;

            SLineInfo line_info;
            line_info.pItem = 0;
            BulletCollisionCheck = 1;
            BaddyCollisionCheck = 1;

            if (GenerateLevel)
            {
                // Probe across the span's midpoint, perpendicular to the rail;
                // if nothing is hit, probe again in the opposite direction.
                SLineInfo *pLine = &line_info;
                line_info.StartCoords.vx = MidPos.vx + Stick.vx;
                line_info.StartCoords.vy = MidPos.vy;
                line_info.StartCoords.vz = MidPos.vz + Stick.vz;
                line_info.EndCoords.vx = MidPos.vx - Stick.vx;
                line_info.EndCoords.vy = MidPos.vy;
                line_info.EndCoords.vz = MidPos.vz - Stick.vz;
                M3dColij_InitLineInfo(pLine);
                M3dZone_LineToItem(pLine, 1);

                if (line_info.pItem == 0)
                {
                    line_info.StartCoords.vx = MidPos.vx - Stick.vx;
                    line_info.StartCoords.vy = MidPos.vy;
                    line_info.StartCoords.vz = MidPos.vz - Stick.vz;
                    line_info.EndCoords.vx = MidPos.vx + Stick.vx;
                    line_info.EndCoords.vy = MidPos.vy;
                    line_info.EndCoords.vz = MidPos.vz + Stick.vz;
                    M3dColij_InitLineInfo(pLine);
                    M3dZone_LineToItem(pLine, 1);
                }
                pLine = 0;
            }

            if (GenerateLevel && line_info.pItem == 0)
            {
                Stick.vx *= 2;
                Stick.vz *= 2;

                line_info.StartCoords.vx = MidPos.vx - Stick.vx;
                line_info.StartCoords.vy = MidPos.vy;
                line_info.StartCoords.vz = MidPos.vz - Stick.vz;
                line_info.EndCoords.vx = line_info.StartCoords.vx;
                line_info.EndCoords.vy = MidPos.vy + RAIL_COLLISION_HEIGHT;
                line_info.EndCoords.vz = line_info.StartCoords.vz;
                M3dColij_InitLineInfo(&line_info);
                M3dZone_LineToItem(&line_info, 1);
                int leftside = line_info.pItem != 0;

                line_info.StartCoords.vx = MidPos.vx + Stick.vx;
                line_info.StartCoords.vy = MidPos.vy;
                line_info.StartCoords.vz = MidPos.vz + Stick.vz;
                line_info.EndCoords.vx = line_info.StartCoords.vx;
                line_info.EndCoords.vy = MidPos.vy + RAIL_COLLISION_HEIGHT;
                line_info.EndCoords.vz = line_info.StartCoords.vz;
                M3dColij_InitLineInfo(&line_info);
                M3dZone_LineToItem(&line_info, 1);

                if (line_info.pItem != 0 && !leftside)
                    line_info.pItem = 0;
            }

            if (GenerateLevel && line_info.pItem == 0)
            {
                Stick.vx *= 2;
                Stick.vz *= 2;
                MidPos.vy += RAIL_COLLISION_RAISE;
                line_info.StartCoords.vx = MidPos.vx + Stick.vx;
                line_info.StartCoords.vy = MidPos.vy;
                line_info.StartCoords.vz = MidPos.vz + Stick.vz;
                line_info.EndCoords.vx = MidPos.vx - Stick.vx;
                line_info.EndCoords.vy = MidPos.vy;
                line_info.EndCoords.vz = MidPos.vz - Stick.vz;
                M3dColij_InitLineInfo(&line_info);
                M3dZone_LineToItem(&line_info, 1);

                if (line_info.pItem == 0)
                {
                    line_info.StartCoords.vx = MidPos.vx - Stick.vx;
                    line_info.StartCoords.vy = MidPos.vy;
                    line_info.StartCoords.vz = MidPos.vz - Stick.vz;
                    line_info.EndCoords.vx = MidPos.vx + Stick.vx;
                    line_info.EndCoords.vy = MidPos.vy;
                    line_info.EndCoords.vz = MidPos.vz + Stick.vz;
                    M3dColij_InitLineInfo(&line_info);
                    M3dZone_LineToItem(&line_info, 1);
                }

                if (line_info.pItem != 0)
                    line_info.pItem = 0;
                else
                    line_info.pItem = (void *)-1;
            }

            BulletCollisionCheck = 0;
            if (GenerateLevel && line_info.pItem != 0)
            {
                unsigned short *pFlags = Rail_FlagsPointer(NextNode);
                *pFlags |= RAIL_DISABLED_FLAG;
                return;
            }

            CurrentNode = NextNode;
        }
        *OffsetList[CurrentNode] = 11;
        NextNode = Rail_NextNode(CurrentNode);
    } while (CurrentNode != mStartNode);

}

/**
 * Unlinks the rail from RailList.
 *
 * Address:   0x80051568
 * CRail::~CRail()
 */
CRail::~CRail()
{
    CRail *head = RailList;
    if (head == this)
    {
        RailList = mpNext;
    }
    {
        CRail *previous = mpPrevious;
        if (previous != 0)
        {
            previous->mpNext = mpNext;
        }
    }
    {
        CRail *next = mpNext;
        if (next != 0)
        {
            next->mpPrevious = mpPrevious;
        }
    }
}

/**
 * Finds the closest eligible rail segment for every skater holding the grind
 * button and records the rail direction, contact point, and ledge side needed
 * by physics.
 *
 * Address:   0x800515EC
 * Rail_Update(void)
 */
void Rail_Update(void)
{
    int s;
    int t;
    int SkaterMin_vx;
    int SkaterMin_vy;
    int SkaterMin_vz;
    int SkaterMax_vx;
    int SkaterMax_vy;
    int SkaterMax_vz;

    CVector SegMin;
    CVector SegMax;
    CVector SegFrom;
    CVector SegTo;
    CVector SkaterPos;
    CVector RailPos;

    // Multiple players share MechList, so inspect every skater body.
    for (CBody *MLCopy = MechList; MLCopy != 0;
         MLCopy = (CBody *)MLCopy->mNextItem)
    {
        CBruce *pSkater = (CBruce *)MLCopy;

        if (!pSkater->mPad->Triangle.Pressed)
        {
            pSkater->mRailInhibit = 0;
            continue;
        }
        if (pSkater->mOnRail)
            continue;
        if (pSkater->mInBail)
            continue;
        if (pSkater->mRailInhibit)
            continue;

        SkaterMin_vx = pSkater->mOldPos.vx;
        SkaterMin_vy = pSkater->mOldPos.vy;
        SkaterMin_vz = pSkater->mOldPos.vz;
        SkaterMax_vx = pSkater->mPos.vx;
        SkaterMax_vy = pSkater->mPos.vy;
        SkaterMax_vz = pSkater->mPos.vz;

        if (SkaterMin_vx > SkaterMax_vx)
        {
            t = SkaterMin_vx;
            SkaterMin_vx = SkaterMax_vx;
            SkaterMax_vx = t;
        }
        if (SkaterMin_vy > SkaterMax_vy)
        {
            t = SkaterMin_vy;
            SkaterMin_vy = SkaterMax_vy;
            SkaterMax_vy = t;
        }
        if (SkaterMin_vz > SkaterMax_vz)
        {
            t = SkaterMin_vz;
            SkaterMin_vz = SkaterMax_vz;
            SkaterMax_vz = t;
        }

        // Expand the swept skater box by the 100-unit rail snap distance.
        SkaterMin_vx -= RAIL_SNAP_DISTANCE;
        SkaterMax_vx += RAIL_SNAP_DISTANCE;
        SkaterMin_vy -= RAIL_SNAP_DISTANCE;
        SkaterMax_vy += RAIL_SNAP_DISTANCE;
        SkaterMin_vz -= RAIL_SNAP_DISTANCE;
        SkaterMax_vz += RAIL_SNAP_DISTANCE;

        for (CRail *pRail = RailList; pRail != 0;
             pRail = pRail->mpNext)
        {
            int CurrentNode;
            int NextNode;
            int Dist;

            if (SkaterMax_vx < pRail->mBBoxMin.vx ||
                SkaterMin_vx > pRail->mBBoxMax.vx)
                continue;
            if (SkaterMax_vy < pRail->mBBoxMin.vy ||
                SkaterMin_vy > pRail->mBBoxMax.vy)
                continue;
            if (SkaterMax_vz < pRail->mBBoxMin.vz ||
                SkaterMin_vz > pRail->mBBoxMax.vz)
                continue;

            if (pSkater->mSameRailTimer > 0 &&
                pSkater->mDontStickRail == pRail->mStartNode)
                continue;

            for (CurrentNode = pRail->mStartNode;;
                 CurrentNode = NextNode)
            {
                NextNode = Rail_NextNode(CurrentNode);
                if (NextNode == 0)
                    break;

                Trig_GetPosition(SegFrom, CurrentNode);
                Trig_GetPosition(SegTo, NextNode);
                SegMin = SegFrom;
                SegMax = SegTo;

                if (SegMin.vx > SegMax.vx)
                {
                    t = SegMin.vx;
                    SegMin.vx = SegMax.vx;
                    SegMax.vx = t;
                }
                if (SegMin.vy > SegMax.vy)
                {
                    t = SegMin.vy;
                    SegMin.vy = SegMax.vy;
                    SegMax.vy = t;
                }
                if (SegMin.vz > SegMax.vz)
                {
                    t = SegMin.vz;
                    SegMin.vz = SegMax.vz;
                    SegMax.vz = t;
                }

                if (SkaterMax_vx >= SegMin.vx &&
                    SkaterMin_vx <= SegMax.vx &&
                    SkaterMax_vy >= SegMin.vy &&
                    SkaterMin_vy <= SegMax.vy &&
                    SkaterMax_vz >= SegMin.vz &&
                    SkaterMin_vz <= SegMax.vz)
                {
                    Dist = M3dUtils_LineLineClosestPoints(
                        &pSkater->mOldPos,
                        &pSkater->mPos,
                        &SegFrom, &SegTo, &SkaterPos, &s, &RailPos, &t);

                    if (Dist < pSkater->mDistToCurrentRail)
                    {
                        if ((pSkater->mPhysicsState !=
                                 PHYSICS_ON_GROUND &&
                             pSkater->mPhysicsState !=
                                 PHYSICS_ON_INVISIBLE) ||
                            RailPos.vy >= pSkater->mPos.vy)
                        {
                            CVector SegDir = SegTo - SegFrom;
                            CVector SkaterVel;
                            int VelocityDotSegment;

                            SkaterVel = pSkater->mVel;
                            M3dUtils_NormaliseVector(&SegDir);
                            VelocityDotSegment =
                                Mips_CVecDotProd(&SegDir, &SkaterVel);

                            // Branch-free absolute value of the fixed-point dot product.
                            if (((VelocityDotSegment ^
                                  (VelocityDotSegment >> 31)) -
                                 (VelocityDotSegment >> 31)) < RAIL_FIXED_ONE)
                            {
                                CVector SkaterVel = pSkater->mFront;
                                VelocityDotSegment =
                                    -Mips_CVecDotProd(&SegDir, &SkaterVel);
                            }

                            int End = 0;
                            if (VelocityDotSegment >= 0)
                            {
                                pSkater->mRailDir = SegDir;
                                pSkater->mRail_Direction = 1;
                                if (RailPos == SegTo)
                                {
                                    End = 1;
                                }
                            }
                            else
                            {
                                pSkater->mRailDir = -SegDir;
                                pSkater->mRail_Direction = -1;
                                if (RailPos == SegFrom)
                                {
                                    End = 1;
                                }
                            }

                            if (!End)
                            {
                                pSkater->mDistToCurrentRail = Dist;
                                pSkater->mStickToRail = 1;
                                pSkater->mCurrentRailStart = pRail->mStartNode;
                                pSkater->mCurrentRailSegment = CurrentNode;
                                pSkater->mRailPos = RailPos;
                                pSkater->mRailType = pRail->mType;

                                /*
                                 * Classify which side of the rail has supporting
                                 * collision so the grind animation can face the ledge.
                                 */
                                CVector StartPos;
                                CVector EndPos;
                                CVector MidPos;
                                CVector Stick;
                                int temp;

                                Trig_GetPosition(StartPos, CurrentNode);
                                Trig_GetPosition(EndPos, NextNode);
                                MidPos = StartPos + EndPos;
                                MidPos /= 2;
                                MidPos -= StartPos;
                                MidPos /= 2;
                                MidPos += StartPos;
                                MidPos.vy -= RAIL_COLLISION_INSET;

                                Stick = EndPos - StartPos;
                                Stick.vy = 0;
                                M3dUtils_NormaliseVector(&Stick);
                                temp = Stick.vx;
                                Stick.vx = Stick.vz;
                                Stick.vz = -temp;
                                Stick *= 10;

                                SLineInfo line_info;
                                int leftside;
                                int rightside;

                                line_info.pItem = 0;
                                BulletCollisionCheck = 1;
                                Stick.vx *= 2;
                                Stick.vz *= 2;

                                line_info.StartCoords.vx = MidPos.vx - Stick.vx;
                                line_info.StartCoords.vy = MidPos.vy;
                                line_info.StartCoords.vz = MidPos.vz - Stick.vz;
                                line_info.EndCoords.vx = line_info.StartCoords.vx;
                                line_info.EndCoords.vy =
                                    MidPos.vy + RAIL_COLLISION_HEIGHT;
                                line_info.EndCoords.vz = line_info.StartCoords.vz;
                                M3dColij_InitLineInfo(&line_info);
                                M3dZone_LineToItem(&line_info, 1);
                                leftside = line_info.pItem != 0;

                                line_info.StartCoords.vx = MidPos.vx + Stick.vx;
                                line_info.StartCoords.vy = MidPos.vy;
                                line_info.StartCoords.vz = MidPos.vz + Stick.vz;
                                line_info.EndCoords.vx = line_info.StartCoords.vx;
                                line_info.EndCoords.vy =
                                    MidPos.vy + RAIL_COLLISION_HEIGHT;
                                line_info.EndCoords.vz = line_info.StartCoords.vz;
                                M3dColij_InitLineInfo(&line_info);
                                M3dZone_LineToItem(&line_info, 1);
                                rightside = line_info.pItem != 0;

                                if (leftside | rightside)
                                {
                                    if (rightside)
                                        pSkater->mRail_LedgeType = 2;
                                    if (leftside)
                                        pSkater->mRail_LedgeType = 1;
                                }
                                else
                                {
                                    Stick.vx /= 4;
                                    Stick.vz /= 4;

                                    line_info.StartCoords.vx = MidPos.vx - Stick.vx;
                                    line_info.StartCoords.vy = MidPos.vy;
                                    line_info.StartCoords.vz = MidPos.vz - Stick.vz;
                                    line_info.EndCoords.vx = line_info.StartCoords.vx;
                                    line_info.EndCoords.vy =
                                        MidPos.vy + RAIL_COLLISION_SHORT_HEIGHT;
                                    line_info.EndCoords.vz = line_info.StartCoords.vz;
                                    M3dColij_InitLineInfo(&line_info);
                                    M3dZone_LineToItem(&line_info, 1);
                                    leftside = line_info.pItem != 0;

                                    line_info.StartCoords.vx = MidPos.vx + Stick.vx;
                                    line_info.StartCoords.vy = MidPos.vy;
                                    line_info.StartCoords.vz = MidPos.vz + Stick.vz;
                                    line_info.EndCoords.vx = line_info.StartCoords.vx;
                                    line_info.EndCoords.vy =
                                        MidPos.vy + RAIL_COLLISION_SHORT_HEIGHT;
                                    line_info.EndCoords.vz = line_info.StartCoords.vz;
                                    M3dColij_InitLineInfo(&line_info);
                                    M3dZone_LineToItem(&line_info, 1);
                                    rightside = line_info.pItem != 0;

                                    if (leftside != rightside)
                                    {
                                        if (rightside)
                                            pSkater->mRail_LedgeType =
                                                2;
                                        if (leftside)
                                            pSkater->mRail_LedgeType =
                                                1;
                                    }
                                    else
                                    {
                                        pSkater->mRail_LedgeType = 0;
                                    }
                                }
                                BulletCollisionCheck = 0;
                            }
                        }
                    }
                }
                if (NextNode == pRail->mStartNode)
                    break;
            }
        }
    }
}
