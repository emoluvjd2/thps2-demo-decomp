// FAKENODE.cpp -- Trigger nodes made by the park editor.

#include "FAKENODE.h"

#include "ANGLE.h"
#include "EDITORGLOBAL.h"
#include "LEVELGENERATOR.h"
#include "RAILPOINT.h"
#include "TRIG.h"
#include "TRIGNODE.h"
#include <STDIO.H>

/** Bytes that each kind of node needs at most. */
enum { RestartNodeSize = 32, RailNodeSize = 32, TerminatorNodeSize = 2, TrickobNodeSize = 12 };

/** A restart is in the middle of its square and a little above it. */
enum { HalfGridCellWidth = 170, RestartHeight = 10 };

/** What follows the links of a restart. */
struct SRestartPlace
{
    Vector Position;
    SVector Angles;
    char Name[6];
};

/** Write a 32-bit number into a node, which is made of halfwords. */
static inline void WriteWord(Sint16 *pOut, Sint32 value)
{
    *(Sint32 *)pOut = value;
}

/** Start a node that is empty and not in a list. */
FakeNode::FakeNode()
{
    mSize = 0;
    Next = 0;
}

/** Return the most room the node can need. */
Sint32 FakeNode::GetSize()
{
    return mSize;
}

/** Remember a restart.  Its place is in squares of the park. */
FakeRestartNode::FakeRestartNode(Sint32 x, Sint32 y, Sint32 z, Sint32 rot, Sint32 player)
{
    mX = x;
    mY = y;
    mZ = z;
    mRot = rot;
    mPlayerNum = player;
    mSize = RestartNodeSize;
}

/** Write the place and its name. */
Sint32 FakeRestartNode::GenerateData(void *buf)
{
    Sint16 *pStart = (Sint16 *)buf;
    Sint16 *pOut = pStart + NodeHeaderWords;

    pStart[0] = RESTART;
    pStart[1] = 0;
    if ((Uint32)pOut & 3)
    {
        pOut++;
    }
    printf("restart point at %d,%d,%d,%d\n", mX, mY, mZ, mRot);

    Sint32 x = ((-GridSizeX >> 1) + mX) * LevelGenerator::GridCellWidth + HalfGridCellWidth;
    Sint32 y = -mY * LevelGenerator::GridCellHeight - RestartHeight;
    Sint32 z = ((GridSizeZ >> 1) - mZ) * LevelGenerator::GridCellWidth - HalfGridCellWidth;
    SRestartPlace *pPlace = (SRestartPlace *)pOut;
    pPlace->Position.Set(x, y, z);
    pPlace->Angles.vx = 0;
    pPlace->Angles.vy = (~mRot << 10) & AngleMask;
    pPlace->Angles.vz = 0;

    char *pName = pPlace->Name;
    Sint32 nameSize;
    if (mPlayerNum == 0)
    {
        sprintf(pName, "ack");
        nameSize = 4;
    }
    else
    {
        sprintf(pName, "RE_2P");
        nameSize = 6;
    }

    pOut = (Sint16 *)(pName + nameSize);
    *pOut++ = ENDCOMMANDLIST;

    Sint32 used = (pOut - pStart) * 2;
    mWaste = mSize - used;
    return used;
}

/** Make a node for one point of a rail. */
FakeRailNode::FakeRailNode(RailPoint *pPoint)
{
    mpPoint = pPoint;
    mSize = RailNodeSize;
}

/** Set the nodes the point is linked to, or NoLink. */
void FakeRailNode::SetLinks(Sint32 next_node, Sint32 trick_ob_node)
{
    mNextNode = next_node;
    mTrickobNode = trick_ob_node;
    mNumLinks = next_node != NoLink;
    mNumLinks += trick_ob_node != NoLink;
}

/** Write the links, the position and the material of the point. */
Sint32 FakeRailNode::GenerateData(void *buf)
{
    Sint16 *pOut = (Sint16 *)buf;
    Sint32 n = NodeHeaderWords;

    pOut[0] = RAILPOINT;
    pOut[1] = mNumLinks;
    if (mNextNode != NoLink)
    {
        pOut[n++] = mNextNode;
    }
    if (mTrickobNode != NoLink)
    {
        pOut[n++] = mTrickobNode;
    }

    mPad = ((Uint32)pOut & 3) != 0;
    mPad = (mPad + mNumLinks) & 1;
    if (mPad)
    {
        n++;
    }

    WriteWord(&pOut[n], mpPoint->Pos.vx);
    WriteWord(&pOut[n + 2], mpPoint->Pos.vy);
    WriteWord(&pOut[n + 4], mpPoint->Pos.vz);
    n += 6;

    pOut[n++] = 0;
    pOut[n++] = 0;
    pOut[n++] = 0;
    pOut[n++] = mpPoint->Material;
    pOut[n] = ENDCOMMANDLIST;

    Sint32 used = (mNumLinks + 13 + mPad) * 2;
    mWaste = mSize - used;
    return used;
}

/** Make the node that ends the file. */
FakeTerminatorNode::FakeTerminatorNode()
{
    mSize = TerminatorNodeSize;
}

/** Write the end of the file. */
Sint32 FakeTerminatorNode::GenerateData(void *pData)
{
    *(Sint16 *)pData = TERMINATOR;
    return mSize;
}

/** Make a trick object of the item with this checksum. */
FakeTrickobNode::FakeTrickobNode(Sint32 checksum)
{
    mChecksum = checksum;
    mSize = TrickobNodeSize;
}

/** Write the checksum of the item that is the trick object. */
Sint32 FakeTrickobNode::GenerateData(void *buf)
{
    Sint16 *pOut = (Sint16 *)buf;
    pOut[0] = TRICKOB;
    pOut[1] = 0;
    pOut += NodeHeaderWords;

    Sint32 used = mSize;
    if ((Uint32)pOut & 3)
    {
        pOut++;
    }
    else
    {
        used -= 2;
    }
    WriteWord(pOut, mChecksum);
    pOut += 2;
    *pOut = ENDCOMMANDLIST;

    mWaste = mSize - used;
    return used;
}
