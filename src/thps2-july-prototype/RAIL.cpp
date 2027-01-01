// RAIL.cpp -- Rail node queries, rail construction, and skater rail acquisition.

#include "TYPES.h"
#include <LIMITS.H>
#include "RAIL.h"
#include "EDITORGLOBAL.h"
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
#include "M3DMATHS.h"
#include "CVECTOROPS.h"
#include "MECHLIST.h"

/** Nodes that the lookup table has room for. */
enum { MAX_RAIL_NODES = 2000 };

/** Fields of a node's rail flags, and distances around a rail, most of them in fixed point. */
enum {
    RAIL_PLAYER_FLAG_SHIFT = 4,
    RAIL_PLAYER_FLAG_MASK = 3 << RAIL_PLAYER_FLAG_SHIFT,
    RAIL_TYPE_MASK = 15,
    RAILFLAG_OFFATSTART = 1 << 6,
    RAIL_DISABLED_FLAG = 1 << 15,
    // Stands in place of the flags of a node that has none.
    RAIL_NO_DEFINITION = -1,
    RAIL_COLLISION_INSET = 10 << FRACBITS,
    RAIL_COLLISION_SHORT_HEIGHT = 15 << FRACBITS,
    RAIL_COLLISION_RAISE = 20 << FRACBITS,
    RAIL_COLLISION_HEIGHT = 30 << FRACBITS,
    // How near a skater has to be to be pulled to a rail, in whole units and in fixed point.
    SNAP_TO_RAIL_DIST = 100,
    RAIL_SNAP_DISTANCE = SNAP_TO_RAIL_DIST << FRACBITS,
    // Weight that the distance keeps for a rail exactly in line with the skater's path.
    RAIL_ALIGNED_WEIGHT = 50,
    // Distance to either side of a rail in which something in its way is looked for. Other
    // searches beside the rail reach twice, four times or half as far.
    RAIL_SIDE_REACH = 10,
    RAIL_NO_DISTANCE = 100000000
};

/** Rails of the level, and the lookup table while they are made. */
CRail *RailList = 0;
NodeSort *RailNodeLookup;
Sint32 TotalRailNodes;

Sint32 GetIndexOfNode(Uint16 node);
void SetupLookup(void);

/**
 * Returns a node's rail flag word.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The stored rail flags, or zero when the node has no rail definition.
 */
Uint16 Rail_Flags(Uint16 Node)
{
    CVector Dummy;
    Sint16 *pRailDef = (Sint16 *)Trig_GetPosition(Dummy, Node);
    if (*pRailDef == RAIL_NO_DEFINITION) return 0;
    return *pRailDef;
}

/**
 * Returns the kind of a rail.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The low four bits of the node's rail flag word.
 */
