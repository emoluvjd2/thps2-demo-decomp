// Shared utility types, timing globals, and public functions.
#ifndef UTILS_INC_H
#define UTILS_INC_H

#include "TYPES.h"

struct CVector;
struct CSVector;

/** Estimate the three-dimensional distance between fixed-point positions. */
u32 Utils_Dist(const CVector &a, const CVector &b);
/** Estimate the horizontal distance between fixed-point positions. */
u32 Utils_XZDist(const CVector &a, const CVector &b);
/** Returns the fast octahedral approximation of a three-dimensional distance. */
u32 Utils_CrapDist(const CVector &a, const CVector &b);
/** Service display and sound on each vertical blank, even during a pause or freeze. */
void MyVSync(void);
/** Wait for Time vertical blanks, including those during a pause. */
void Pause(s32 Time);
/** Seed the random number generator. */
void Utils_InitialRand(s32 a);
/** Scale the next random number by n. */
s32 Rnd(s32 n);
/** Rotate the input vector about the Y axis by angle a. */
void Utils_RotateY(CVector &ans, const CVector &in, s32 a);
/** Normalize Vec into Unit or clear Unit for a zero-length input. */
void Utils_CalcUnit(CVector &Unit, const CVector &Vec);
/** Convert magnitude r and direction angles a to a Cartesian vector. */
void Utils_GetVecFromMagDir(CVector &v, s32 r, const CSVector &a);
/** Write pitch and heading to Dir and return the horizontal distance. */
s32 Utils_CalcAim(CSVector &Dir, const CVector &From, const CVector &To);
/** Accelerate toward Ideal or clear angular velocity when aligned. */
void Utils_TurnTowards(CSVector Current, CSVector &AngVel, CSVector &AngAcc,
                       CSVector Ideal, s32 accfactor);
/** Clear the queued explosions. */
void Utils_ClearExplosionStack(void);
/** Test strings for ASCII case-insensitive equality. A zero MaxLen is unlimited. */
s32 Utils_CompareStrings(const char *pA, const char *pB, u32 MaxLen);
/** Copy the entire string and its null terminator. */
void Utils_CopyString(const char *pSource, char *pDest);
/** Find the angle corresponding to fixed-point cosine a. */
s32 Utils_ArcCos(s32 a);
/** Test whether the path from pos0 to pos1 is clear. */
s32 Utils_LineOfSight(const CVector &pos0, const CVector &pos1);
/** Return the floor height at pos, or -1 if no suitable surface is found. */
s32 Utils_GetGroundHeight(const CVector &pos, s32 above, s32 below);
/** Remove objects within the inclusive bounds and return the count. */
s32 Utils_KillEverythingInBox(const CVector &min, const CVector &max);
/** Select objects and lights inside the box, or outside its range on all three axes. */
void Utils_SetVisibilityInBox(const CVector &min, const CVector &max,
                              bool visible, bool in);
/** Pack camera-relative left and right sound levels and the rear-channel flag. */
u32 Utils_CalculateSpatialAttenuation(const CVector &pos,
                                                s32 near, s32 far);

/** Remaining updates in the interrupt-driven full-screen fade. */
extern volatile u32 GameFade;

/** Interrupt-driven vertical-blank counter shared by frame loops. */
extern volatile u32 Vblanks;

/** Vertical-blank counter that stops while the game is paused or frozen. */
extern volatile u32 Xblanks;

/**
 * Set during video and replay loads. The demo writes this flag but its
 * vertical blank callback only checks DoVblankProcessing for effects.
 */
extern s32 VblankUpdateBar;

#endif // UTILS_INC_H
