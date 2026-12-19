#ifndef PHYSICS_INC_H
#define PHYSICS_INC_H

#include "CVECTOR.h"

/** Flags of the face hit by the last line check, set by GetFaceFlags. */
extern int Face_Air;
extern int Face_Skateable;
extern int Face_WallRide;
extern int Face_Visible;
extern int Face_Terrain;

/** Number of extra animations currently appended to the default table. */
extern int NumExtraAnims;

/** Optional stat value applied in place of the active skater statistics. */
extern int Cheat_StatsOverride;

/** Downward acceleration applied to gravity-driven gameplay objects. */
extern CVector WorldGravity;

/** Player-one multiplayer results. */
extern int GWins1; // 0x800D7D48
extern int GLosses1; // 0x800D7D4C
extern int GStreak1; // 0x800D7D50
extern int GHighTags1; // 0x800D7D54

/** Player-two multiplayer results. */
extern int GWins2; // 0x800D7D58
extern int GLosses2; // 0x800D7D5C
extern int GStreak2; // 0x800D7D60
extern int GHighTags2; // 0x800D7D64

/** Load the GTricks tables if absent; return 1 when this call loaded them. */
int EnsureGTricksLoaded(void);

/** Release the GTricks tables. */
void UnloadGTricks(void);

/** Rebuild the extra-animation table from the selected skaters' tricks. */
void ExtraAnims_AddSkatersAnims(void);

/** Meant to return the angle whose cosine is a; always returns 0. */
int arccos(int a);

#endif // PHYSICS_INC_H
