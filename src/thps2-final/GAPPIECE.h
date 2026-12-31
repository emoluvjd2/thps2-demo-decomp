#ifndef GAPPIECE_INC_H
#define GAPPIECE_INC_H

#include "TYPES.h"
#include "EDITORMEMORY.h"
#include "SMODEL.h"

struct EditorOutModel;

/** Side of a model that a gap lies along, as quarter turns; X and Z are those of the world. */
enum GapSide { GapAtHighX, GapAtHighZ, GapAtLowX, GapAtLowZ };

/** One side of a gap in the park, shown in the editor as an upright grid (88 bytes). */
struct GapPiece
{
    /** Whether this is the first of the two sides. */
    Uint8 mIsStart;
    EditorOutModel *mpModel;
    GapPiece *mpOppositeGap;
    GapPiece *mpNext;
    SModel *TargetModel;
    Item *TargetItem;
    Sint32 mChecksum;
    /** Entry of the gap table. */
    Sint32 mGapIndex;
    /** Ends of the gap line in the park. */
    Sint32 mX0;
    Sint32 mZ0;
    Sint32 mX1;
    Sint32 mZ1;
    Sint32 mW;
    Sint32 mL;
    /** Whether the gap has both of its sides. */
    Uint8 mActive;
    Uint8 mIsShown;
    Sint32 mDataSize;
    Sint32 mSizeToVerts;
    Sint32 mSizeToFace;
    Sint32 mNumNormals;
    Sint32 mNumVerts;
    /** A GapSide. */
    Sint32 mFacing;
    Sint32 mY;

    /** Start a gap piece that has no place yet. */
    GapPiece();
    /** The model stays in the level. */
    ~GapPiece();
    /** Place the ends of the line on a side of the model, longer at both ends by some squares. */
    void SetDimensions(Sint32 side, Sint32 extend_left, Sint32 extend_right);
    /** Return the number of bytes the model takes. */
    Sint32 GetModelDataSize(void);
    /** Write the model and return the number of bytes it took. */
    Sint32 CreateModelData(char *pData);
    /** Place the points and the normals of the grid, its bounds and its item. */
    void BuildModelPoints(void);
    /** Say whether the gap has both of its sides. */
    void SetState(bool isActive);
    /** Show or hide the grid. It stays hidden while the other side is missing. */
    void SetVisibility(bool visible);
};

#endif // GAPPIECE_INC_H
