#ifndef FACEREMOVAL_INC_H
#define FACEREMOVAL_INC_H

#include "TYPES.h"
#include "SCENE.h"

/** Where a point of one outline lies by the other outline. */
enum PointPlace {
    PointOutside = 0,
    PointInside = 1,
    /** On an edge of the other outline, where the two cross. */
    PointCrossing = 2
};

/** Circular point used by the face-clipping polygon routines. */
struct FP
{
    Vector pt;
    /** A PointPlace. */
    Uint8 in;
    /** Next point of the same outline. */
    FP *next;
    /** Where the two outlines share a point, the next point of the other one. */
    FP *next2;
};

/** Allocates the fixed face-removal point pool. */
void FaceRemoval_Setup(void);

/** Releases the fixed face-removal point pool. */
void FaceRemoval_Cleanup(void);

/** Returns the next point from the fixed face-removal pool. */
FP *NewFP(void);

/** Resets the face-removal pool cursor for another polygon pass. */
void ResetFPList(void);

/** Returns the area enclosed by a circular point list. */
Sint32 GetArea(FP *list);

/** Returns the area shared by two coplanar circular point lists. */
Sint32 GetEmbeddedArea(FP *points1, FP *points2);

/** Size of the face-point pool. */
enum FaceRemovalConstant {
    TOTAL_FP_SLOTS = 48,
    /** Points after which clipping gives up; the rest of the pool is a reserve. */
    MAX_FP_SLOTS = 40
};

// Face-point pool: its base, the next free point and the points in use.
extern FP *FPBuf;
extern FP *CurrentFP;
extern Sint32 NumUsedFps;

#endif // FACEREMOVAL_INC_H