Sint32 Rail_Type(Uint16 Node)
{
    return Rail_Flags(Node) & RAIL_TYPE_MASK;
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
    Sint16 *pRailDef = (Sint16 *)Trig_GetPosition(Dummy, Node);
    if (*pRailDef == RAIL_NO_DEFINITION) return 0;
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
    if (type == RAILPOINT || type == RAILDEF)
    {
        Uint16 Flags = (Rail_Flags(Node) & RAIL_PLAYER_FLAG_MASK) >> RAIL_PLAYER_FLAG_SHIFT;
        if (Flags == 0 || (Flags & GNumberOfPlayers)) return 1;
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
    Uint16 *pLinks = Trig_GetLinksPointer(Node);
    return pLinks[Link + 1];
}

/**
 * Returns how many trigger links a node has.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return Number of links stored on the trigger node.
 */
Uint16 Rail_NumLinks(Uint16 Node)
{
    Uint16 *pLinks = Trig_GetLinksPointer(Node);
    return *pLinks;
}

/**
 * Returns the next node along a rail: the last linked node that is a rail node for
 * this number of players and not disabled.
 *
 * @param Node  Index of the trigger node in OffsetList.
 * @return The next node, or zero when there is none.
 */
Uint16 Rail_NextNode(Uint16 Node)
{
    Uint16 Links = Rail_NumLinks(Node);
    if (Links == 0) return 0;

    Sint32 NextRailNode = 0;
    for (Sint32 Link = 0; Link < Links; Link++)
    {
        Uint16 LinkedNode = Rail_GetLink(Node, Link);

        if (Rail_IsRailNode(LinkedNode))
        {
            Uint16 flags = Rail_Flags(LinkedNode);
            if (!(flags & RAIL_DISABLED_FLAG))
            {
                NextRailNode = LinkedNode;
            }
        }
    }

    return NextRailNode;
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
    for (Sint32 Prev = 1; Prev < NumNodes; Prev++)
    {
        if (Rail_IsRailNode(Prev))
        {
            if (Rail_NextNode(Prev) == Node)
            {
                return Prev;
            }
        }
    }
    return 0;
}

/**
 * Find the rail node before a given one by following the rail from its start.
 *
 * @param Node   Rail node to find the predecessor of.
 * @param Start  First node of the rail.
 * @return The node whose link leads to Node, or 0 when no node of the rail does.
 */
Uint16 Rail_PrevNodeQuick(Uint16 Node, Uint16 Start)
{
    Uint16 Prev = Start;
    do
    {
        Uint16 Next = Rail_NextNode(Prev);
        if (Next == Node) return Prev;
        Prev = Next;
        if (Prev == 0) return 0;
    } while (Prev != Start);
    return 0;
}

/**
 * Turn the first rail that contains the given node on or off.
 *
 * @param node    Index of the trigger node to search for.
 * @param active  1 to turn the rail on, 0 to turn it off.
 */
static void Rail_Active(Sint32 node, Sint32 active)
{
    for (CRail *pRail = RailList; pRail != 0; pRail = pRail->mpNext)
    {
        Sint32 CurrentNode = pRail->mStartNode;
        Sint32 NextNode;
        for (;;)
        {
            if (CurrentNode == node)
            {
                pRail->mActive = active;
                return;
            }
            NextNode = Rail_NextNode(CurrentNode);
            if (NextNode == 0) break;
            if (NextNode == pRail->mStartNode) break;
            CurrentNode = NextNode;
        }
    }
}

/**
 * Turn off the first rail that contains the given node.
 *
 * @param node  Index of the trigger node to search for.
 */
void Rail_KillRail(Sint32 node)
{
    Rail_Active(node, 0);
}

/**
 * Turn on the first rail that contains the given node.
 *
 * @param Node  Index of the trigger node to search for.
 */
void Rail_SwitchOn(Sint32 Node)
{
    Rail_Active(Node, 1);
}

/**
 * Finds a rail node's 1-based index in RailNodeLookup.
 *
 * @param node  Index of the trigger node to find.
 * @return The 1-based lookup index, or 0 when the node is absent.
 */
Sint32 GetIndexOfNode(Uint16 node)
{
    if (node == 0) return 0;

    for (Sint32 r = 1; r < TotalRailNodes; r++)
    {
        if (RailNodeLookup[r].nodeNum == node) return r;
    }
    return 0;
}

/**
 * Build the rail-node lookup table and record each rail node's previous index.
 */
void SetupLookup(void)
{
    Uint16 r;

    RailNodeLookup = (NodeSort *)Mem_New(MAX_RAIL_NODES * sizeof(NodeSort), BIGHEAP, 1);

    // Index zero means that a node has no rail link.
    r = 1;
    for (Uint16 n = 0; n < NumNodes; n++)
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
 * Make the rails of a level: free every rail node, build the lookup table, and
 * start a rail at each node that no rail has taken, after going back to the
 * rail's first node.
 */
void Rail_CreateRails(void)
{
    Uint16 Prev;
    Uint16 First;

    M3dColij_FlushCache();

    // No node is part of a rail yet.
    for (Uint16 Node = 0; Node < NumNodes; Node++)
    {
        switch (*OffsetList[Node])
        {
        case RAILPOINT:
        case RAILDEF: *OffsetList[Node] = RAILPOINT; break;
        }
    }

    Sint32 rail_num = 1;
    SetupLookup();

    for (Uint16 Node = 0; Node < NumNodes; Node++)
    {
        Sint32 is_rail_node = Rail_IsRailNode(Node);
        if (*OffsetList[Node] == RAILPOINT && is_rail_node)
        {
            Sint32 r = RailNodeLookup[rail_num].prevNodeIndex;
            Prev = RailNodeLookup[r].nodeNum;
            First = Node;

            for (;;)
            {
                if (Rail_Flags(First) & RAIL_DISABLED_FLAG) break;
                if (Prev == 0) break;

                r = RailNodeLookup[r].prevNodeIndex;
                First = Prev;
                Prev = RailNodeLookup[r].nodeNum;
                if (Prev == Node)
                {
                    First = Node;
                    break;
                }
            }

            new CRail(First);
        }

        if (is_rail_node) rail_num++;
    }

    Mem_Delete(RailNodeLookup);
}

/**
 * Start a level without rails; whatever is left on the list is destroyed.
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
 * Links the rail into RailList, records its type and bounding box, and marks
 * each visited node as belonging to a rail. In a park made by the player the
 * rail ends at the first span that is blocked or that nothing holds up.
 *
 * @param node_index  Index of the rail's first trigger node in OffsetList.
 */
CRail::CRail(Sint32 node_index)
{
    CVector NodePos;

    // Insert this rail at the head of the global doubly linked list.
    if (RailList != 0) RailList->mpPrevious = this;
    mpNext = RailList;
    mStartNode = node_index;
    mpPrevious = 0;
    RailList = this;

    // The rail type is the low four bits of the first node's flags.
    mType = Rail_Flags(mStartNode) & RAIL_TYPE_MASK;
    if (Rail_Flags(mStartNode) & RAILFLAG_OFFATSTART)
        mActive = 0;
    else
        mActive = 1;

    // Build a bounding box while marking every member node as processed.
    mBBoxMin.vx = mBBoxMin.vy = mBBoxMin.vz = INT_MAX;
    mBBoxMax.vx = mBBoxMax.vy = mBBoxMax.vz = INT_MIN;

    // The changed type keeps a node from becoming part of a second rail.
    Sint32 CurrentNode = mStartNode;
    *OffsetList[CurrentNode] = RAILDEF;

    do
    {
        Uint16 NextNode;

        Trig_GetPosition(NodePos, CurrentNode);
        if (NodePos.vx < mBBoxMin.vx) mBBoxMin.vx = NodePos.vx;
        if (NodePos.vy < mBBoxMin.vy) mBBoxMin.vy = NodePos.vy;
        if (NodePos.vz < mBBoxMin.vz) mBBoxMin.vz = NodePos.vz;
        if (NodePos.vx > mBBoxMax.vx) mBBoxMax.vx = NodePos.vx;
        if (NodePos.vy > mBBoxMax.vy) mBBoxMax.vy = NodePos.vy;
        if (NodePos.vz > mBBoxMax.vz) mBBoxMax.vz = NodePos.vz;

        NextNode = Rail_NextNode(CurrentNode);
        if (NextNode != 0)
        {
            CVector StartPos;
            CVector EndPos;
            CVector MidPos;
            CVector Stick;

            /*
             * In a park made by the player each rail span is checked against
             * the pieces around it; a span that fails has its end node disabled
             * through the high rail-flag bit, and the rail ends there.
             */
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
            Sint32 temp = Stick.vx;
            Stick.vx = Stick.vz;
            Stick.vz = -temp;
            Stick *= RAIL_SIDE_REACH;

            SLineInfo line_info;
            line_info.pItem = 0;
            BulletCollisionCheck = 1;
            BaddyCollisionCheck = 1;

            if (GEditedPark)
            {
                // Look across the rail in both directions, a quarter of the way along
                // the span and a little above it. Whatever is there blocks the span.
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
            }

            // Something close below on both sides blocks the span too; on one side it is
            // only a ledge.
            Sint32 leftside = 0;
            Sint32 rightside = 0;
            if (GEditedPark && line_info.pItem == 0)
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
                leftside = line_info.pItem != 0;

                line_info.StartCoords.vx = MidPos.vx + Stick.vx;
                line_info.StartCoords.vy = MidPos.vy;
                line_info.StartCoords.vz = MidPos.vz + Stick.vz;
                line_info.EndCoords.vx = line_info.StartCoords.vx;
                line_info.EndCoords.vy = MidPos.vy + RAIL_COLLISION_HEIGHT;
                line_info.EndCoords.vz = line_info.StartCoords.vz;
                M3dColij_InitLineInfo(&line_info);
                M3dZone_LineToItem(&line_info, 1);

                rightside = line_info.pItem != 0;

                if (rightside && !leftside) line_info.pItem = 0;
            }

            if (GEditedPark && line_info.pItem == 0)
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
                    // Nothing holds the rail up: a value that is no item marks the span as blocked.
                    line_info.pItem = (Item *)-1;
            }

            BulletCollisionCheck = 0;
            if (GEditedPark && line_info.pItem != 0)
            {
                Uint16 *pFlags = Rail_FlagsPointer(NextNode);
                *pFlags |= RAIL_DISABLED_FLAG;
                return;
            }

            CurrentNode = NextNode;
        }
        else
        {
            return;
        }
        *OffsetList[CurrentNode] = RAILDEF;
        // The loop looks this up again before it is used.
        NextNode = Rail_NextNode(CurrentNode);
    } while (CurrentNode != mStartNode);
}

