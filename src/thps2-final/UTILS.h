// Shared utility types, timing globals, and public functions.
#ifndef UTILS_INC_H
#define UTILS_INC_H

#include "TYPES.h"

struct CVector;
struct CSVector;

/** Copy one vector to another whose components may have another size. */
#define COPYVEC(to, from)             \
    {                                 \
        Sint32 _x = (from).vx;        \
        Sint32 _y = (from).vy;        \
        Sint32 _z = (from).vz;        \
        setVector(&(to), _x, _y, _z); \
    }

/** Return the distance between two fixed-point positions in whole units. */
Uint32 Utils_Dist(const CVector &a, const CVector &b);
/** Return the horizontal distance between two fixed-point positions in whole units. */
Uint32 Utils_XZDist(const CVector &a, const CVector &b);
/** Estimate the distance between two fixed-point positions in whole units. */
Uint32 Utils_CrapDist(const CVector &a, const CVector &b);
/** Service display and sound on each vertical blank, even during a pause or freeze. */
void MyVSync(void);
/** Wait for Time vertical blanks, including those during a pause. */
void Pause(Sint32 Time);
/** Seed the random number generator. */
void Utils_InitialRand(Sint32 a);

/** Rise from 0 to Amplitude and back while Time goes from 0 to Period; 0 at any other time. */
Sint32 Utils_Pulse(Sint32 Time, Sint32 Period, Sint32 Amplitude);
/** Keep a number between two others, both included. */
void Utils_LimitRange(Sint32 &value, Sint32 lowest, Sint32 highest);
/** Return the next random number, from 0 to n - 1. */
Sint32 Rnd(Sint32 n);
/** Rotate the input vector about the Y axis by angle a. */
void Utils_RotateY(CVector &ans, const CVector &in, Sint32 a);
/** Scale Vec to length ONE; Unit gets zero when Vec has no length. */
void Utils_CalcUnit(CVector &Unit, const CVector &Vec);
/** Convert magnitude r and direction angles a to a Cartesian vector. */
void Utils_GetVecFromMagDir(CVector &v, Sint32 r, const CSVector &a);
/** Write pitch and heading to Dir and return the horizontal distance. */
Sint32 Utils_CalcAim(CSVector &Dir, const CVector &From, const CVector &To);
/** Accelerate toward Ideal or clear angular velocity when aligned. */
void Utils_TurnTowards(CSVector Current, CSVector &AngVel, CSVector &AngAcc, CSVector Ideal, Sint32 accfactor);
/** Forget the explosions waiting to happen. */
void Utils_ClearExplosionStack(void);
/** The seed that the random numbers of a level start from. */
enum { RANDSEED = 0x12A6CC58 };
/** Number of letters for Utils_CompareStrings to compare: all of them. */
const Uint32 CompareWholeString = ~0;
/** Test strings for ASCII case-insensitive equality. A zero MaxLen is unlimited. */
Sint32 Utils_CompareStrings(const char *pA, const char *pB, Uint32 MaxLen);
/** Copy the entire string and its null terminator. */
void Utils_CopyString(const char *pSource, char *pDest);
/** Find the angle corresponding to fixed-point cosine a. */
Sint32 Utils_ArcCos(Sint32 a);
/** Test whether the path from pos0 to pos1 is clear. */
Sint32 Utils_LineOfSight(const CVector &pos0, const CVector &pos1);
/** Returned by Utils_GetGroundHeight when no suitable surface is found. */
enum { NoGroundHeight = -1 };
/** Return the height of the floor at pos, or NoGroundHeight; above and below are in whole units. */
Sint32 Utils_GetGroundHeight(const CVector &pos, Sint32 above, Sint32 below);
/** Kill or delete the objects in a box, and return how many there were. */
Sint32 Utils_KillEverythingInBox(const CVector &min, const CVector &max);
/** Select objects and lights inside the box, or outside its range on all three axes. */
void Utils_SetVisibilityInBox(const CVector &min, const CVector &max, bool visible, bool in);
/** Return how loud a sound is on the left and on the right, and whether it is behind the camera. */
Uint32 Utils_CalculateSpatialAttenuation(const CVector &pos, Sint32 near, Sint32 far);

/** How a fade makes the picture disappear. */
enum EFadeMode {
    /** Darken the whole picture evenly. */
    FADE_WHOLE,
    /** Darken it square by square from the top left, one color at a time. */
    FADE_SQUARES_COLOR,
    /** Darken it square by square from the top left, all colors at once. */
    FADE_SQUARES
};

/** Vertical blanks that a FADE_SQUARES_COLOR fade of the menus takes. */
enum { SquaresColorFadeFrames = 236 };

/** Vertical blanks left in the fade, those of the whole fade, and its EFadeMode. */
extern volatile Uint32 GameFade;
extern Sint32 GameFadeStart;
extern Sint32 GameFadeMode;

/** Fade the picture to black. */
void Utils_StartFade(Sint32 Time, Sint32 Mode);
/** End a fade at once and clear the screen. */
void Utils_StopFade(void);

/** Vertical blanks since the start. */
extern volatile Uint32 Vblanks;

/** Vertical blanks while the game is neither paused nor frozen. */
extern volatile Uint32 Xblanks;

/** Whether the vertical blank callback advances the fade and the reverb timer. */
extern volatile Sint32 DoVblankProcessing;

/** Nothing uses it. */
extern Sint32 VblankUpdateBar;

#endif // UTILS_INC_H
