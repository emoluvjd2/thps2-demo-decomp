// RAIL.cpp -- Rail node queries, rail construction, and skater rail acquisition.

#include "TYPES.h"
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
#include "TRIGNODE.h"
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
Sint32 TotalRailNodes;

// Prototypes
Sint32 GetIndexOfNode(Uint16 node);
void SetupLookup(void);

// Functions

/**
 * Returns a node's rail flag word.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The stored rail flags, or zero when the node has no rail definition.
 */
Uint16 Rail_Flags(Uint16 Node)
{
    CVector Dummy;
    // The flag word follows the rotation angles. A value of -1 means absent.
    Sint16 *pRailDef = (Sint16 *)Trig_GetPosition(Dummy, Node);
    pRailDef += AngleWords;
    if (*pRailDef == -1)
        return 0;
    return (Uint16)*pRailDef;
}

/**
 * Returns a pointer to a node's rail flag word, so callers can modify it.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The mutable rail-flag word, or null when no definition is present.
 */
Uint16 *Rail_FlagsPointer(Uint16 Node)
{
    CVector Dummy;
    // Same lookup as Rail_Flags; -1 marks a node without a rail definition.
    Sint16 *pRailDef = (Sint16 *)Trig_GetPosition(Dummy, Node);
    pRailDef += AngleWords;
    if (*pRailDef == -1)
        return 0;
    return (Uint16 *)pRailDef;
}

/**
 * Check whether a node is rail terrain and is enabled for the active players.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return Nonzero when the node is rail terrain enabled for this player count.
 */
Sint32 Rail_IsRailNode(Uint16 Node)
{
    Uint16 type = *OffsetList[Node];
    if (type == RailNode || type == AssignedRailNode)
    {
        Uint32 flags = Rail_Flags(Node);
        Uint32 players =
            (flags & RAIL_PLAYER_FLAG_MASK) >> RAIL_PLAYER_FLAG_SHIFT;
        if (players == 0 || (players & GNumberOfPlayers))
            return 1;
    }
    return 0;
}

/**
 * Returns one of a node's trigger links.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @param Link  Zero-based link index.
 * @return The linked trigger-node identifier.
 */
Uint16 Rail_GetLink(Uint16 Node, Sint16 Link)
{
    Uint16 *links = Trig_GetLinksPointer(Node);
    return links[Link + 1];
}

/**
 * Returns how many trigger links a node has.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return Number of links stored on the trigger node.
 */
Uint16 Rail_NumLinks(Uint16 Node)
{
    Uint16 *links = Trig_GetLinksPointer(Node);
    return *links;
}

/**
 * Returns the next node along a rail: the last linked node that is an active,
 * enabled rail node.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The last enabled rail link, or zero when none exists.
 */
Uint16 Rail_NextNode(Uint16 Node)
{
    Uint16 Links = Rail_NumLinks(Node);
    Sint32 Link = 0;
    Sint32 NextRailNode;

    if (Links == 0)
    {
        return 0;
    }

    NextRailNode = 0;
    for (Link = 0; Link < Links; Link++)
    {
        Uint16 linkedNode = Rail_GetLink(Node, Link);

        if (Rail_IsRailNode(linkedNode))
        {
            if (!(Rail_Flags(linkedNode) & RAIL_DISABLED_FLAG))
            {
                NextRailNode = linkedNode;
            }
        }
    }

    return (Uint16)NextRailNode;
}

/**
 * Returns the previous node along a rail by searching every node for one whose
 * next node is `Node`.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The rail node whose next link reaches `Node`, or zero if absent.
 */
Uint16 Rail_PrevNode(Uint16 Node)
{
    Sint32 Prev;
    for (Prev = 1; Prev < NumNodes; Prev++)
    {
        if (Rail_IsRailNode(Prev))
        {
            if (Rail_NextNode(Prev) == Node)
            {
                return (Uint16)Prev;
            }
        }
    }
    return 0;
}

/**
 * Destroys the first rail that contains the given node.
 *
 * @param node  Index of the trigger node to search for.
 */
