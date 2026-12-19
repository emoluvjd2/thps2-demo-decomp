#ifndef FACEREMOVAL_INC_H
#define FACEREMOVAL_INC_H

#include "globals.h"

/** Circular point used by the face-clipping polygon routines. */
struct FP {
    Vector pt;
    unsigned char in;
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
int GetArea(FP *list);

/** Returns the area shared by two coplanar circular point lists. */
int GetEmbeddedArea(FP *points1, FP *points2);

enum FaceRemovalConstant {
    FaceRemovalPoolCapacity = 40
};

// Face-point pool: next free point, pool base and points in use.
extern FP *FPBuf;      // 0x800DA578
extern FP *CurrentFP;  // 0x800DA57C
extern int NumUsedFps; // 0x800DA580

#endif // FACEREMOVAL_INC_H
