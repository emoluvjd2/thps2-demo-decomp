#ifndef FACEREMOVAL_INC_H
#define FACEREMOVAL_INC_H

#include "TYPES.h"
#include "SCENE.h"

/** Circular point used by the face-clipping polygon routines. */
struct FP {
    Vector pt;
    Uint8 in;
    FP *next;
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

enum FaceRemovalConstant {
    FaceRemovalPoolCapacity = 40
};

// Face-point pool: next free point, pool base and points in use.
extern FP *FPBuf;
extern FP *CurrentFP;
extern Sint32 NumUsedFps;

#endif // FACEREMOVAL_INC_H