void Rail_KillRail(Sint32 node)
{
    CRail *pRail = RailList;
    while (pRail != 0)
    {
        Sint32 CurrentNode = pRail->mStartNode;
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
            Sint32 NextNode = Rail_NextNode(CurrentNode);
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
 * @param node  Index of the trigger node to find.
 * @return The 1-based lookup index, or 0 when the node is absent.
 */
Sint32 GetIndexOfNode(Uint16 node)
{
    if (node == 0)
        return 0;

    Sint32 r = 1;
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
 */
void SetupLookup(void)
{
    Uint16 r;
    Uint16 n;

    RailNodeLookup = (NodeSort *)Mem_New(RAIL_NODE_CAPACITY * sizeof(NodeSort), 1, 1);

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
        Sint32 next_r = GetIndexOfNode(Rail_NextNode(RailNodeLookup[r].nodeNum));
        if (next_r)
        {
            RailNodeLookup[next_r].prevNodeIndex = r;
        }
    }
}

/**
 * Normalize rail trigger nodes, build lookup links, and instantiate rail objects.
 */
void Rail_CreateRails(void)
{
    Sint32 total;
    Sint32 rail_num;

    M3dColij_FlushCache();

    total = NumNodes;
    for (Uint16 Node = 0; Node < total; Node++)
    {
        Sint16 *entry = OffsetList[Node];
        Sint16 type = *entry;
        if (type <= AssignedRailNode)
        {
            if (type >= RailNode)
            {
                *entry = RailNode;
                total = NumNodes;
            }
        }
    }

    rail_num = 1;
    SetupLookup();

    for (Uint16 Node = 0; Node < NumNodes; Node++)
    {
        Sint32 is_rail_node = Rail_IsRailNode(Node);
        Sint16 *entry = OffsetList[Node];
        if (*entry == RailNode)
        {
            if (is_rail_node)
            {
                Uint32 prevIndex =
                    RailNodeLookup[rail_num].prevNodeIndex;
                Uint16 Prev = RailNodeLookup[prevIndex].nodeNum;
                Uint16 First = Node;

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
            }
        }

        if (is_rail_node)
            rail_num++;
    }

    Mem_Delete(RailNodeLookup);
}

/**
 * Destroy each CRail instance and clear the global list head.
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
 */
void Rail_DeleteAll(void)
{
    CRail *pRail = RailList;
    while (pRail != 0)
    {
        CRail *pNext = pRail->mpNext;
        // The destructor unlinks this rail.
        delete pRail;
        pRail = pNext;
    }
}

/**
 * Builds a rail by following the linked trigger nodes from its first node.
 * Links the rail into RailList, records its type and bounding box, marks each
 * visited node as belonging to a rail, and disables spans that fail the
 * collision check.
 *
 * @param node_index  Index of the rail's first trigger node in OffsetList.
 */
CRail::CRail(Sint32 node_index)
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
    Sint32 CurrentNode = mStartNode;
    *OffsetList[CurrentNode] = AssignedRailNode;

    do
    {
        Uint16 NextNode;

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
            Sint32 temp;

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
                Sint32 leftside = line_info.pItem != 0;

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
                    // A missed raised probe marks this segment for disabling.
                    // The marker is only tested for null, never dereferenced.
                    line_info.pItem = (Item *)-1;
            }

            BulletCollisionCheck = 0;
            if (GenerateLevel && line_info.pItem != 0)
            {
                Uint16 *pFlags = Rail_FlagsPointer(NextNode);
                *pFlags |= RAIL_DISABLED_FLAG;
                return;
            }

            CurrentNode = NextNode;
        }
        *OffsetList[CurrentNode] = AssignedRailNode;
        NextNode = Rail_NextNode(CurrentNode);
    } while (CurrentNode != mStartNode);

}

/**
 * Unlinks the rail from RailList.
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
 */
void Rail_Update(void)
{
    Sint32 s;
    Sint32 t;
    Sint32 SkaterMin_vx;
    Sint32 SkaterMin_vy;
    Sint32 SkaterMin_vz;
    Sint32 SkaterMax_vx;
    Sint32 SkaterMax_vy;
    Sint32 SkaterMax_vz;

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
            Sint32 CurrentNode;
            Sint32 NextNode;
            Sint32 Dist;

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
                            Sint32 VelocityDotSegment;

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

                            Sint32 End = 0;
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
                                Sint32 temp;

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
                                Sint32 leftside;
                                Sint32 rightside;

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