/**
 * Unlinks the rail from RailList.
 */
CRail::~CRail()
{
    if (RailList == this) RailList = mpNext;
    if (mpPrevious != 0) mpPrevious->mpNext = mpNext;
    if (mpNext != 0) mpNext->mpPrevious = mpPrevious;
}

/**
 * Look for the rail a skater can grind next.  Only a skater who is holding the
 * grind button, is not on a rail or in a bail, and has let go of the button
 * since the last rail is considered.  Every segment near the skater's path is
 * weighed by its distance and by how well it lines up with the direction of
 * travel; the best one gives the rail direction, contact point and ledge side
 * needed by physics.
 *
 * @param pSkater  Skater to find a rail for.
 */
void Rail_Update(CBruce *pSkater)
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

    if (!pSkater->mPad->Triangle.Pressed)
    {
        pSkater->mRailInhibit = 0;
        return;
    }
    if (pSkater->mOnRail) return;
    if (pSkater->mInBail) return;
    if (pSkater->mRailInhibit) return;

    pSkater->mDistToCurrentRail = RAIL_NO_DISTANCE;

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

    for (CRail *pRail = RailList; pRail != 0; pRail = pRail->mpNext)
    {
        Sint32 CurrentNode;
        Sint32 NextNode;
        Sint32 Dist;

        if (!pRail->mActive) continue;

        if (SkaterMax_vx < pRail->mBBoxMin.vx || SkaterMin_vx > pRail->mBBoxMax.vx) continue;
        if (SkaterMax_vy < pRail->mBBoxMin.vy || SkaterMin_vy > pRail->mBBoxMax.vy) continue;
        if (SkaterMax_vz < pRail->mBBoxMin.vz || SkaterMin_vz > pRail->mBBoxMax.vz) continue;

        if (pSkater->mSameRailTimer > 0 && pSkater->mDontStickRail == pRail->mStartNode) continue;

        for (CurrentNode = pRail->mStartNode;; CurrentNode = NextNode)
        {
            NextNode = Rail_NextNode(CurrentNode);
            if (NextNode == 0) break;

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

            if (SkaterMax_vx >= SegMin.vx && SkaterMin_vx <= SegMax.vx && SkaterMax_vy >= SegMin.vy && SkaterMin_vy <= SegMax.vy && SkaterMax_vz >= SegMin.vz &&
                SkaterMin_vz <= SegMax.vz)
            {
                Dist = M3dUtils_LineLineClosestPoints(&pSkater->mOldPos, &pSkater->mPos, &SegFrom, &SegTo, &SkaterPos, &s, &RailPos, &t);

                // A rail that lines up with the skater's path counts as nearer.
                CVector VelNormal = pSkater->mVel;
                VelNormal.vy = 0;
                M3dUtils_NormaliseVector(&VelNormal);
                CVector FlatDir = SegTo - SegFrom;
                FlatDir.vy = 0;
                M3dUtils_NormaliseVector(&FlatDir);
                Sint32 dot = Abs(Mips_CVecDotProd(&FlatDir, &VelNormal));
                Sint32 SnapDist = Dist;
                Dist *= ONE + RAIL_ALIGNED_WEIGHT - dot;
                SnapDist = SnapDist * (2 * ONE - dot) / ONE;

                // On the ground only a rail below the skater counts.
                if (Dist < pSkater->mDistToCurrentRail &&
                    ((pSkater->mPhysicsState != PHYSICS_ON_GROUND && pSkater->mPhysicsState != PHYSICS_ON_INVISIBLE) || RailPos.vy > pSkater->mPos.vy))
                {
                    if (SnapDist > SNAP_TO_RAIL_DIST)
                    {
                        pSkater->mDistToCurrentRail = Dist;
                        pSkater->mStickToRail = 0;
                    }
                    else
                    {
                        CVector SegDir = SegTo - SegFrom;
                        CVector SkaterVel = pSkater->mVel;
                        Sint32 VelocityDotSegment;

                        M3dUtils_NormaliseVector(&SegDir);
                        VelocityDotSegment = Mips_CVecDotProd(&SegDir, &SkaterVel);

                        if (Abs(VelocityDotSegment) < ONE)
                        {
                            CVector SkaterVel = pSkater->mFront;
                            VelocityDotSegment = -Mips_CVecDotProd(&SegDir, &SkaterVel);
                        }

                        // A skater who has reached the end of the segment he goes to does not get
                        // onto the rail, and neither does one at the other end if the rail does
                        // not go on there.
                        Sint32 End = 0;
                        if (VelocityDotSegment <= 0)
                        {
                            pSkater->mRailDir = SegDir;
                            pSkater->mRail_Direction = 1;
                            if (RailPos == SegTo)
                            {
                                End = 1;
                                pSkater->mStickToRail = 0;
                            }
                            else if (RailPos == SegFrom)
                            {
                                if (Rail_PrevNode(CurrentNode) == 0) End = 1;
                            }
                        }
                        else
                        {
                            pSkater->mRailDir = -SegDir;
                            pSkater->mRail_Direction = -1;
                            if (RailPos == SegFrom)
                            {
                                End = 1;
                                pSkater->mStickToRail = 0;
                            }
                            else if (RailPos == SegTo)
                            {
                                if (Rail_NextNode(NextNode) == 0) End = 1;
                            }
                        }

                        if (!End)
                        {
                            pSkater->mDistToCurrentRail = Dist;
                            pSkater->mStickToRail = 1;
                            pSkater->mCurrentRailStart = pRail->mStartNode;
                            pSkater->mCurrentRailSegment = CurrentNode;
                            pSkater->mRailPos = RailPos;
                            pSkater->mRailType = Rail_Type(pSkater->mCurrentRailSegment);

                            /*
                             * Find out on which side of the rail there is a
                             * ledge, for the grind.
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
                            Stick *= RAIL_SIDE_REACH;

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
                            line_info.EndCoords.vy = MidPos.vy + RAIL_COLLISION_HEIGHT;
                            line_info.EndCoords.vz = line_info.StartCoords.vz;
                            M3dColij_InitLineInfo(&line_info);
                            M3dZone_LineToItem(&line_info, 1);
                            leftside = line_info.pItem != 0;

                            line_info.StartCoords.vx = MidPos.vx + Stick.vx;
                            line_info.StartCoords.vy = MidPos.vy;
                            line_info.StartCoords.vz = MidPos.vz + Stick.vz;
                            line_info.EndCoords.vx = line_info.StartCoords.vx;
                            line_info.EndCoords.vy = MidPos.vy + RAIL_COLLISION_HEIGHT;
                            line_info.EndCoords.vz = line_info.StartCoords.vz;
                            M3dColij_InitLineInfo(&line_info);
                            M3dZone_LineToItem(&line_info, 1);
                            rightside = line_info.pItem != 0;

                            if (leftside | rightside)
                            {
                                if (rightside) pSkater->mRail_LedgeType = RAIL_LEDGE_RIGHT;
                                if (leftside) pSkater->mRail_LedgeType = RAIL_LEDGE_LEFT;
                            }
                            else
                            {
                                Stick.vx /= 4;
                                Stick.vz /= 4;

                                line_info.StartCoords.vx = MidPos.vx - Stick.vx;
                                line_info.StartCoords.vy = MidPos.vy;
                                line_info.StartCoords.vz = MidPos.vz - Stick.vz;
                                line_info.EndCoords.vx = line_info.StartCoords.vx;
                                line_info.EndCoords.vy = MidPos.vy + RAIL_COLLISION_SHORT_HEIGHT;
                                line_info.EndCoords.vz = line_info.StartCoords.vz;
                                M3dColij_InitLineInfo(&line_info);
                                M3dZone_LineToItem(&line_info, 1);
                                leftside = line_info.pItem != 0;

                                line_info.StartCoords.vx = MidPos.vx + Stick.vx;
                                line_info.StartCoords.vy = MidPos.vy;
                                line_info.StartCoords.vz = MidPos.vz + Stick.vz;
                                line_info.EndCoords.vx = line_info.StartCoords.vx;
                                line_info.EndCoords.vy = MidPos.vy + RAIL_COLLISION_SHORT_HEIGHT;
                                line_info.EndCoords.vz = line_info.StartCoords.vz;
                                M3dColij_InitLineInfo(&line_info);
                                M3dZone_LineToItem(&line_info, 1);
                                rightside = line_info.pItem != 0;

                                if (leftside != rightside)
                                {
                                    if (rightside) pSkater->mRail_LedgeType = RAIL_LEDGE_RIGHT;
                                    if (leftside) pSkater->mRail_LedgeType = RAIL_LEDGE_LEFT;
                                }
                                else
                                {
                                    pSkater->mRail_LedgeType = RAIL_LEDGE_NONE;
                                }
                            }
                            BulletCollisionCheck = 0;
                        }
                    }
                }
            }
            if (NextNode == pRail->mStartNode) break;
        }
    }
}
