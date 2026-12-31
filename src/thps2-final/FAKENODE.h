// Trigger nodes made by the park editor.  A park has no trigger file of its
// own, so the level generator builds one out of these.
#ifndef FAKENODE_INC_H
#define FAKENODE_INC_H

#include "TYPES.h"
#include "CCLASS.h"

struct RailPoint;

/** A node of the list that becomes the park's trigger file. */
struct FakeNode : CClass
{
    FakeNode *Next;
    /** Bytes the node needs at most, and how many of them were left over; nothing reads the second. */
    Sint32 mSize;
    Sint32 mWaste;

    FakeNode();
    /** Return the most bytes the node can need. */
    virtual Sint32 GetSize();
    /** Write the node and return the number of bytes it took. For a plain node nothing is written or returned. */
    virtual Sint32 GenerateData(void *buf) {}
};

/** Where a player starts, or a place in a game of Horse. */
struct FakeRestartNode : FakeNode
{
    /** Stands for a start that is no Horse place. */
    enum { NoHorsePlace = -1 };

    /** In squares of the park. */
    Sint32 mX;
    Sint32 mY;
    Sint32 mZ;
    Sint32 mRot;
    Sint32 mPlayerNum;
    /** Number of the Horse place, or NoHorsePlace. */
    Sint32 mHorse;
    Sint32 mSkyColor;

    FakeRestartNode(Sint32 x, Sint32 y, Sint32 z, Sint32 rot, Sint32 player, Sint32 horse, Sint32 skyColor);
    Sint32 GenerateData(void *buf);
};

/** A point of a rail. */
struct FakeRailNode : FakeNode
{
    /** Stands for a node that a point is not linked to. */
    enum { NoLink = -1 };

    Uint8 mNumLinks;
    /** One when a halfword is needed to align the position. */
    Uint8 mPad;
    Sint32 mNextNode;
    RailPoint *mpPoint;
    /** The trick object that belongs to the rail, or NoLink. */
    Sint32 mTrickobNode;

    FakeRailNode(RailPoint *pPoint);
    /** Set the nodes the point is linked to, or NoLink. */
    void SetLinks(Sint32 next_node, Sint32 trick_ob_node);
    Sint32 GenerateData(void *buf);
};

/** The end of the file. */
struct FakeTerminatorNode : FakeNode
{
    FakeTerminatorNode();
    Sint32 GenerateData(void *pData);
};

/** A trick object. */
struct FakeTrickobNode : FakeNode
{
    Sint32 mChecksum;

    FakeTrickobNode(Sint32 checksum);
    Sint32 GenerateData(void *buf);
};

/** One side of a gap. */
struct FakeGapNode : FakeNode
{
    Sint32 mSourceChecksum;
    Sint32 mTargetChecksum;
    Sint32 mGapID;

    FakeGapNode(Sint32 checksum, Sint32 otherChecksum, Sint32 gap);
    Sint32 GenerateData(void *buf);
};

/** A place that puts the player back at a restart. */
struct FakeKillNode : FakeNode
{
    Sint32 mRestartNode;
    Sint32 mChecksum;

    FakeKillNode(Sint32 restartNode, Sint32 checksum);
    Sint32 GenerateData(void *pData);
};

/** A command point that does nothing.  Not used. */
struct FakeCommandNode : FakeNode
{
    Sint32 GenerateData(void *pData);
};

#endif // FAKENODE_INC_H
